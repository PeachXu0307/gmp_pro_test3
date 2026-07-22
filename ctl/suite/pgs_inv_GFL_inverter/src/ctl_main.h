/**
 * @file ctl_main.cpp
 * @author Javnson (javnson@zju.edu.cn)
 * @brief
 * @version 0.1
 * @date 2024-09-30
 *
 * @copyright Copyright GMP(c) 2024
 *
 */

#include <xplt.peripheral.h>

//=================================================================================================
// include Necessary control modules

#include <ctl/component/interface/adc_channel.h>
#include <ctl/component/interface/pwm_channel.h>

#include <ctl/component/digital_power/inv/gfl_core.h>
#include <ctl/component/digital_power/inv/gfl_pq_ctrl.h>
#include <ctl/component/digital_power/inv/inv_hcm.h>
#include <ctl/component/digital_power/inv/inv_neg_ctrl.h>

#include <ctl/component/digital_power/dcdc/buck.h>

#include <ctl/component/interface/spwm_modulator.h>

#include <ctl/framework/cia402_state_machine.h>

#ifndef _FILE_CTL_MAIN_H_
#define _FILE_CTL_MAIN_H_

#ifdef __cplusplus
extern "C"
{
#endif // __cplusplus

//=================================================================================================
// extern controller modules

// System framework
extern cia402_sm_t cia402_sm;

// Control Law Core
extern gfl_inv_ctrl_init_t gfl_init;
extern gfl_inv_ctrl_t inv_ctrl;
extern gfl_pq_ctrl_t pq_ctrl;
extern inv_neg_ctrl_init_t gfl_neg_init;
extern inv_neg_ctrl_t neg_current_ctrl;

typedef struct _tag_afe_dc_voltage_ctrl_t
{
    ctl_pid_t voltage_pid;
    ctl_slope_limiter_t voltage_ramp;
    ctrl_gt voltage_ref_pu;
    ctrl_gt power_factor_ref;
    ctrl_gt id_ref;
    ctrl_gt iq_ref;
    uint32_t loop_tick;
    fast_gt flag_enable;
    fast_gt fault_latched;
} afe_dc_voltage_ctrl_t;

extern afe_dc_voltage_ctrl_t afe_ctrl;

#if defined PGS_ENABLE_BUCK_STAGE
typedef struct _tag_pgs_buck_ctrl_t
{
    ctl_pid_t voltage_pid;
    ctl_pid_t current_pid;
    ctl_filter_IIR1_t filter_v_in;
    ctl_filter_IIR1_t filter_v_out;
    ctl_filter_IIR1_t filter_i_L;
    ctl_slope_limiter_t voltage_ramp;
    buck_modulator_t modulator;
    ctrl_gt voltage_ref_pu;
    ctrl_gt current_ref_pu;
    uint32_t voltage_loop_tick;
    uint32_t ready_tick;
    fast_gt flag_enable_request;
    fast_gt flag_running;
    fast_gt fault_latched;
} pgs_buck_ctrl_t;

extern pgs_buck_ctrl_t buck_ctrl;
#endif

// Input channel

// Output channel
#if defined USING_NPC_MODULATOR
extern npc_modulator_t spwm;
#else
extern spwm_modulator_t spwm;
#endif // USING_NPC_MODULATOR

// Protection module

// ADC Calibrator
extern adc_bias_calibrator_t adc_calibrator;
extern volatile fast_gt flag_enable_adc_calibrator;
extern volatile fast_gt index_adc_calibrator;
extern uint32_t pq_loop_tick;

void ctl_step_afe_dc_voltage(void);
void ctl_clear_afe_dc_voltage(void);

#if defined PGS_ENABLE_BUCK_STAGE
void ctl_step_buck_stage(void);
void ctl_clear_buck_stage(void);
#endif

extern ctrl_gt g_pgs_inv_pf_set_user;

// User commands

//=================================================================================================
// controller process

// periodic callback function things.
GMP_STATIC_INLINE void ctl_dispatch(void)
{
    // ADC calibrator routine
    if (flag_enable_adc_calibrator)
    {
        if (index_adc_calibrator == 13)
            ctl_step_adc_calibrator(&adc_calibrator, idc.control_port.value);
        else if (index_adc_calibrator == 12)
            ctl_step_adc_calibrator(&adc_calibrator, udc.control_port.value);
        else if (index_adc_calibrator <= 11 && index_adc_calibrator >= 9)
            ctl_step_adc_calibrator(&adc_calibrator, uuvw.control_port.value.dat[index_adc_calibrator - 9]);
        else if (index_adc_calibrator <= 8 && index_adc_calibrator >= 6)
            ctl_step_adc_calibrator(&adc_calibrator, vabc.control_port.value.dat[index_adc_calibrator - 6]);
        else if (index_adc_calibrator <= 5 && index_adc_calibrator >= 3)
            ctl_step_adc_calibrator(&adc_calibrator, iabc.control_port.value.dat[index_adc_calibrator - 3]);
        else if (index_adc_calibrator <= 2)
            ctl_step_adc_calibrator(&adc_calibrator, iuvw.control_port.value.dat[index_adc_calibrator]);
    }

    // normal controller routine
    else
    {
        // run controller body
        ctl_step_gfl_inv_ctrl(&inv_ctrl);
        ctl_step_neg_inv_ctrl(&neg_current_ctrl);

        // Keep the PQ block as a measurement source for UI PFm; it does not drive the new outer loop.
        ++pq_loop_tick;
        if (pq_loop_tick >= GFL_PQ_LOOP_DIVIDER)
        {
            pq_loop_tick = 0;
            ctl_step_gfl_pq(&pq_ctrl);
        }

        // Sync the UI-latched PFset command into the AFE outer loop.
        afe_ctrl.power_factor_ref = g_pgs_inv_pf_set_user;

        // Rectifier DC-link voltage loop. The inner dq current loop remains at
        // the full ISR rate; this outer loop executes at its configured divider.
#if BUILD_LEVEL == 5
        ctl_step_afe_dc_voltage();
#endif

#if defined PGS_ENABLE_BUCK_STAGE
        ctl_step_buck_stage();
#endif

        // mix all output
        // The measured grid voltage is the plant-cancelling feed-forward term.
        // Keeping it here makes the feature suite-local and uses the current ISR
        // sample instead of a one-sample-old external feed-forward buffer.
#if BUILD_LEVEL >= 4
        spwm.vab0_out.dat[phase_A] = inv_ctrl.vab0_out.dat[phase_A] + inv_ctrl.vab0.dat[phase_A] +
                                     neg_current_ctrl.vab_out.dat[phase_A];
        spwm.vab0_out.dat[phase_B] = inv_ctrl.vab0_out.dat[phase_B] + inv_ctrl.vab0.dat[phase_B] +
                                     neg_current_ctrl.vab_out.dat[phase_B];
#else
        spwm.vab0_out.dat[phase_A] = inv_ctrl.vab0_out.dat[phase_A] + neg_current_ctrl.vab_out.dat[phase_A];
        spwm.vab0_out.dat[phase_B] = inv_ctrl.vab0_out.dat[phase_B] + neg_current_ctrl.vab_out.dat[phase_B];
#endif
        spwm.vab0_out.dat[phase_0] = inv_ctrl.vab0_out.dat[phase_0];

        // modulation
#if defined USING_NPC_MODULATOR
        ctl_step_npc_modulator(&spwm);
#else
        ctl_step_svpwm_modulator(&spwm);
#endif // USING_NPC_MODULATOR
    }
}

#ifdef __cplusplus
}
#endif // _cplusplus

#endif // _FILE_CTL_MAIN_H_
