#include <gmp_core.h>

#include "ctl_main.h"
#include "user_main.h"

#include <xplt.ctl_interface.h>
#include <oled_driver.h>
#include <math.h>
#include <stdio.h>

#define PGS_INV_UI_OLED_REFRESH_MS   250U

#define PGS_INV_UI_KEY_RIGHT         1U
#define PGS_INV_UI_KEY_LEFT          2U
#define PGS_INV_UI_KEY_ENABLE        8U
#define PGS_INV_UI_KEY_SET           21U

#define PGS_INV_UI_DIGIT_COUNT       8U
#define PGS_INV_UI_PF_DIGIT_OFFSET   5U
#define PGS_INV_UI_LAST_CURSOR       2U
#define PGS_INV_UI_SEG_FLAG          0x80U
#define PGS_INV_UI_PF_DP_RAM_ADDR    8U
#define PGS_INV_UI_PF_DP_BIT         7U

#define PGS_INV_UI_KEY_PRESS_COUNT   2U
#define PGS_INV_UI_KEY_RELEASE_COUNT 2U
#define PGS_INV_UI_ADC_CHANNELS      6U
#define PGS_INV_UI_ADC_FULL_SCALE    4096.0f
#define PGS_INV_UI_POWER_EPSILON     0.001f

typedef enum
{
    PGS_INV_UI_PARAM_LOCKED = 0U,
    PGS_INV_UI_PARAM_SETTING = 1U
} pgs_inv_ui_param_state_t;

typedef enum
{
    /* UI logical channels: ADC_CH1->Ui, ADC_CH2->Ii, ADC_CH3->Um, ADC_CH4->Im,
       ADC_CH5->Uo, ADC_CH6->Io. */
    PGS_INV_UI_ADC_CH1_UI = 0U,
    PGS_INV_UI_ADC_CH2_II = 1U,
    PGS_INV_UI_ADC_CH3_UM = 2U,
    PGS_INV_UI_ADC_CH4_IM = 3U,
    PGS_INV_UI_ADC_CH5_UO = 4U,
    PGS_INV_UI_ADC_CH6_IO = 5U
} pgs_inv_ui_adc_channel_t;

typedef struct
{
    float processed_gain;
    float processed_offset;
    float raw_gain;
    float raw_offset;
    uint8_t use_raw;
} pgs_inv_ui_adc_cal_t;

typedef struct
{
    float ui_v;
    float ii_a;
    float um_v;
    float im_a;
    float uo_v;
    float io_a;
    float pf_meas;
    float po_w;
    float pi_w;
    float eta_pct;
} pgs_inv_ui_meter_t;

static const unsigned char pgs_inv_ui_led_lut[] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F,
    0x40, 0x00
};

static volatile uint32_t pgs_inv_ui_adc_sample_count = 0U;
static volatile adc_gt pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CHANNELS] = {0};
static volatile float pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CHANNELS] = {0.0f};
static pgs_inv_ui_meter_t pgs_inv_ui_meter = {0};
static pgs_inv_ui_adc_cal_t pgs_inv_ui_adc_cal[PGS_INV_UI_ADC_CHANNELS] = {
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_GRID_VOLTAGE_SENSITIVITY),
     -CTRL_GRID_VOLTAGE_BIAS / CTRL_GRID_VOLTAGE_SENSITIVITY, 1U},
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_GRID_CURRENT_SENSITIVITY),
     -CTRL_GRID_CURRENT_BIAS / CTRL_GRID_CURRENT_SENSITIVITY, 1U},
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_DC_VOLTAGE_SENSITIVITY),
     -CTRL_DC_VOLTAGE_BIAS / CTRL_DC_VOLTAGE_SENSITIVITY, 1U},
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_DC_CURRENT_SENSITIVITY),
     -CTRL_DC_CURRENT_BIAS / CTRL_DC_CURRENT_SENSITIVITY, 1U},
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_DC_VOLTAGE_SENSITIVITY),
     -CTRL_DC_VOLTAGE_BIAS / CTRL_DC_VOLTAGE_SENSITIVITY, 1U},
    {1.0f, 0.0f, CTRL_ADC_VOLTAGE_REF / (PGS_INV_UI_ADC_FULL_SCALE * CTRL_DC_CURRENT_SENSITIVITY),
     -CTRL_DC_CURRENT_BIAS / CTRL_DC_CURRENT_SENSITIVITY, 1U},
};

static int32_t pgs_inv_ui_pf_set_centi = 100L;
static int32_t pgs_inv_ui_edit_centi = 100L;
static pgs_inv_ui_param_state_t pgs_inv_ui_state = PGS_INV_UI_PARAM_LOCKED;
static uint8_t pgs_inv_ui_cursor = 0U;
static uint8_t pgs_inv_ui_initialized = 0U;
static uint8_t pgs_inv_ui_output_enabled = 0U;
ctrl_gt g_pgs_inv_pf_set_user = float2ctrl(1.0f);

static int32_t pgs_inv_ui_clamp_pf_centi(int32_t value)
{
    if (value < 0L)
        return 0L;
    if (value > 100L)
        return 100L;
    return value;
}

static int32_t pgs_inv_ui_digit_weight(uint8_t cursor)
{
    static const int32_t weights[3] = {100L, 10L, 1L};
    return weights[cursor % 3U];
}

static int32_t pgs_inv_ui_set_digit(int32_t value, uint8_t cursor, int8_t digit)
{
    int32_t weight = pgs_inv_ui_digit_weight(cursor);

    value -= ((value / weight) % 10L) * weight;
    value += (int32_t)digit * weight;

    return pgs_inv_ui_clamp_pf_centi(value);
}

static int32_t pgs_inv_ui_float_to_tenth(float value)
{
    if (value < 0.0f)
        value = 0.0f;

    return (int32_t)((value * 10.0f) + 0.5f);
}

static int32_t pgs_inv_ui_float_to_centi(float value)
{
    if (value < 0.0f)
        value = 0.0f;
    if (value > 1.0f)
        value = 1.0f;

    return (int32_t)((value * 100.0f) + 0.5f);
}

static int32_t pgs_inv_ui_float_to_hundredth(float value)
{
    if (value < 0.0f)
        value = 0.0f;

    return (int32_t)((value * 100.0f) + 0.5f);
}

static void pgs_inv_ui_publish_pf_set(void)
{
    g_pgs_inv_pf_set_user = float2ctrl((float)pgs_inv_ui_pf_set_centi / 100.0f);
}

static int8_t pgs_inv_ui_digit_from_key(fast_gt key_id)
{
    switch (key_id)
    {
    case 20: return 1;
    case 19: return 2;
    case 18: return 3;
    case 17: return 4;
    case 16: return 5;
    case 7:  return 6;
    case 6:  return 7;
    case 5:  return 8;
    case 4:  return 9;
    case 3:  return 0;
    default: return -1;
    }
}

static ec_gt pgs_inv_ui_read_raw_key(ht16k33_dev_t* dev, fast_gt* key_id_ret)
{
    data_gt key_data[HT16K33_CFG_KEY_RAM_SIZE] = {0};
    uint32_t byte_idx;
    uint32_t bit_idx;
    ec_gt ret;

    if ((dev == NULL) || (key_id_ret == NULL))
        return GMP_EC_GENERAL_ERROR;

    ret = gmp_hal_iic_read_mem(dev->bus, dev->dev_addr, HT16K33_REG_KEY_DATA_ADDR, 1,
                               key_data, HT16K33_CFG_KEY_RAM_SIZE, HT16K33_CFG_TIMEOUT);
    if (ret != GMP_EC_OK)
    {
        *key_id_ret = 0;
        return ret;
    }

    *key_id_ret = 0;
    for (byte_idx = 0U; byte_idx < HT16K33_CFG_KEY_RAM_SIZE; byte_idx++)
    {
        if (key_data[byte_idx] == 0U)
            continue;

        for (bit_idx = 0U; bit_idx < 8U; bit_idx++)
        {
            if (key_data[byte_idx] & (1U << bit_idx))
            {
                uint32_t ks_row = byte_idx / 2U;
                uint32_t k_col = (byte_idx % 2U) * 8U + bit_idx;
                *key_id_ret = (fast_gt)((ks_row * 13U) + k_col + 1U);
                return GMP_EC_OK;
            }
        }
    }

    return GMP_EC_OK;
}

static fast_gt pgs_inv_ui_filter_key_event(fast_gt raw_key)
{
    static fast_gt stable_key = 0;
    static fast_gt candidate_key = 0;
    static uint8_t candidate_count = 0U;
    static uint8_t release_count = 0U;

    if (stable_key != 0)
    {
        if (raw_key == 0)
        {
            if (release_count < PGS_INV_UI_KEY_RELEASE_COUNT)
                release_count++;
            if (release_count >= PGS_INV_UI_KEY_RELEASE_COUNT)
                stable_key = 0;
        }
        else
        {
            release_count = 0U;
        }

        return 0;
    }

    release_count = 0U;

    if (raw_key == 0)
    {
        candidate_key = 0;
        candidate_count = 0U;
        return 0;
    }

    if (raw_key == candidate_key)
    {
        if (candidate_count < PGS_INV_UI_KEY_PRESS_COUNT)
            candidate_count++;
    }
    else
    {
        candidate_key = raw_key;
        candidate_count = 1U;
    }

    if (candidate_count >= PGS_INV_UI_KEY_PRESS_COUNT)
    {
        stable_key = candidate_key;
        candidate_key = 0;
        candidate_count = 0U;
        return stable_key;
    }

    return 0;
}

static float pgs_inv_ui_convert_raw_channel(pgs_inv_ui_adc_channel_t channel, adc_gt raw, float fallback)
{
    if (pgs_inv_ui_adc_cal[channel].use_raw)
        return ((float)raw * pgs_inv_ui_adc_cal[channel].raw_gain) + pgs_inv_ui_adc_cal[channel].raw_offset;

    return fallback * pgs_inv_ui_adc_cal[channel].processed_gain + pgs_inv_ui_adc_cal[channel].processed_offset;
}

static float pgs_inv_ui_calc_pf_meas(void)
{
    float p = (float)pq_ctrl.pq_meas.dat[0];
    float q = (float)pq_ctrl.pq_meas.dat[1];
    float apparent = sqrtf((p * p) + (q * q));
    float pf;

    if (apparent <= PGS_INV_UI_POWER_EPSILON)
        return 0.0f;

    pf = p / apparent;
    if (pf < 0.0f)
        pf = -pf;
    if (pf > 1.0f)
        pf = 1.0f;

    return pf;
}

void pgs_inv_ui_sample_measurements(void)
{
    adc_gt ui_raw = ADC_readResult(ADC_CH1_RESULT_BASE, ADC_CH1);
    adc_gt ii_raw = ADC_readResult(ADC_CH2_RESULT_BASE, ADC_CH2);
    adc_gt um_raw = ADC_readResult(ADC_CH3_RESULT_BASE, ADC_CH3);
    adc_gt im_raw = ADC_readResult(ADC_CH4_RESULT_BASE, ADC_CH4);
    adc_gt uo_raw = ADC_readResult(ADC_CH5_RESULT_BASE, ADC_CH5);
    adc_gt io_raw = ADC_readResult(ADC_CH6_RESULT_BASE, ADC_CH6);
    float ui = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH1_UI, ui_raw,
                                              (float)vabc.control_port.value.dat[phase_A]);
    float ii = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH2_II, ii_raw,
                                              (float)iabc.control_port.value.dat[phase_A]);
    float um = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH3_UM, um_raw,
                                              (float)vabc.control_port.value.dat[phase_C]);
    float im = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH4_IM, im_raw,
                                              (float)iabc.control_port.value.dat[phase_A]);
    float uo = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH5_UO, uo_raw,
                                              (float)iabc.control_port.value.dat[phase_B]);
    float io = pgs_inv_ui_convert_raw_channel(PGS_INV_UI_ADC_CH6_IO, io_raw,
                                              (float)iabc.control_port.value.dat[phase_C]);

    if (ui < 0.0f)
        ui = -ui;
    if (ii < 0.0f)
        ii = -ii;
    if (um < 0.0f)
        um = -um;
    if (im < 0.0f)
        im = -im;
    if (uo < 0.0f)
        uo = -uo;
    if (io < 0.0f)
        io = -io;

    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH1_UI] = ui_raw;
    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH2_II] = ii_raw;
    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH3_UM] = um_raw;
    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH4_IM] = im_raw;
    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH5_UO] = uo_raw;
    pgs_inv_ui_adc_raw_latest[PGS_INV_UI_ADC_CH6_IO] = io_raw;

    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH1_UI] += ui;
    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH2_II] += ii;
    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH3_UM] += um;
    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH4_IM] += im;
    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH5_UO] += uo;
    pgs_inv_ui_phys_sum[PGS_INV_UI_ADC_CH6_IO] += io;
    pgs_inv_ui_adc_sample_count++;
}

static void pgs_inv_ui_update_meter(void)
{
    uint32_t count;
    float sum_snapshot[PGS_INV_UI_ADC_CHANNELS];
    uint16_t i;

    DINT;
    count = pgs_inv_ui_adc_sample_count;
    if (count != 0U)
    {
        for (i = 0U; i < PGS_INV_UI_ADC_CHANNELS; i++)
        {
            sum_snapshot[i] = pgs_inv_ui_phys_sum[i];
            pgs_inv_ui_phys_sum[i] = 0.0f;
        }
        pgs_inv_ui_adc_sample_count = 0U;
    }
    EINT;

    if (count == 0U)
        return;

    pgs_inv_ui_meter.ui_v = sum_snapshot[PGS_INV_UI_ADC_CH1_UI] / (float)count;
    pgs_inv_ui_meter.ii_a = sum_snapshot[PGS_INV_UI_ADC_CH2_II] / (float)count;
    pgs_inv_ui_meter.um_v = sum_snapshot[PGS_INV_UI_ADC_CH3_UM] / (float)count;
    pgs_inv_ui_meter.im_a = sum_snapshot[PGS_INV_UI_ADC_CH4_IM] / (float)count;
    pgs_inv_ui_meter.uo_v = sum_snapshot[PGS_INV_UI_ADC_CH5_UO] / (float)count;
    pgs_inv_ui_meter.io_a = sum_snapshot[PGS_INV_UI_ADC_CH6_IO] / (float)count;
    pgs_inv_ui_meter.pf_meas = pgs_inv_ui_calc_pf_meas();

    pgs_inv_ui_meter.po_w = pgs_inv_ui_meter.uo_v * pgs_inv_ui_meter.io_a;
    pgs_inv_ui_meter.pi_w = 1.732050807568877f * pgs_inv_ui_meter.ui_v *
                            pgs_inv_ui_meter.ii_a * pgs_inv_ui_meter.pf_meas;

    if (pgs_inv_ui_meter.pi_w > PGS_INV_UI_POWER_EPSILON)
        pgs_inv_ui_meter.eta_pct = (pgs_inv_ui_meter.po_w / pgs_inv_ui_meter.pi_w) * 100.0f;
    else
        pgs_inv_ui_meter.eta_pct = 0.0f;
}

static void pgs_inv_ui_set_display_ram(ht16k33_dev_t* dev, const uint16_t segs[PGS_INV_UI_DIGIT_COUNT])
{
    uint8_t i;

    for (i = 0U; i < HT16K33_CFG_DISP_RAM_SIZE; i++)
        dev->display_ram[i] = 0U;

    for (i = 0U; i < PGS_INV_UI_DIGIT_COUNT; i++)
        dev->display_ram[i * 2U] = (data_gt)segs[i];

    dev->display_ram[PGS_INV_UI_PF_DP_RAM_ADDR] |= (data_gt)(1U << PGS_INV_UI_PF_DP_BIT);
    dev->is_dirty = 1;
}

static void pgs_inv_ui_render_7seg(ht16k33_dev_t* dev)
{
    uint16_t segs[PGS_INV_UI_DIGIT_COUNT] = {0};
    int32_t value = (pgs_inv_ui_state == PGS_INV_UI_PARAM_SETTING) ? pgs_inv_ui_edit_centi : pgs_inv_ui_pf_set_centi;
    uint8_t blink_on = (uint8_t)(((gmp_base_get_system_tick() / 500U) & 0x01U) == 0U);
    uint8_t active_digit = (uint8_t)(PGS_INV_UI_PF_DIGIT_OFFSET + pgs_inv_ui_cursor);

    value = pgs_inv_ui_clamp_pf_centi(value);

    segs[PGS_INV_UI_PF_DIGIT_OFFSET + 0U] = pgs_inv_ui_led_lut[(value / 100L) % 10L];
    segs[PGS_INV_UI_PF_DIGIT_OFFSET + 1U] = pgs_inv_ui_led_lut[(value / 10L) % 10L];
    segs[PGS_INV_UI_PF_DIGIT_OFFSET + 2U] = pgs_inv_ui_led_lut[value % 10L];

    if ((pgs_inv_ui_state == PGS_INV_UI_PARAM_SETTING) && !blink_on)
        segs[active_digit] = 0U;

    pgs_inv_ui_set_display_ram(dev, segs);
}

static void pgs_inv_ui_render_oled(void)
{
    char str_buf[32];
    int32_t ui_dv;
    int32_t ii_ca;
    int32_t um_dv;
    int32_t im_ca;
    int32_t uo_dv;
    int32_t io_ca;
    int32_t pf_meas_centi;
    int32_t eta_dpct;

    pgs_inv_ui_update_meter();

    ui_dv = pgs_inv_ui_float_to_tenth(pgs_inv_ui_meter.ui_v);
    ii_ca = pgs_inv_ui_float_to_hundredth(pgs_inv_ui_meter.ii_a);
    um_dv = pgs_inv_ui_float_to_tenth(pgs_inv_ui_meter.um_v);
    im_ca = pgs_inv_ui_float_to_hundredth(pgs_inv_ui_meter.im_a);
    uo_dv = pgs_inv_ui_float_to_tenth(pgs_inv_ui_meter.uo_v);
    io_ca = pgs_inv_ui_float_to_hundredth(pgs_inv_ui_meter.io_a);
    pf_meas_centi = pgs_inv_ui_float_to_centi(pgs_inv_ui_meter.pf_meas);
    eta_dpct = pgs_inv_ui_float_to_tenth(pgs_inv_ui_meter.eta_pct);

    sprintf(str_buf, "Ui:   %2ld.%1ld V  ", ui_dv / 10L, ui_dv % 10L);
    oled_show_str(0, 0, str_buf);

    sprintf(str_buf, "Ii:   %1ld.%02ld A  ", ii_ca / 100L, ii_ca % 100L);
    oled_show_str(0, 1, str_buf);

    sprintf(str_buf, "Um:   %2ld.%1ld V  ", um_dv / 10L, um_dv % 10L);
    oled_show_str(0, 2, str_buf);

    sprintf(str_buf, "Im:   %1ld.%02ld A  ", im_ca / 100L, im_ca % 100L);
    oled_show_str(0, 3, str_buf);

    sprintf(str_buf, "Uo:   %2ld.%1ld V  ", uo_dv / 10L, uo_dv % 10L);
    oled_show_str(0, 4, str_buf);

    sprintf(str_buf, "Io:   %1ld.%02ld A  ", io_ca / 100L, io_ca % 100L);
    oled_show_str(0, 5, str_buf);

    sprintf(str_buf, "PF:%1ld.%02ld PFm:%1ld.%02ld", pgs_inv_ui_pf_set_centi / 100L,
            pgs_inv_ui_pf_set_centi % 100L, pf_meas_centi / 100L, pf_meas_centi % 100L);
    oled_show_str(0, 6, str_buf);

    sprintf(str_buf, "Eta:  %2ld.%1ld %%   ", eta_dpct / 10L, eta_dpct % 10L);
    oled_show_str(0, 7, str_buf);
}

static void pgs_inv_ui_enter_setting_state(void)
{
    pgs_inv_ui_edit_centi = pgs_inv_ui_pf_set_centi;
    pgs_inv_ui_cursor = 0U;
    pgs_inv_ui_state = PGS_INV_UI_PARAM_SETTING;
}

static void pgs_inv_ui_save_and_lock(void)
{
    pgs_inv_ui_pf_set_centi = pgs_inv_ui_clamp_pf_centi(pgs_inv_ui_edit_centi);
    pgs_inv_ui_publish_pf_set();
    pgs_inv_ui_state = PGS_INV_UI_PARAM_LOCKED;
}

void pgs_inv_ui_init(void)
{
    pgs_inv_ui_pf_set_centi = 100L;
    pgs_inv_ui_edit_centi = pgs_inv_ui_pf_set_centi;
    pgs_inv_ui_cursor = 0U;
    pgs_inv_ui_state = PGS_INV_UI_PARAM_LOCKED;
    pgs_inv_ui_output_enabled = 0U;
    pgs_inv_ui_publish_pf_set();
    pgs_inv_ui_initialized = 1U;
}

gmp_task_status_t tsk_pgs_inv_ui_key(gmp_task_t* tsk)
{
    ht16k33_dev_t* dev = (ht16k33_dev_t*)tsk->user_data;
    fast_gt key_id = 0;
    fast_gt pressed_key = 0;
    int8_t digit;
    static uint32_t last_oled_tick = 0U;

    if (!pgs_inv_ui_initialized)
        pgs_inv_ui_init();

    if (pgs_inv_ui_read_raw_key(dev, &key_id) != GMP_EC_OK)
    {
        tsk->is_enabled = 0;
        return GMP_TASK_DONE;
    }

    pressed_key = pgs_inv_ui_filter_key_event(key_id);
    digit = pgs_inv_ui_digit_from_key(pressed_key);

    switch (pressed_key)
    {
    case PGS_INV_UI_KEY_SET:
        if (pgs_inv_ui_state == PGS_INV_UI_PARAM_SETTING)
            pgs_inv_ui_save_and_lock();
        else
            pgs_inv_ui_enter_setting_state();
        break;

    case PGS_INV_UI_KEY_ENABLE:
        pgs_inv_ui_output_enabled = (cia402_sm.current_state == CIA402_SM_OPERATION_ENABLED) ? 1U : 0U;
        if (pgs_inv_ui_output_enabled)
        {
            cia402_send_cmd(&cia402_sm, CIA402_CMD_DISABLE_VOLTAGE);
            pgs_inv_ui_output_enabled = 0U;
            GPIO_WritePin(CONTROLLER_LED, 1);
        }
        else
        {
            cia402_send_cmd(&cia402_sm, CIA402_CMD_ENABLE_OPERATION);
            pgs_inv_ui_output_enabled = 1U;
            GPIO_WritePin(CONTROLLER_LED, 0);
        }
        break;

    default:
        if (pgs_inv_ui_state != PGS_INV_UI_PARAM_SETTING)
            break;

        switch (pressed_key)
        {
        case PGS_INV_UI_KEY_LEFT:
            pgs_inv_ui_cursor = (pgs_inv_ui_cursor == 0U) ? PGS_INV_UI_LAST_CURSOR : (pgs_inv_ui_cursor - 1U);
            break;

        case PGS_INV_UI_KEY_RIGHT:
            pgs_inv_ui_cursor = (pgs_inv_ui_cursor >= PGS_INV_UI_LAST_CURSOR) ? 0U : (pgs_inv_ui_cursor + 1U);
            break;

        default:
            if (digit >= 0)
            {
                pgs_inv_ui_edit_centi = pgs_inv_ui_set_digit(pgs_inv_ui_edit_centi, pgs_inv_ui_cursor, digit);
                pgs_inv_ui_cursor = (pgs_inv_ui_cursor >= PGS_INV_UI_LAST_CURSOR) ? 0U : (pgs_inv_ui_cursor + 1U);
            }
            break;
        }
        break;
    }

    pgs_inv_ui_render_7seg(dev);

    if (gmp_base_get_diff_system_tick(last_oled_tick) >= PGS_INV_UI_OLED_REFRESH_MS)
    {
        last_oled_tick = gmp_base_get_system_tick();
        pgs_inv_ui_render_oled();
    }

    return GMP_TASK_DONE;
}

gmp_task_status_t tsk_pgs_inv_ui_display(gmp_task_t* tsk)
{
    ht16k33_dev_t* dev = (ht16k33_dev_t*)tsk->user_data;

    ht16k33_update_display(dev);
    return GMP_TASK_DONE;
}
