//###########################################################################
//
// FILE:    dbgmcu.h
//
// TITLE:   Driver for DBGMCU.
//
// VERSION: 1.0.1
//
// DATE:    2026-12-18
//
//###########################################################################
// $Copyright:
// Copyright (C) 2024 Geehy Semiconductor - http://www.geehy.com/
//
// You may not use this file except in compliance with the
// GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
//
// The program is only for reference, which is distributed in the hope
// that it will be useful and instructional for customers to develop
// their software. Unless required by applicable law or agreed to in
// writing, the program is distributed on an "AS IS" BASIS, WITHOUT
// ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
// See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
// and limitations under the License.
// $
//
// Modifications:
// - 2026-12-18:
// 1. Rename DBGMCU_DEBUG_HALT_LINA to DBGMCU_DEBUG_HALT_LIN.
// 2. Return device ID and revision ID from DBGMCU_getIDCode.
// 3. Drive debug stop, global timestamp halt, real-time mode, and interrupt-run
//    mode from DBGMCU_CFG.
//
//###########################################################################

#ifndef DBGMCU_H
#define DBGMCU_H

//*****************************************************************************
//
// If building with a C++ compiler, make all of the definitions in this header
// have a C binding.
//
//*****************************************************************************
#ifdef __cplusplus
extern "C"
{
#endif

//*****************************************************************************
//
//! \addtogroup dbgmcu_api DBGMCU
//! @{
//
//*****************************************************************************

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_dbgmcu.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "cpu.h"

//*****************************************************************************
//
//! Values that can be passed to DBGMCU_enableGlobalTimestampHalt(),
//! DBGMCU_disableGlobalTimestampHalt(), DBGMCU_enableRealTimeMode(),
//! DBGMCU_disableRealTimeMode(), DBGMCU_enableIntRunMode(),
//! DBGMCU_disableIntRunMode(), DBGMCU_enableDebugHaltSignal() and
//! DBGMCU_disableDebugHaltSignal() as the \e core parameter.
//
//*****************************************************************************
typedef enum
{
    DBGMCU_CORE_CPU0,
    DBGMCU_CORE_CPU1
} DBGMCU_CoreSelect;

//*****************************************************************************
//
//! Values that can be passed to DBGMCU_enableDebugHaltSignal() and
//! DBGMCU_disableDebugHaltSignal() as the \e signal parameter.
//
//*****************************************************************************
typedef enum
{
    DBGMCU_DEBUG_HALT_PWM1   = 0x3000U,
    DBGMCU_DEBUG_HALT_PWM2   = 0x3001U,
    DBGMCU_DEBUG_HALT_PWM3   = 0x3002U,
    DBGMCU_DEBUG_HALT_PWM4   = 0x3003U,
    DBGMCU_DEBUG_HALT_PWM5   = 0x3004U,
    DBGMCU_DEBUG_HALT_PWM6   = 0x3005U,
    DBGMCU_DEBUG_HALT_PWM7   = 0x3006U,
    DBGMCU_DEBUG_HALT_PWM8   = 0x3007U,
    DBGMCU_DEBUG_HALT_CAP1   = 0x3008U,
    DBGMCU_DEBUG_HALT_CAP2   = 0x3009U,
    DBGMCU_DEBUG_HALT_CAP3   = 0x300AU,
    DBGMCU_DEBUG_HALT_CAP4   = 0x300BU,
    DBGMCU_DEBUG_HALT_CAP5   = 0x300CU,
    DBGMCU_DEBUG_HALT_CAP6   = 0x300DU,
    DBGMCU_DEBUG_HALT_CAP7   = 0x300EU,
    DBGMCU_DEBUG_HALT_COMP1  = 0x3010U,
    DBGMCU_DEBUG_HALT_COMP2  = 0x3011U,
    DBGMCU_DEBUG_HALT_COMP3  = 0x3012U,
    DBGMCU_DEBUG_HALT_COMP4  = 0x3013U,
    DBGMCU_DEBUG_HALT_COMP5  = 0x3014U,
    DBGMCU_DEBUG_HALT_COMP6  = 0x3015U,
    DBGMCU_DEBUG_HALT_COMP7  = 0x3016U,
    DBGMCU_DEBUG_HALT_QEP1   = 0x3018U,
    DBGMCU_DEBUG_HALT_QEP2   = 0x3019U,
    DBGMCU_DEBUG_HALT_LIN    = 0x3800U,
    DBGMCU_DEBUG_HALT_UARTA  = 0x3801U,
    DBGMCU_DEBUG_HALT_SPIA   = 0x3802U,
    DBGMCU_DEBUG_HALT_I2C    = 0x3803U,
    DBGMCU_DEBUG_HALT_CANA   = 0x3804U,
    DBGMCU_DEBUG_HALT_UARTB  = 0x3809U,
    DBGMCU_DEBUG_HALT_SPIB   = 0x380AU,
    DBGMCU_DEBUG_HALT_CANB   = 0x380CU,
    DBGMCU_DEBUG_HALT_FLB1   = 0x3810U,
    DBGMCU_DEBUG_HALT_FLB2   = 0x3811U,
    DBGMCU_DEBUG_HALT_FLB3   = 0x3812U,
    DBGMCU_DEBUG_HALT_FLB4   = 0x3813U,
    DBGMCU_DEBUG_HALT_WDT    = 0x4000U,
    DBGMCU_DEBUG_HALT_TMR0   = 0x4008U,
    DBGMCU_DEBUG_HALT_TMR1   = 0x4009U,
    DBGMCU_DEBUG_HALT_TMR2   = 0x400AU,
    DBGMCU_DEBUG_HALT_DMA    = 0x400BU
} DBGMCU_DebugHaltSignal;

//*****************************************************************************
//
// Prototypes for the APIs.
//
//*****************************************************************************
//*****************************************************************************
//
//! Retrieves the DBGMCU ID code.
//!
//! \param devId is a pointer to the location where the Device ID will be stored.
//! \param revId is a pointer to the location where the Revision ID will be stored.
//!
//! This function reads the DBGMCU ID code from the hardware and separates it
//! into the Device ID and the Revision ID, which are stored at the
//! locations pointed to by devId and revId, respectively.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_getIDCode(uint16_t *devId, uint16_t *revId)
{
    *devId = (uint16_t)(HWREG(DBGMCU_BASE + DBGMCU_O_IDCODE) &
                        DBGMCU_IDCODE_DEV_ID_M);
    *revId = (uint16_t)((HWREG(DBGMCU_BASE + DBGMCU_O_IDCODE) &
                         DBGMCU_IDCODE_REV_ID_M) >>
                        DBGMCU_IDCODE_REV_ID_S);
}

//*****************************************************************************
//
//! Enables the stop mode debugging
//!
//! This function enables the stop mode debugging.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableStopModeDebug(void)
{
    HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |= DBGMCU_CFG_DBG_STOP_EN;
}

//*****************************************************************************
//
//! Disables the stop mode debugging
//!
//! This function disables the stop mode debugging.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableStopModeDebug(void)
{
    HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &= ~DBGMCU_CFG_DBG_STOP_EN;
}

//*****************************************************************************
//
//! Enables the global timestamp halt
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function enables the global timestamp halt.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableGlobalTimestampHalt(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |= DBGMCU_CFG_CPU0_GTS_HALT;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |= DBGMCU_CFG_CPU1_GTS_HALT;
    }
}

//*****************************************************************************
//
//! Disables the global timestamp halt.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function disables the global timestamp halt.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableGlobalTimestampHalt(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &= ~DBGMCU_CFG_CPU0_GTS_HALT;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &= ~DBGMCU_CFG_CPU1_GTS_HALT;
    }
}

//*****************************************************************************
//
//! Enables the real-time mode.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function enables the real-time mode, which allows ISRs to be serviced
//! in DEBUG HALT.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableRealTimeMode(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |=
            DBGMCU_CFG_CPU0_REAL_TIME_MODE;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |=
            DBGMCU_CFG_CPU1_REAL_TIME_MODE;
    }
}

//*****************************************************************************
//
//! Disables the real-time mode.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function disables the real-time mode, which prohibits ISRs from being
//! serviced in DEBUG HALT.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableRealTimeMode(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &=
            ~DBGMCU_CFG_CPU0_REAL_TIME_MODE;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &=
            ~DBGMCU_CFG_CPU1_REAL_TIME_MODE;
    }
}

//*****************************************************************************
//
//! Enables the interrupt run mode.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function enables the interrupt run mode, which allows ISRs to be
//! halted in real-time mode.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableIntRunMode(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |=
            DBGMCU_CFG_CPU0_INT_RUN_MODE;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |=
            DBGMCU_CFG_CPU1_INT_RUN_MODE;
    }
}

//*****************************************************************************
//
//! Disables the interrupt run mode.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//!
//! This function disables the interrupt run mode, which prohibits ISRs from
//! being halted in real-time mode.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableIntRunMode(DBGMCU_CoreSelect core)
{
    if(core == DBGMCU_CORE_CPU0)
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &=
            ~DBGMCU_CFG_CPU0_INT_RUN_MODE;
    }
    else
    {
        HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &=
            ~DBGMCU_CFG_CPU1_INT_RUN_MODE;
    }
}

//*****************************************************************************
//
//! Enables the external trigger output.
//!
//! This function enables the external trigger output, which means that TRGIO
//! is connected to TRGOUT.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableExternalTriggerOutput(void)
{
    HWREG(DBGMCU_BASE + DBGMCU_O_CFG) |= DBGMCU_CFG_TRGOEN;
}

//*****************************************************************************
//
//! Disables the external trigger output.
//!
//! This function disables the external trigger output, which means that TRGIO
//! is connected to TRGIN.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableExternalTriggerOutput(void)
{
    HWREG(DBGMCU_BASE + DBGMCU_O_CFG) &= ~DBGMCU_CFG_TRGOEN;
}

//*****************************************************************************
//
//! Enables the DEBUG HALT signal for peripheral.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//! \param signal is the DEBUG HALT signal to be enabled, specified as only
//! one of the \b DBGMCU_DebugHaltSignal values.
//!
//! This function enables the DEBUG HALT signal that affects the behavior of
//! peripheral during emulation.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_enableDebugHaltSignal(DBGMCU_CoreSelect core,
                             DBGMCU_DebugHaltSignal signal)
{
    uint32_t dbgRegAddr;
    uint32_t shiftAmt;

    //
    // Get the debug register address
    //
    dbgRegAddr = DBGMCU_BASE + (((uint32_t)signal >> 8U) & 0xFFU) +
                 ((core == DBGMCU_CORE_CPU0) ? 0U : 4U);

    //
    // Get the peripheral's shift in register
    //
    shiftAmt = (uint32_t)signal & 0xFFU;

    //
    // Enable the DEBUG HALT signal for peripheral
    //
    HWREG(dbgRegAddr) |= (1U << shiftAmt);
}

//*****************************************************************************
//
//! Disables the DEBUG HALT signal for peripheral.
//!
//! \param core is the core related to debugging, specified as
//! \b DBGMCU_CORE_CPU0 or \b DBGMCU_CORE_CPU1.
//! \param signal is the DEBUG HALT signal to be disabled, specified as only
//! one of the \b DBGMCU_DEBUG_HALT_???? values.
//!
//! This function disables the DEBUG HALT signal and prevents DEBUG HALT from
//! affecting the behavior of peripheral during emulation.
//!
//! \return None.
//
//*****************************************************************************
static inline void
DBGMCU_disableDebugHaltSignal(DBGMCU_CoreSelect core,
                              DBGMCU_DebugHaltSignal signal)
{
    uint32_t dbgRegAddr;
    uint32_t shiftAmt;

    //
    // Get the debug register address
    //
    dbgRegAddr = DBGMCU_BASE + (((uint32_t)signal >> 8U) & 0xFFU) +
                 ((core == DBGMCU_CORE_CPU0) ? 0U : 4U);

    //
    // Get the peripheral's shift in register
    //
    shiftAmt = (uint32_t)signal & 0xFFU;

    //
    // Disable the DEBUG HALT signal for peripheral
    //
    HWREG(dbgRegAddr) &= ~(1U << shiftAmt);
}

//*****************************************************************************
//
// Close the Doxygen group.
//! @}
//
//*****************************************************************************

//*****************************************************************************
//
// Mark the end of the C bindings section for C++ compilers.
//
//*****************************************************************************
#ifdef __cplusplus
}
#endif

#endif // DBGMCU_H
