
//
// THIS IS A DEMO SOURCE CODE FOR GMP LIBRARY.
//
// User should add all necessary GMP config macro in this file.
//
// WARNING: This file must be kept in the include search path during compilation.
//

#ifndef _FILE_XPLT_PERIPHERAL_H_
#define _FILE_XPLT_PERIPHERAL_H_

#ifdef __cplusplus
extern "C"
{
#endif // __cplusplus

#include <gmp_core.h>

// controller settings
#include "../sdpe_mgr/sdpe_pgs_inv_gfl_iris_settings.h"

// select ADC PTR interface
#include <ctl/component/interface/adc_ptr_channel.h>

#include <core/dev/pil_core.h>
#include <core/dev/display/ht16k33.h>

//=================================================================================================
// definitions of peripheral

// inverter side voltage feedback
extern tri_ptr_adc_channel_t uuvw;
extern adc_gt uuvw_src[3];

// inverter side current feedback
extern tri_ptr_adc_channel_t iuvw;
extern adc_gt iuvw_src[3];

// grid side voltage feedback
extern tri_ptr_adc_channel_t vabc;
extern adc_gt vabc_src[3];

// grid side current feedback
extern tri_ptr_adc_channel_t iabc;
extern adc_gt iabc_src[3];

// DC bus current & voltage feedback
extern ptr_adc_channel_t udc;
extern adc_gt udc_src;
extern ptr_adc_channel_t idc;
extern adc_gt idc_src;

#if defined PGS_ENABLE_BUCK_STAGE
extern ptr_adc_channel_t buck_il;
extern adc_gt buck_il_src;
extern ptr_adc_channel_t buck_vin;
extern adc_gt buck_vin_src;
extern ptr_adc_channel_t buck_vout;
extern adc_gt buck_vout_src;
extern ptr_adc_channel_t buck_io;
extern adc_gt buck_io_src;
#endif

extern iic_halt iic_bus;
extern ht16k33_dev_t ht16k33;

void flush_dl_tx_buffer(void);
void flush_dl_rx_buffer(void);
void reset_controller(void);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // _FILE_PERIPHERAL_H_
