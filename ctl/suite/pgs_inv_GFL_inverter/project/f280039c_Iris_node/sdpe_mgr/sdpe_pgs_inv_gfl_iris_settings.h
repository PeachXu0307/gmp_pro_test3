/**
 * @file sdpe_pgs_inv_gfl_iris_settings.h
 * @brief SDPE project bindings for PGS GFL Inverter F280039C IRIS Node.
 * @note Validated IRIS platform timing, sensing and resource bindings for the common GFL controller.
 */

#ifndef _PROJECT_SDPE_PGS_INV_GFL_IRIS_SETTINGS_H_
#define _PROJECT_SDPE_PGS_INV_GFL_IRIS_SETTINGS_H_

#include <ctl/hardware_preset/grid_lc_filter/gmp_harmonia_3ph_lc_filter.h>
#include <ctl/hardware_preset/inverter_3ph/gmp_helios_3phganinv_lv.h>
#include <ctl/hardware_preset/mcu_board/iris_f280039c_node.h>

#ifdef __cplusplus
extern "C"
{
#endif

// User project prefix code
#include <sdpe_pgs_inv_gfl_common_settings.h>

/* 纭欢鏄犲皠锛氱涓�绾� AC-DC 涓夌浉 PWM 涓庣浜岀骇 Buck PWM銆� */
#define PHASE_U_BASE IRIS_EPWM7_BASE
#define PHASE_V_BASE IRIS_EPWM2_BASE
#define PHASE_W_BASE IRIS_EPWM3_BASE
#define BUCK_PWM_A_BASE IRIS_EPWM4_BASE
#define BUCK_PWM_B_BASE IRIS_EPWM5_BASE
#define PWM_ENABLE_PORT IRIS_GPIO2
#define PWM_RESET_PORT IRIS_GPIO3
#define BUZZER_PORT IRIS_GPIO1

/* 纭欢鏄犲皠锛�6 璺� ADC 鐗╃悊閲忋��
 * ADC_CH1 -> Ui/Uab, ADC_CH2 -> Ii/Ia,
 * ADC_CH3 -> Um, ADC_CH4 -> Im, ADC_CH5 -> Uo, ADC_CH6 -> Io.
 */
#define INV_UA_RESULT_BASE ADC_CH1_RESULT_BASE
#define INV_UA ADC_CH1
#define INV_UB_RESULT_BASE ADC_CH1_RESULT_BASE
#define INV_UB ADC_CH1
#define INV_UC_RESULT_BASE ADC_CH1_RESULT_BASE
#define INV_UC ADC_CH1
#define INV_IA_RESULT_BASE ADC_CH2_RESULT_BASE
#define INV_IA ADC_CH2
#define INV_IB_RESULT_BASE ADC_CH2_RESULT_BASE
#define INV_IB ADC_CH2
#define INV_IC_RESULT_BASE ADC_CH2_RESULT_BASE
#define INV_IC ADC_CH2
#define INV_UU_RESULT_BASE ADC_CH9_RESULT_BASE
#define INV_UU ADC_CH9
#define INV_UV_RESULT_BASE ADC_CH10_RESULT_BASE
#define INV_UV ADC_CH10
#define INV_UW_RESULT_BASE ADC_CH11_RESULT_BASE
#define INV_UW ADC_CH11
#define INV_IU_RESULT_BASE ADC_CH4_RESULT_BASE
#define INV_IU ADC_CH4
#define INV_IV_RESULT_BASE ADC_CH5_RESULT_BASE
#define INV_IV ADC_CH5
#define INV_IW_RESULT_BASE ADC_CH6_RESULT_BASE
#define INV_IW ADC_CH6
#define INV_VBUS_RESULT_BASE ADC_CH3_RESULT_BASE
#define INV_VBUS ADC_CH3
#define INV_IBUS_RESULT_BASE ADC_CH4_RESULT_BASE
#define INV_IBUS ADC_CH4
#define BUCK_VIN_RESULT_BASE ADC_CH3_RESULT_BASE
#define BUCK_VIN ADC_CH3
#define BUCK_IL_RESULT_BASE ADC_CH4_RESULT_BASE
#define BUCK_IL ADC_CH4
#define BUCK_VOUT_RESULT_BASE ADC_CH5_RESULT_BASE
#define BUCK_VOUT ADC_CH5
#define BUCK_IO_RESULT_BASE ADC_CH6_RESULT_BASE
#define BUCK_IO ADC_CH6
#define SYSTEM_LED IRIS_LED1
#define CONTROLLER_LED IRIS_LED2

//=================================================================================================
/**
 * @brief Project metadata.
 */

#define PGS_INV_GFL_IRIS_SDPE_PROJECT_ID "pgs_inv_gfl_f280039c_iris_node"
#define PGS_INV_GFL_IRIS_SDPE_PROJECT_SUITE "pgs_inv_GFL_inverter"
#define PGS_INV_GFL_IRIS_SDPE_PROJECT_VERSION "1.0.0"
#define PGS_INV_GFL_IRIS_SDPE_PROJECT_UPDATED_AT "2026-07-15"

//=================================================================================================
/**
 * @brief PWM.
 */

/**
 * @brief IRIS Helios gate path uses the validated inverted PWM command polarity.
 */
#define PWM_MODULATOR_USING_NEGATIVE_LOGIC (1)

/**
 * @brief Enable the second-stage Buck hardware binding on F280039C IRIS.
 */
#define PGS_ENABLE_BUCK_STAGE

//=================================================================================================
/**
 * @brief Commissioning.
 */

/**
 * @brief Incremental control level; level 5 enables the cascaded P/Q power loop.
 *        Options: (1), (2), (3), (4), (5)
 */
#define BUILD_LEVEL (5)

//=================================================================================================
/**
 * @brief Sampling.
 */

/**
 * @brief Only Ia is wired in this target mapping; the second phase input is zero-filled in xplt.ctl_interface.h.
 *        Options: (2), (3)
 */
#define GFL_CURRENT_SAMPLE_PHASE_MODE (2)

/**
 * @brief ADC_CH1 samples Uab. Ubc is zero-filled in xplt.ctl_interface.h because no second line-voltage channel is wired.
 *        Options: (1), (2), (3)
 */
#define GFL_VOLTAGE_SAMPLE_PHASE_MODE (1)

//=================================================================================================
/**
 * @brief Requirement bindings.
 */

/**
 * @brief Startup delay in milliseconds.
 */
#define CTRL_STARTUP_DELAY (100)

/**
 * @brief Current-loop and PWM update frequency in hertz.
 */
#define CONTROLLER_FREQUENCY (20e3)

/**
 * @brief IRIS ePWM compare range at 20 kHz.
 */
#define CTRL_PWM_CMP_MAX (3000 - 1)

/**
 * @brief IRIS ePWM dead-band count.
 */
#define CTRL_PWM_DEADBAND_CMP (50)

/**
 * @brief F280039C system clock in hertz.
 */
#define CTRL_SYS_FREQUENCY (120e6)

/**
 * @brief C2000 millisecond tick divider.
 */
#define DSP_C2000_DSP_TIME_DIV (CTRL_SYS_FREQUENCY / 1000 / CTRL_PWM_CMP_MAX / 2)

/**
 * @brief ADC reference voltage.
 */
#define CTRL_ADC_VOLTAGE_REF (3.3f)

/**
 * @brief DC-bus per-unit voltage base.
 */
#define CTRL_DCBUS_VOLTAGE (80.0f)

/**
 * @brief SVPWM phase-voltage base.
 */
#define CTRL_VOLTAGE_BASE (CTRL_DCBUS_VOLTAGE / 1.73205081f)

/**
 * @brief Phase-current per-unit base in amperes.
 */
#define CTRL_CURRENT_BASE (10.0f)

/**
 * @brief Grid-filter inductance from the selected Harmonia entity.
 */
#define GFL_GRID_FILTER_INDUCTANCE_H (HARMONIA_3PH_LC_FILTER_INDUCTANCE_H)

/**
 * @brief Grid-filter capacitance from the selected Harmonia entity.
 */
#define GFL_GRID_FILTER_CAPACITANCE_F (HARMONIA_3PH_LC_FILTER_CAPACITANCE_F)

/**
 * @brief Grid-current sensitivity in volts per ampere.
 */
#define CTRL_GRID_CURRENT_SENSITIVITY (HARMONIA_3PH_LC_FILTER_PH_CURRENT_SENSITIVITY_MV_A * 0.001f)

/**
 * @brief Grid-current zero bias.
 */
#define CTRL_GRID_CURRENT_BIAS (HARMONIA_3PH_LC_FILTER_PH_CURRENT_ZERO_BIAS_V)

/**
 * @brief Grid-voltage sensing gain.
 */
#define CTRL_GRID_VOLTAGE_SENSITIVITY (HARMONIA_3PH_LC_FILTER_PH_VOLTAGE_SENSE_GAIN)

/**
 * @brief Grid-voltage sensing bias.
 */
#define CTRL_GRID_VOLTAGE_BIAS (HARMONIA_3PH_LC_FILTER_PH_VOLTAGE_SENSE_BIAS_V)

/**
 * @brief Validated Helios phase-current sensitivity in volts per ampere.
 */
#define CTRL_INVERTER_CURRENT_SENSITIVITY (0.05f)

/**
 * @brief Helios phase-current zero bias.
 */
#define CTRL_INVERTER_CURRENT_BIAS (1.65f)

/**
 * @brief Helios phase-voltage sensing gain.
 */
#define CTRL_INVERTER_VOLTAGE_SENSITIVITY (0.02738589f)

/**
 * @brief Helios phase-voltage sensing bias.
 */
#define CTRL_INVERTER_VOLTAGE_BIAS (0.0f)

/**
 * @brief DC-link current sensitivity in volts per ampere.
 */
#define CTRL_DC_CURRENT_SENSITIVITY (0.02475f)

/**
 * @brief DC-link current zero bias.
 */
#define CTRL_DC_CURRENT_BIAS (1.65f)

/**
 * @brief DC-link voltage sensing gain.
 */
#define CTRL_DC_VOLTAGE_SENSITIVITY (0.02738589f)

/**
 * @brief DC-link voltage sensing bias.
 */
#define CTRL_DC_VOLTAGE_BIAS (0.0f)

/**
 * @brief Buck PWM and sensing parameters for F280039C IRIS hardware binding.
 */
#define BUCK_PWM_CMP_MAX (CTRL_PWM_CMP_MAX)
#define BUCK_ADC_REFERENCE_V (CTRL_ADC_VOLTAGE_REF)
#define BUCK_VOLTAGE_SENSITIVITY_V_V (CTRL_DC_VOLTAGE_SENSITIVITY)
#define BUCK_VOLTAGE_BIAS_V (CTRL_DC_VOLTAGE_BIAS)
#define BUCK_CURRENT_SENSITIVITY_V_A (CTRL_DC_CURRENT_SENSITIVITY)
#define BUCK_CURRENT_BIAS_V (CTRL_DC_CURRENT_BIAS)
#define BUCK_OUTPUT_VOLTAGE_REF_PU (36.0f / CTRL_DCBUS_VOLTAGE)
#define BUCK_OUTPUT_OVERVOLTAGE_PU (38.0f / CTRL_DCBUS_VOLTAGE)
#define BUCK_INPUT_UVLO_PU (68.0f / CTRL_DCBUS_VOLTAGE)
#define BUCK_CURRENT_LIMIT_PU (0.32f)
#define BUCK_HARD_CURRENT_TRIP_PU (0.38f)
#define BUCK_CURRENT_PI_LIMIT_PU (0.30f)
#define BUCK_DUTY_MAX (0.95f)
#define BUCK_DUTY_MIN (0.02f)
#define BUCK_VOLTAGE_LOOP_FREQUENCY_HZ (2000.0f)
#define BUCK_VOLTAGE_LOOP_DIVIDER ((uint32_t)(CONTROLLER_FREQUENCY / BUCK_VOLTAGE_LOOP_FREQUENCY_HZ))
#define BUCK_VOLTAGE_KP (3.42f)
#define BUCK_VOLTAGE_KI (279.0f)
#define BUCK_CURRENT_KP (0.534f)
#define BUCK_CURRENT_KI (39.3f)
#define BUCK_VOLTAGE_FILTER_FC_HZ (1500.0f)
#define BUCK_CURRENT_FILTER_FC_HZ (5000.0f)
#define BUCK_REFERENCE_SLEW_PU_S (1.0f)
#define BUCK_READY_DELAY_TICKS ((uint32_t)(CONTROLLER_FREQUENCY * 0.05f))

// User project tail code
#if (BUILD_LEVEL < 1) || (BUILD_LEVEL > 5)
#error BUILD_LEVEL_must_be_between_1_and_5
#endif

#ifdef __cplusplus
}
#endif

#endif // _PROJECT_SDPE_PGS_INV_GFL_IRIS_SETTINGS_H_
