//
// THIS IS A DEMO SOURCE CODE FOR GMP LIBRARY.
//
// User should add all declarations of user objects in this file.
//
// WARNING: This file must be kept in the include search path during compilation.
//

#include <core/dev/at_device.h>

#include <core/pm/function_scheduler.h>
#if !defined SPECIFY_PC_ENVIRONMENT
#include <core/dev/display/ht16k33.h>
#endif // !defined SPECIFY_PC_ENVIRONMENT

#ifndef _FILE_USER_MAIN_H_
#define _FILE_USER_MAIN_H_

#ifdef __cplusplus
extern "C"
{
#endif

//=================================================================================================
// global variables

extern cia402_sm_t cia402_sm;
extern ctrl_gt g_pgs_inv_pf_set_user;
#if !defined SPECIFY_PC_ENVIRONMENT
extern iic_halt iic_bus;
extern ht16k33_dev_t ht16k33;
#endif // !defined SPECIFY_PC_ENVIRONMENT

#ifndef SPECIFY_PC_TEST_ENV

#endif // SPECIFY_PC_TEST_ENV

//=================================================================================================
// global functions

//
// User should implement this 3 functions at least
//
void init(void);
void mainloop(void);
void setup_peripheral(void);

//
// For Controller projects user should implement the following functions
//
void ctl_init(void);
void ctl_mainloop(void);

gmp_task_status_t tsk_startup(gmp_task_t* tsk);
#if !defined SPECIFY_PC_ENVIRONMENT
gmp_task_status_t tsk_pgs_inv_ui_key(gmp_task_t* tsk);
gmp_task_status_t tsk_pgs_inv_ui_display(gmp_task_t* tsk);
void pgs_inv_ui_init(void);
void pgs_inv_ui_sample_measurements(void);
#endif // !defined SPECIFY_PC_ENVIRONMENT

#ifdef __cplusplus
}
#endif

#endif // _FILE_USER_MAIN_H_
