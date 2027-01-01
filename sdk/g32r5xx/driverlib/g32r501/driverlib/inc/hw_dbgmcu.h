//###########################################################################
//
// FILE:    hw_dbgmcu.h
//
// TITLE:   Definitions for the DBGMCU registers.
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
// 1. Rename the control register and bit fields to DBGMCU_CFG.
// 2. Name the ID-code fields device ID and revision ID, with a 12-bit device ID
//    mask.
//
//###########################################################################

#ifndef HW_DBGMCU_H
#define HW_DBGMCU_H

//*************************************************************************************************
//
// The following are defines for the DBGMCU register offsets
//
//*************************************************************************************************
#define DBGMCU_O_IDCODE          0x0U    // Device ID register
#define DBGMCU_O_CFG             0x4U    // Debug MCU configuration register
#define DBGMCU_O_APB1CFG0        0x30U   // CPU0 APB1 Debug MCU configuration register
#define DBGMCU_O_APB1CFG1        0x34U   // CPU1 APB1 Debug MCU configuration register
#define DBGMCU_O_APB2CFG0        0x38U   // CPU0 APB2 Debug MCU configuration register
#define DBGMCU_O_APB2CFG1        0x3CU   // CPU1 APB2 Debug MCU configuration register
#define DBGMCU_O_AHB1CFG0        0x40U   // CPU0 AHB1 Debug MCU configuration register
#define DBGMCU_O_AHB1CFG1        0x44U   // CPU1 AHB1 Debug MCU configuration register


//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_IDCODE register
//
//*************************************************************************************************
#define DBGMCU_IDCODE_DEV_ID_S   0U
#define DBGMCU_IDCODE_DEV_ID_M   0xFFFU        // Device ID
#define DBGMCU_IDCODE_REV_ID_S   16U
#define DBGMCU_IDCODE_REV_ID_M   0xFFFF0000U   // Revision ID

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_CFG register
//
//*************************************************************************************************
#define DBGMCU_CFG_DBG_STOP_EN           0x1U          // Enable the system clock when MCU is debugged in stop mode
#define DBGMCU_CFG_CPU0_GTS_HALT         0x40U         // The global timestamp is stop when CPU0 enters HALT mode
#define DBGMCU_CFG_CPU1_GTS_HALT         0x80U         // The global timestamp is stop when CPU1 enters HALT mode
#define DBGMCU_CFG_CPU0_REAL_TIME_MODE   0x10000U      // CPU0 real-time mode (ISRs serviced in DEBUG HALT)
#define DBGMCU_CFG_CPU1_REAL_TIME_MODE   0x20000U      // CPU1 real-time mode (ISRs serviced in DEBUG HALT)
#define DBGMCU_CFG_CPU0_INT_RUN_MODE     0x40000U      // Interrupt run cannot enter HALT when CPU0 in real-time mode
#define DBGMCU_CFG_CPU1_INT_RUN_MODE     0x80000U      // Interrupt run cannot enter HALT when CPU1 in real-time mode
#define DBGMCU_CFG_TRGOEN                0x10000000U   // TRGIO direction select / trigger output enable

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_APB1CFG0 register
//
//*************************************************************************************************
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM1     0x1U         // Configure PWM1 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM2     0x2U         // Configure PWM2 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM3     0x4U         // Configure PWM3 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM4     0x8U         // Configure PWM4 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM5     0x10U        // Configure PWM5 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM6     0x20U        // Configure PWM6 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM7     0x40U        // Configure PWM7 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_PWM8     0x80U        // Configure PWM8 Work Status When CPU0 is in HALT mode

#define DBGMCU_APB1CFG0_DBG_CPU0_CAP1     0x100U       // Configure CAP1 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP2     0x200U       // Configure CAP2 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP3     0x400U       // Configure CAP3 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP4     0x800U       // Configure CAP4 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP5     0x1000U      // Configure CAP5 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP6     0x2000U      // Configure CAP6 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_CAP7     0x4000U      // Configure CAP7 Work Status When CPU0 is in HALT mode

#define DBGMCU_APB1CFG0_DBG_CPU0_COMP1    0x10000U     // Configure COMP1 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP2    0x20000U     // Configure COMP2 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP3    0x40000U     // Configure COMP3 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP4    0x80000U     // Configure COMP4 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP5    0x100000U    // Configure COMP5 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP6    0x200000U    // Configure COMP6 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_COMP7    0x400000U    // Configure COMP7 Work Status When CPU0 is in HALT mode

#define DBGMCU_APB1CFG0_DBG_CPU0_QEP1     0x1000000U   // Configure QEP1 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB1CFG0_DBG_CPU0_QEP2     0x2000000U   // Configure QEP2 Work Status When CPU0 is in HALT mode

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_APB1CFG1 register
//
//*************************************************************************************************
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM1     0x1U         // Configure PWM1 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM2     0x2U         // Configure PWM2 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM3     0x4U         // Configure PWM3 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM4     0x8U         // Configure PWM4 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM5     0x10U        // Configure PWM5 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM6     0x20U        // Configure PWM6 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM7     0x40U        // Configure PWM7 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_PWM8     0x80U        // Configure PWM8 Work Status When CPU1 is in HALT mode

#define DBGMCU_APB1CFG1_DBG_CPU1_CAP1     0x100U       // Configure CAP1 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP2     0x200U       // Configure CAP2 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP3     0x400U       // Configure CAP3 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP4     0x800U       // Configure CAP4 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP5     0x1000U      // Configure CAP5 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP6     0x2000U      // Configure CAP6 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_CAP7     0x4000U      // Configure CAP7 Work Status When CPU1 is in HALT mode

#define DBGMCU_APB1CFG1_DBG_CPU1_COMP1    0x10000U     // Configure COMP1 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP2    0x20000U     // Configure COMP2 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP3    0x40000U     // Configure COMP3 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP4    0x80000U     // Configure COMP4 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP5    0x100000U    // Configure COMP5 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP6    0x200000U    // Configure COMP6 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_COMP7    0x400000U    // Configure COMP7 Work Status When CPU1 is in HALT mode

#define DBGMCU_APB1CFG1_DBG_CPU1_QEP1     0x1000000U   // Configure QEP1 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB1CFG1_DBG_CPU1_QEP2     0x2000000U   // Configure QEP2 Work Status When CPU1 is in HALT mode

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_APB2CFG0 register
//
//*************************************************************************************************
#define DBGMCU_APB2CFG0_DBG_CPU0_LIN         0x1U       // Configure LIN Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_UARTA       0x2U       // Configure UARTA Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_SPIA        0x4U       // Configure SPIA Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_I2C         0x8U       // Configure I2C Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_CANA        0x10U      // Configure CANA Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_UARTB       0x200U     // Configure UARTB Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_SPIB        0x400U     // Configure SPIB Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_CANB        0x1000U    // Configure CANB Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_FLB1        0x10000U   // Configure FLB1 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_FLB2        0x20000U   // Configure FLB2 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_FLB3        0x40000U   // Configure FLB3 Work Status When CPU0 is in HALT mode
#define DBGMCU_APB2CFG0_DBG_CPU0_FLB4        0x80000U   // Configure FLB4 Work Status When CPU0 is in HALT mode

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_APB2CFG1 register
//
//*************************************************************************************************
#define DBGMCU_APB2CFG1_DBG_CPU1_LIN         0x1U       // Configure LIN Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_UARTA       0x2U       // Configure UARTA Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_SPIA        0x4U       // Configure SPIA Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_I2C         0x8U       // Configure I2C Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_CANA        0x10U      // Configure CANA Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_UARTB       0x200U     // Configure UARTB Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_SPIB        0x400U     // Configure SPIB Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_CANB        0x1000U    // Configure CANB Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_FLB1        0x10000U   // Configure FLB1 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_FLB2        0x20000U   // Configure FLB2 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_FLB3        0x40000U   // Configure FLB3 Work Status When CPU1 is in HALT mode
#define DBGMCU_APB2CFG1_DBG_CPU1_FLB4        0x80000U   // Configure FLB4 Work Status When CPU1 is in HALT mode

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_AHB1CFG0 register
//
//*************************************************************************************************
#define DBGMCU_AHB1CFG0_DBG_CPU0_WDT     0x1U     // Configure WDT Work Status When CPU0 is in HALT mode
#define DBGMCU_AHB1CFG0_DBG_CPU0_TMR0    0x100U   // Configure TMR0 Work Status When CPU0 is in HALT mode
#define DBGMCU_AHB1CFG0_DBG_CPU0_TMR1    0x200U   // Configure TMR1 Work Status When CPU0 is in HALT mode
#define DBGMCU_AHB1CFG0_DBG_CPU0_TMR2    0x400U   // Configure TMR2 Work Status When CPU0 is in HALT mode
#define DBGMCU_AHB1CFG0_DBG_CPU0_DMA     0x800U   // Configure DMA Work Status When CPU0 is in HALT mode

//*************************************************************************************************
//
// The following are defines for the bit fields in the DBGMCU_AHB1CFG1 register
//
//*************************************************************************************************
#define DBGMCU_AHB1CFG1_DBG_CPU1_WDT     0x1U     // Configure WDT Work Status When CPU1 is in HALT mode
#define DBGMCU_AHB1CFG1_DBG_CPU1_TMR0    0x100U   // Configure TMR0 Work Status When CPU1 is in HALT mode
#define DBGMCU_AHB1CFG1_DBG_CPU1_TMR1    0x200U   // Configure TMR1 Work Status When CPU1 is in HALT mode
#define DBGMCU_AHB1CFG1_DBG_CPU1_TMR2    0x400U   // Configure TMR2 Work Status When CPU1 is in HALT mode
#define DBGMCU_AHB1CFG1_DBG_CPU1_DMA     0x800U   // Configure DMA Work Status When CPU1 is in HALT mode

#endif
