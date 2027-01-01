//###########################################################################
//
// FILE:    canfd.h
//
// TITLE:   G32R502 CANFD driver API definitions.
//
// VERSION: 1.0.1
//
// DATE:    2026-12-18
//
//###########################################################################
// $Copyright:
// Copyright (C) 2026 Geehy Semiconductor - http://www.geehy.com/
// Copyright (C) 2016 Texas Instruments Incorporated - http://www.ti.com/
//
// Redistribution and use in source and binary forms, with or without 
// modification, are permitted provided that the following conditions 
// are met:
// 
//   Redistributions of source code must retain the above copyright 
//   notice, this list of conditions and the following disclaimer.
// 
//   Redistributions in binary form must reproduce the above copyright
//   notice, this list of conditions and the following disclaimer in the 
//   documentation and/or other materials provided with the   
//   distribution.
// 
//   Neither the name of Texas Instruments Incorporated nor the names of
//   its contributors may be used to endorse or promote products derived
//   from this software without specific prior written permission.
// 
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT 
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, 
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT 
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE 
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
// $
//
// Modifications:
// - 2026-06-30:
// 1. Modified macro definitions and module naming and OTP addresses and offsets.
// - 2026-12-18:
// 1. Add extern on public prototypes and move CANFD_isBaseValid to a DEBUG
//    inline in this header.
// 2. Add CANFD_wideMessageMarkerEnable and CANFD_isWideMessageMarkerEnable.
//
//###########################################################################
#ifndef CANFD_H_
#define CANFD_H_

//*****************************************************************************
//
// Include Files
//
//*****************************************************************************

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __G32R502XX__
#include "inc/hw_canfd.h"
#include "inc/hw_canfdss.h"
#include "inc/hw_memmap.h"
#include <stdbool.h>
#include "inc/hw_types_canfd.h"
#include "cpu.h"
#include "sysctl.h"


//! \addtogroup canfd_api CANFD
//! @{

//*****************************************************************************
//
// Macros & Typedefs
//
//*****************************************************************************

//! CANFD MSG RAM BANK number for ECC AGGR.
//!
#define CANFD_MSGRAM_RAM_NUM                                       (0U)

//! Maximum Number of Rx Buffers.
//!
#define CANFD_MSGRAM_RX_BUFFER_MAX                                 (64U)

//! Maximum Number of Tx Buffers.
//!
#define CANFD_MSGRAM_TX_BUFFER_MAX                                  (32U)

//! Macro for standard Message ID filter.
//!
#define CANFD_MSGRAM_STD_ID_FILTER_SIZE_WORDS                       (1U)

//! Macro for extended Message ID filter.
//!
#define CANFD_MSGRAM_EXT_ID_FILTER_SIZE_WORDS                        (2U)

//! Macro for Tx Event FIFO element size.
//!
#define CANFD_MSGRAM_TX_EVENT_FIFO_SIZE_WORDS                         (2U)

//! Macro for Interrupt Line enable mask.
//!
#define CANFD_MSGRAM_INTR_LINE_EN_MASK   ((CANFD_ILE_EINT0_MASK | CANFD_ILE_EINT1_MASK))


//! Macro defines mask for all the interrupts status for CANFD.
//!
#define CANFD_INTR_MASK_ALL   (CANFD_IR_RF0N_MASK |                              \
                              CANFD_IR_RF0W_MASK |                              \
                              CANFD_IR_RF0F_MASK |                              \
                              CANFD_IR_RF0L_MASK |                              \
                              CANFD_IR_RF1N_MASK |                              \
                              CANFD_IR_RF1W_MASK |                              \
                              CANFD_IR_RF1F_MASK |                              \
                              CANFD_IR_RF1L_MASK |                              \
                              CANFD_IR_HPM_MASK |                               \
                              CANFD_IR_TC_MASK |                                \
                              CANFD_IR_TCF_MASK |                               \
                              CANFD_IR_TFE_MASK |                               \
                              CANFD_IR_TEFN_MASK |                              \
                              CANFD_IR_TEFW_MASK |                              \
                              CANFD_IR_TEFF_MASK |                              \
                              CANFD_IR_TEFL_MASK |                              \
                              CANFD_IR_TSW_MASK |                               \
                              CANFD_IR_MRAF_MASK |                              \
                              CANFD_IR_TOO_MASK |                               \
                              CANFD_IR_DRX_MASK |                               \
                              CANFD_IR_ELO_MASK |                               \
                              CANFD_IR_EP_MASK |                                \
                              CANFD_IR_EW_MASK |                                \
                              CANFD_IR_BO_MASK |                                \
                              CANFD_IR_WDI_MASK |                               \
                              CANFD_IR_PEA_MASK |                               \
                              CANFD_IR_PED_MASK |                               \
                              CANFD_IR_ARA_MASK)

//! Maximum payload supported by CAN-FD protocol in bytes.
//!
#define CANFD_MAX_PAYLOAD_BYTES                          (64U)

//*****************************************************************************
//
// These macro definitions are used to specify Standard Filter Types to
// set the sft values of the struct CANFD_StdMsgIDFilterElement
// used as a parameter in the function CANFD_addStdMsgIDFilter()
//
//*****************************************************************************

//! Range filter from filter ID 1 to filter ID 2
//!
#define CANFD_STDFILT_RANGE                             (0U)
//! Dual ID filter for filter ID 1 or filter ID 2
//!
#define CANFD_STDFILT_DUAL                              (1U)
//! Classic filter: ID 1 = filter, ID 2 = mask
//!
#define CANFD_STDFILT_CLASSIC                           (2U)
//! Filter element disabled
//!
#define CANFD_STDFILT_DISABLED                          (3U)

//*****************************************************************************
//
// These macro definitions are used to specify Standard Filter Element
// Configurations to set the sfec values of the struct CANFD_StdMsgIDFilterElement
// used as a parameter in the function CANFD_addStdMsgIDFilter()
//
//*****************************************************************************

//! Filter element disabled
//!
#define CANFD_STDFILTEC_DISABLE                          (0U)
//! Store in RX FIFO 0 if filter matches
//!
#define CANFD_STDFILTEC_FIFO0                            (1U)
//! Store in RX FIFO 1 if filter matches
//!
#define CANFD_STDFILTEC_FIFO1                            (2U)
//! Reject ID if filter matches
//!
#define CANFD_STDFILTEC_REJECT                           (3U)
//! Set priority if filter matches
//!
#define CANFD_STDFILTEC_PRI                              (4U)
//! Set priority and store in RX FIFO 0 if filter matches
//!
#define CANFD_STDFILTEC_PRI_FIFO0                        (5U)
//! Set priority and store in RX FIFO 1 if filter matches
//!
#define CANFD_STDFILTEC_PRI_FIFO1                        (6U)
//! Store in RX Buffer
//!
#define CANFD_STDFILTEC_RXBUFF                           (7U)

//*****************************************************************************
//
// Structures and Enums
//
//*****************************************************************************

//*****************************************************************************
//
//! Enum to select the CANFD interrupt lines.
//
//*****************************************************************************
typedef enum
{
    //! CANFD interrupt line 0
    CANFD_INTR_LINE_NUM_0 = 0U,
    //! CANFD interrupt line 1
    CANFD_INTR_LINE_NUM_1 = 1U
}CANFD_IntrLineNum;

//*****************************************************************************
//
//! Enum to represent the CANFD Identifier Type.
//
//*****************************************************************************
typedef enum
{
    //! 11bit CANFD Identifier
    CANFD_ID_TYPE_11_BIT = 0U,
    //! 29bit CANFD Identifier
    CANFD_ID_TYPE_29_BIT = 1U
}CANFD_IdType;

//*****************************************************************************
//
//! Enum to represent the CANFD mode of operation.
//
//*****************************************************************************
typedef enum
{
    //! CANFD normal mode
    CANFD_OPERATION_MODE_NORMAL = 0U,
    //! CANFD SW initialization mode
    CANFD_OPERATION_MODE_SW_INIT = 1U
}CANFD_OperationMode;

//*****************************************************************************
//
//! Enum to represent the CANFD Message RAM type.
//
//*****************************************************************************
typedef enum
{
    //! CANFD Msg RAM buffers
    CANFD_MEM_TYPE_BUF = 0U,
    //! CANFD Msg RAM FIFO/Queue
    CANFD_MEM_TYPE_FIFO = 1U
}CANFD_MemType;

//*****************************************************************************
//
//! Enum to represent the CANFD Rx FIFO number.
//
//*****************************************************************************
typedef enum
{
    //! CANFD Rx FIFO 0
    CANFD_RX_FIFO_NUM_0 = 0U,
    //! CANFD Rx FIFO 1
    CANFD_RX_FIFO_NUM_1 = 1U
}CANFD_RxFIFONum;

//*****************************************************************************
//
//! Enum to represent the CANFD pin type.
//
//*****************************************************************************
typedef enum
{
    //! CANFD Rx Pin
    CANFD_PIN_TYPE_RX = 0U,
    //! CANFD Tx Pin
    CANFD_PIN_TYPE_TX = 1U
}CANFD_PinType;

//*****************************************************************************
//
//! Enum to represent FIFO/Buffer element Size.
//
//*****************************************************************************
typedef enum
{
    //! 8 byte data field
    CANFD_ELEM_SIZE_8BYTES = 0U,
    //! 12 byte data field
    CANFD_ELEM_SIZE_12BYTES = 1U,
    //! 16 byte data field
    CANFD_ELEM_SIZE_16BYTES = 2U,
    //! 20 byte data field
    CANFD_ELEM_SIZE_20BYTES = 3U,
    //! 24 byte data field
    CANFD_ELEM_SIZE_24BYTES = 4U,
    //! 32 byte data field
    CANFD_ELEM_SIZE_32BYTES = 5U,
    //! 48 byte data field
    CANFD_ELEM_SIZE_48BYTES = 6U,
    //! 64 byte data field
    CANFD_ELEM_SIZE_64BYTES = 7U
}CANFD_ElemSize;

//*****************************************************************************
//
//! Enum to represent the CANFD time-out counter configuration.
//
//*****************************************************************************
typedef enum
{
    //! Continuous operation Mode
    CANFD_TIMEOUT_SELECT_CONT = 0U,
    //! Timeout controlled by Tx Event FIFO
    CANFD_TIMEOUT_SELECT_TX_EVENT_FIFO = 1U,
    //! Timeout controlled by Rx FIFO 0
    CANFD_TIMEOUT_SELECT_RX_FIFO0 = 2U,
    //! Timeout controlled by Rx FIFO 1
    CANFD_TIMEOUT_SELECT_RX_FIFO1 = 3U
}CANFD_TimeOutSelect;

//*****************************************************************************
//
//! Enum for CANFD interrupts.
//
//*****************************************************************************
typedef enum
{
    //! Rx FIFO 0 New Message interrupt
    CANFD_INTR_SRC_RX_FIFO0_NEW_MSG = CANFD_IR_RF0N_MASK,
    //! Rx FIFO 0 Watermark Reached interrupt
    CANFD_INTR_SRC_RX_FIFO0_WATERMARK = CANFD_IR_RF0W_MASK,
    //! Rx FIFO 0 Full interrupt
    CANFD_INTR_SRC_RX_FIFO0_FULL = CANFD_IR_RF0F_MASK,
    //! Rx FIFO 0 Message Lost interrupt
    CANFD_INTR_SRC_RX_FIFO0_MSG_LOST = CANFD_IR_RF0L_MASK,
    //! Rx FIFO 1 New Message interrupt
    CANFD_INTR_SRC_RX_FIFO1_NEW_MSG = CANFD_IR_RF1N_MASK,
    //! Rx FIFO 1 Watermark Reached interrupt
    CANFD_INTR_SRC_RX_FIFO1_WATERMARK = CANFD_IR_RF1W_MASK,
    //! Rx FIFO 1 Full interrupt
    CANFD_INTR_SRC_RX_FIFO1_FULL = CANFD_IR_RF1F_MASK,
    //! Rx FIFO 1 Message Lost interrupt
    CANFD_INTR_SRC_RX_FIFO1_MSG_LOST = CANFD_IR_RF1L_MASK,
    //! High Priority Message interrupt
    CANFD_INTR_SRC_HIGH_PRIO_MSG = CANFD_IR_HPM_MASK,
    //! Transmission Completed interrupt
    CANFD_INTR_SRC_TRANS_COMPLETE = CANFD_IR_TC_MASK,
    //! Transmission Cancellation Finished interrupt
    CANFD_INTR_SRC_TRANS_CANCEL_FINISH = CANFD_IR_TCF_MASK,
    //! Tx FIFO Empty interrupt
    CANFD_INTR_SRC_TX_FIFO_EMPTY = CANFD_IR_TFE_MASK,
    //! Tx Event FIFO New Entry interrupt
    CANFD_INTR_SRC_TX_EVT_FIFO_NEW_ENTRY = CANFD_IR_TEFN_MASK,
    //! Tx Event FIFO Watermark Reached interrupt
    CANFD_INTR_SRC_TX_EVT_FIFO_WATERMARK = CANFD_IR_TEFW_MASK,
    //! Tx Event FIFO Full interrupt
    CANFD_INTR_SRC_TX_EVT_FIFO_FULL = CANFD_IR_TEFF_MASK,
    //! Tx Event FIFO Element Lost interrupt
    CANFD_INTR_SRC_TX_EVT_FIFO_ELEM_LOST = CANFD_IR_TEFL_MASK,
    //! Timestamp Wraparound interrupt
    CANFD_INTR_SRC_TIMESTAMP_WRAPAROUND = CANFD_IR_TSW_MASK,
    //! Message RAM Access Failure interrupt
    CANFD_INTR_SRC_MSG_RAM_ACCESS_FAILURE = CANFD_IR_MRAF_MASK,
    //! Timeout Occurred interrupt
    CANFD_INTR_SRC_TIMEOUT = CANFD_IR_TOO_MASK,
    //! Message stored to Dedicated Rx Buffer interrupt
    CANFD_INTR_SRC_DEDICATED_RX_BUFF_MSG = CANFD_IR_DRX_MASK,
    //! Error Logging Overflow interrupt
    CANFD_INTR_SRC_ERR_LOG_OVRFLW = CANFD_IR_ELO_MASK,
    //! Error Passive interrupt
    CANFD_INTR_SRC_ERR_PASSIVE = CANFD_IR_EP_MASK,
    //! Warning Status interrupt
    CANFD_INTR_SRC_WARNING_STATUS = CANFD_IR_EW_MASK,
    //! Bus_Off Status interrupt
    CANFD_INTR_SRC_BUS_OFF_STATUS = CANFD_IR_BO_MASK,
    //! Watchdog Interrupt
    CANFD_INTR_SRC_WATCHDOG = CANFD_IR_WDI_MASK,
    //! Protocol Error in Arbitration Phase interrupt
    CANFD_INTR_SRC_PROTOCOL_ERR_ARB = CANFD_IR_PEA_MASK,
    //! Protocol Error in Data Phase interrupt
    CANFD_INTR_SRC_PROTOCOL_ERR_DATA = CANFD_IR_PED_MASK,
    //! Access to Reserved Address interrupt
    CANFD_INTR_SRC_RES_ADDR_ACCESS = CANFD_IR_ARA_MASK
}CANFD_IntrSrc;

//*****************************************************************************
//
//! Enum to represent the ECC Error Types.
//
//*****************************************************************************
typedef enum
{
    //! ECC Single Error Correction
    CANFD_ECC_ERR_TYPE_SEC = 0U,
    //! ECC Double Error Detection
    CANFD_ECC_ERR_TYPE_DED = 1U
}CANFD_ECCErrType;

//*****************************************************************************
//
//! Enum to select the CANFD Loopback mode.
//
//*****************************************************************************
typedef enum
{
    //! Internal Loop Back Mode
    //! This mode can be used for hot self-test and will not affect bus state.
    CANFD_LPBK_MODE_INTERNAL = 0U,
    //! External Loop Back Mode
    //! The CANFD module treats its own transmitted messages as received
    //! messages and stores them (if they pass acceptance filtering) into an
    //! Rx Buffer or an Rx FIFO. This mode will affect bus state.
    CANFD_LPBK_MODE_EXTERNAL = 1U
}CANFD_LpbkMode;

//*****************************************************************************
//
//! Enum to represent CANFD's communication state.
//
//*****************************************************************************
typedef enum
{
    //! CANFD is synchronizing on CAN communication
    CANFD_COM_STATE_SYNCHRONIZING = 0U,
    //! CANFD is neither receiver nor transmitter
    CANFD_COM_STATE_IDLE = 1U,
    //! CANFD is operating as receiver
    CANFD_COM_STATE_RECEIVER = 2U,
    //! CANFD is operating as transmitter
    CANFD_COM_STATE_TRANSMITTER = 3U
}CANFD_ComState;

//*****************************************************************************
//
//! Enum to represent CANFD's Error Code.
//
//*****************************************************************************
typedef enum
{
    //! No error occurred since the last error code was reset by
    //! successful reception or transmission.
    CANFD_ERR_CODE_NO_ERROR = 0U,
    //! More than 5 equal bits in a sequence have occurred in a part of
    //! a received message where this is not allowed.
    CANFD_ERR_CODE_STUFF_ERROR = 1U,
    //! A fixed format part of a received frame has the wrong format.
    CANFD_ERR_CODE_FORM_ERROR = 2U,
    //! The message transmitted by the CANFD module was not acknowledged
    //! by another node.
    CANFD_ERR_CODE_ACK_ERROR = 3U,
    //! During transmission (except arbitration), the device wanted to send a
    //! recessive level but the monitored bus value was dominant.
    CANFD_ERR_CODE_BIT1_ERROR = 4U,
    //! During transmission (or acknowledge / error / overload flag), the
    //! device wanted to send a dominant level but the monitored bus value was
    //! recessive. During Bus_Off recovery this status is set each time a
    //! sequence of 11 recessive bits has been monitored.
    CANFD_ERR_CODE_BIT0_ERROR = 5U,
    //! The CRC check sum of a received message was incorrect.
    CANFD_ERR_CODE_CRC_ERROR = 6U,
    //! No CAN bus event was detected since the last CPU read of protocol
    //! status (reading protocol status re-initializes the last error code
    //! to 7).
    CANFD_ERR_CODE_NO_CHANGE = 7U
}CANFD_ErrCode;

//*****************************************************************************
//
//! Enum to determine the clock source that will be set up via a call to
//! the CANFD_selectClockSource() API.
//
//*****************************************************************************
typedef enum
{
    //! Select APBCLK
    CANFD_CLOCK_SOURCE_APB      = 0x0,

    //! Select external crystal (XTAL)
    CANFD_CLOCK_SOURCE_XTAL     = 0x1,

    //! Auxiliary Clock Input Source
    CANFD_CLOCK_SOURCE_AUXCLK   = 0x2

} CANFD_ClockSource;

//*****************************************************************************
//
//! Structure for bit timing calculation.
//!
//! Bit timing related to data phase will be valid only in case where
//! CANFD is put in CAN-FD mode and will be '0' otherwise.
//
//*****************************************************************************
typedef struct
{
    //! Nominal Baud Rate Pre-scaler. Range:[0x0-0x1FF]
    uint32_t nomRatePrescalar;
    //! Nominal Time segment before sample point. Range:[0x0-0xFF]
    uint32_t nomTimeSeg1;
    //! Nominal Time segment after sample point. Range:[0x0-0x7F]
    uint32_t nomTimeSeg2;
    //! Nominal (Re)Synchronization Jump Width. Range:[0x0-0x7F]
    uint32_t nomSynchJumpWidth;
    //! Data Baud Rate Pre-scaler. Range:[0x0-0x1F]
    uint32_t dataRatePrescalar;
    //! Data Time segment before sample point. Range:[0x0-0x1F]
    uint32_t dataTimeSeg1;
    //! Data Time segment after sample point. Range:[0x0-0xF]
    uint32_t dataTimeSeg2;
    //! Data (Re)Synchronization Jump Width. Range:[0x0-0xF]
    uint32_t dataSynchJumpWidth;
}CANFD_BitTimingParams;

//*****************************************************************************
//
//! Structure for CANFD Transmitter Delay Compensation parameters.
//
//*****************************************************************************
typedef struct
{
    //! Transmitter Delay Compensation Filter Window Length. Range:[0x0-0x7F]
    uint32_t tdcf;
    //! Transmitter Delay Compensation Offset. Range:[0x0-0x7F]
    uint32_t tdco;
}CANFD_TDCConfig;

//*****************************************************************************
//
//! Structure for CANFD Global Filter Configuration parameters.
//
//*****************************************************************************
typedef struct
{
    //! Reject Remote Frames Extended
    //! 0 = Filter remote frames with 29-bit extended IDs
    //! 1 = Reject all remote frames with 29-bit extended IDs
    uint32_t rrfe;
    //! Reject Remote Frames Standard
    //! 0 = Filter remote frames with 11-bit standard IDs
    //! 1 = Reject all remote frames with 11-bit standard IDs
    uint32_t rrfs;
    //! Accept Non-matching Frames Extended
    //! 0 = Accept in Rx FIFO 0; 1 = Accept in Rx FIFO 1; others = Reject
    uint32_t anfe;
    //! Accept Non-matching Frames Standard
    //! 0 = Accept in Rx FIFO 0; 1 = Accept in Rx FIFO 1; others = Reject
    uint32_t anfs;
}CANFD_GlobalFiltConfig;

//*****************************************************************************
//
//! Structure for CANFD initialization parameters.
//
//*****************************************************************************
typedef struct
{
    //! FD Operation Enable. 0 = disabled; 1 = enabled
    uint32_t       fdMode;
    //! Bit Rate Switch Enable (valid only when FD mode is enabled).
    //! 0 = disabled; 1 = enabled
    uint32_t       brsEnable;
    //! Transmit Pause. 0 = disabled; 1 = enabled
    uint32_t       txpEnable;
    //! Edge Filtering during Bus Integration.
    //! 0 = disabled; 1 = two consecutive dominant tq required
    uint32_t       efbi;
    //! Protocol Exception Handling Disable.
    //! 0 = handling enabled; 1 = handling disabled
    uint32_t       pxhddisable;
    //! Disable Automatic Retransmission.
    //! 0 = retransmission enabled; 1 = retransmission disabled
    uint32_t       darEnable;
    //! CANFD wake-up interrupt enable. 0 = Disabled; 1 = Enabled
    uint32_t       wakeIntEnable;
    //! Start value of the Message RAM Watchdog Counter. Range:[0x0-0xFF]
    uint32_t       wdcPreload;
    //! Transmitter Delay Compensation parameters. Refer #CANFD_TDCConfig.
    CANFD_TDCConfig tdcConfig;
    //! Transmitter Delay Compensation Enable. 0 = disabled; 1 = enabled
    uint32_t       tdcEnable;
}CANFD_InitParams;

//*****************************************************************************
//
//! Structure for CANFD configuration parameters.
//
//*****************************************************************************
typedef struct
{
    //! Bus Monitoring Mode. 0 = disabled; 1 = enabled
    uint32_t              monEnable;
    //! Restricted Operation Mode. 0 = Normal; 1 = Restricted active.
    //! Do not combine with test modes.
    uint32_t              asmEnable;
    //! Timestamp Counter Prescaler. Range:[0x0-0xF]
    uint32_t              tsPrescalar;
    //! Timestamp source selection.
    //! 00 = Timestamp counter value always 0x0000
    //! 01 = Timestamp counter incremented per tsPrescalar
    //! 10 = External timestamp counter value
    //! 11 = Same as 00
    //! For 10, also configure #CANFD_extTSCounterConfig() and
    //! #CANFD_extTSCounterEnable().
    uint32_t              tsSelect;
    //! Time-out counter source select. Refer #CANFD_TimeOutSelect.
    uint32_t              timeoutSelect;
    //! Start value of the Timeout Counter (down-counter).
    //! Decremented in multiples of CAN bit times [1-16] per tsPrescalar.
    //! Range:[0x0-0xFFFF]
    uint32_t              timeoutPreload;
    //! Time-out Counter Enable. 0 = disabled; 1 = enabled
    uint32_t              timeoutCntEnable;
    //! Global Filter Configuration parameters. Refer #CANFD_GlobalFiltConfig.
    CANFD_GlobalFiltConfig filterConfig;
}CANFD_ConfigParams;

//*****************************************************************************
//
//! Structure for CANFD error logging counters status.
//
//*****************************************************************************
typedef struct
{
    //! Transmit Error Counter
    uint32_t transErrLogCnt;
    //! Receive Error Counter
    uint32_t recErrCnt;
    //! Receive Error Passive.
    //! 0 = below error passive level (128); 1 = reached error passive level
    uint32_t rpStatus;
    //! CAN Error Logging
    uint32_t canErrLogCnt;
}CANFD_ErrCntStatus;

//*****************************************************************************
//
//! Structure for CANFD protocol status.
//
//*****************************************************************************
typedef struct
{
    //! Last Error Code. Refer #CANFD_ErrCode
    uint32_t lastErrCode;
    //! Activity - Monitors the module's CAN communication state.
    //! Refer #CANFD_ComState
    uint32_t act;
    //! Error Passive. 0 = Error_Active; 1 = Error_Passive
    uint32_t errPassive;
    //! Warning Status. 0 = both counters below 96; 1 = at least one reached 96
    uint32_t warningStatus;
    //! Bus_Off Status. 0 = not Bus_Off; 1 = Bus_Off
    uint32_t busOffStatus;
    //! Data Phase Last Error Code. Refer #CANFD_ErrCode
    uint32_t dlec;
    //! ESI flag of last received CAN FD Message. 0 = not set; 1 = set
    uint32_t resi;
    //! BRS flag of last received CAN FD Message. 0 = not set; 1 = set
    uint32_t rbrs;
    //! Received a CAN FD Message. 0 = none since last clear; 1 = FD message received
    uint32_t rfdf;
    //! Protocol Exception Event. 0 = none since last read; 1 = occurred
    uint32_t pxe;
    //! Transmitter Delay Compensation Value
    uint32_t tdcv;
}CANFD_ProtocolStatus;

//*****************************************************************************
//
//! Structure for CANFD Message RAM Configuration Parameters.
//!
//! Message RAM can contain following sections:
//! Standard ID filters, Extended ID filters, TX FIFO(or TX Q),
//! TX Buffers, TX EventFIFO, RX FIFO0, RX FIFO1, RX Buffer.
//! Note: If particular section in the RAM is not used then its size
//! should be initialized to '0'
//! (Number of buffers in case of Tx/Rx buffer).
//
//*****************************************************************************
typedef struct
{
    //! Standard ID Filter List Start Address
    uint32_t flssa;
    //! List Size: Standard ID. 0 = none; 1-127 = count; >128 treated as 128
    uint32_t lss;
    //! Extended ID Filter List Start Address
    uint32_t flesa;
    //! List Size: Extended ID. 0 = none; 1-64 = count; >64 treated as 64
    uint32_t lse;
    //! Tx Buffers Start Address
    uint32_t txStartAddr;
    //! Number of Dedicated Transmit Buffers. 0 = none; 1-32 = count; >32 as 32
    uint32_t txBufNum;
    //! Transmit FIFO/Queue Size. 0 = none; 1-32 = count; >32 as 32
    uint32_t txFIFOSize;
    //! Tx FIFO/Queue Mode. 0 = Tx FIFO; 1 = Tx Queue
    uint32_t txBufMode;
    //! Tx Buffer Element Size
    uint32_t txBufElemSize;
    //! Tx Event FIFO Start Address
    uint32_t txEventFIFOStartAddr;
    //! Event FIFO Size. 0 = disabled; 1-32 = count; >32 as 32
    uint32_t txEventFIFOSize;
    //! Tx Event FIFO Watermark. 0/others = disabled; 1-32 = level
    uint32_t txEventFIFOWaterMark;
    //! Rx FIFO0 Start Address
    uint32_t rxFIFO0startAddr;
    //! Rx FIFO0 Size. 0 = none; 1-64 = count; >64 as 64
    uint32_t rxFIFO0size;
    //! Rx FIFO0 Watermark. 0/others = disabled; 1-63 = level
    uint32_t rxFIFO0waterMark;
    //! Rx FIFO0 Operation Mode. 0 = blocking; 1 = overwrite
    uint32_t rxFIFO0OpMode;
    //! Rx FIFO1 Start Address
    uint32_t rxFIFO1startAddr;
    //! Rx FIFO1 Size. 0 = none; 1-64 = count; >64 as 64
    uint32_t rxFIFO1size;
    //! Rx FIFO1 Watermark. 0/others = disabled; 1-63 = level
    uint32_t rxFIFO1waterMark;
    //! Rx FIFO1 Operation Mode. 0 = blocking; 1 = overwrite
    uint32_t rxFIFO1OpMode;
    //! Rx Buffer Start Address
    uint32_t rxBufStartAddr;
    //! Rx Buffer Element Size
    uint32_t rxBufElemSize;
    //! Rx FIFO0 Element Size
    uint32_t rxFIFO0ElemSize;
    //! Rx FIFO1 Element Size
    uint32_t rxFIFO1ElemSize;
}CANFD_MsgRAMConfigParams;

//*****************************************************************************
//
//! Structure for CANFD High Priority Message.
//
//*****************************************************************************
typedef struct
{
    //! Buffer Index. Only valid when message storage indicator is 100b.
    uint32_t bufIdx;
    //! Message Storage Indicator.
    //! 00 = No FIFO selected; 01 = FIFO message lost;
    //! 10 = Message stored in FIFO 0; 11 = Message stored in FIFO 1
    uint32_t msi;
    //! Filter Index
    uint32_t filterIdx;
    //! Matching filter list. 0 = Standard; 1 = Extended
    uint32_t filterList;
}CANFD_HighPriorityMsgInfo;

//*****************************************************************************
//
//! Structure for CANFD new data flag for Rx buffer.
//
//*****************************************************************************
typedef struct
{
    //! New data flag for Rx buffer no. 0 to 31
    uint32_t statusLow;
    //! New data flag for Rx buffer no. 32 to 63
    uint32_t statusHigh;
}CANFD_RxNewDataStatus;

//*****************************************************************************
//
//! Structure for CANFD Rx FIFO Status.
//
//*****************************************************************************
typedef struct
{
    //! Rx FIFO number. Refer #CANFD_RxFIFONum
    uint32_t num;
    //! Rx FIFO Fill Level
    uint32_t fillLvl;
    //! Rx FIFO Get Index
    uint32_t getIdx;
    //! Rx FIFO Put Index
    uint32_t putIdx;
    //! Rx FIFO Full. 0 = not full; 1 = full
    uint32_t fifoFull;
    //! Rx FIFO Message Lost
    uint32_t msgLost;
}CANFD_RxFIFOStatus;

//*****************************************************************************
//
//! Structure for CANFD Tx FIFO Status.
//
//*****************************************************************************
typedef struct
{
    //! Tx FIFO Free Level
    uint32_t freeLvl;
    //! Tx FIFO Get Index. Reads as zero when Tx Queue is configured.
    uint32_t getIdx;
    //! Tx FIFO/Queue Put Index
    uint32_t putIdx;
    //! Tx FIFO/Queue Full. 0 = not full; 1 = full
    uint32_t fifoFull;
}CANFD_TxFIFOStatus;

//*****************************************************************************
//
//! Structure for CANFD Tx Event FIFO Status.
//
//*****************************************************************************
typedef struct
{
    //! Event FIFO Fill Level
    uint32_t fillLvl;
    //! Event FIFO Get Index
    uint32_t getIdx;
    //! Event FIFO Put Index
    uint32_t putIdx;
    //! Event FIFO Full. 0 = not full; 1 = full
    uint32_t fifoFull;
    //! Tx Event FIFO Element Lost.
    //! 0 = none lost; 1 = element lost (also after write to size-zero FIFO)
    uint32_t eleLost;
}CANFD_TxEventFIFOStatus;

//*****************************************************************************
//
//! Structure for ECC Error forcing.
//
//*****************************************************************************
typedef struct
{
    //! Error type to be forced. Refer #CANFD_ECCErrType.
    uint32_t errType;
    //! Row address where error needs to be applied.
    uint32_t rowNum;
    //! Column/Data bit flipped when single or double-bit force is set
    uint32_t bit1;
    //! Data bit flipped when double-bit force is set
    uint32_t bit2;
    //! Force Error once. 1 = inject error to the specified row only once
    uint32_t errOnce;
    //! Force error on the next RAM read
    uint32_t errForce;
}CANFD_ECCErrForceParams;

//*****************************************************************************
//
//! Structure for ECC Error Status.
//
//*****************************************************************************
typedef struct
{
    //! Single Bit Error Status. 0 = none pending; 1 = pending
    uint32_t secErr;
    //! Double Bit Error Status. 0 = none pending; 1 = pending
    uint32_t dedErr;
    //! Address of the error found (bits [9:0])
    uint32_t errorAddress;
    //! Data of the error found (32-bit)
    uint32_t errorData;
} CANFD_ECCErrStatus;



//*****************************************************************************
//
//! Structure for accessing Revision ID and Core Release Info of CANFD module.
//
//*****************************************************************************
typedef struct
{
    //! Time Stamp Day. Two digits, BCD-coded.
    uint32_t day;
    //! Time Stamp Month. Two digits, BCD-coded.
    uint32_t mon;
    //! Time Stamp Year. Single digit, BCD-coded.
    uint32_t year;
    //! Sub-step of Core Release. Single digit, BCD-coded.
    uint32_t subStep;
    //! Step of Core Release. Two digits, BCD-coded.
    uint32_t step;
    //! Core Release. Single digit, BCD-coded.
    uint32_t rel;
}CANFD_RevisionId;

//*****************************************************************************
//
//! Structure for accessing Revision ID of ECC AGGR.
//
//*****************************************************************************
typedef struct
{
    //! Scheme
    uint32_t scheme;
    //! Business Unit: 10 = Processors
    uint32_t bu;
    //! Module ID
    uint32_t modId;
    //! RTL revision
    uint32_t rtlRev;
    //! Major revision
    uint32_t major;
    //! Custom revision
    uint32_t custom;
    //! Minor revision
    uint32_t minor;
}CANFD_ECCAggrRevisionId;

//*****************************************************************************
//
//! Structure for CANFD ECC configuration parameters.
//
//*****************************************************************************
typedef struct
{
    //! 0 = Disable SRAM ECC check; 1 = Enable SRAM ECC check
    uint32_t eccEnable;
    //! 0 = Single-bit corrected interrupt disabled; 1 = enabled
    uint32_t becIntEnable;
    //! 0 = Multiple-bit uncorrectable interrupt disabled; 1 = enabled
    uint32_t beuIntEnable;
} CANFD_ECCConfigParams;

//*****************************************************************************
//
//! Structure for accessing Revision ID of ECC wrapper.
//
//*****************************************************************************
typedef struct
{
    //! Scheme
    uint32_t scheme;
    //! Business Unit: 10 = Processors
    uint32_t bu;
    //! Module ID
    uint32_t modId;
    //! RTL revision
    uint32_t rtlRev;
    //! Major revision
    uint32_t major;
    //! Custom revision
    uint32_t custom;
    //! Minor revision
    uint32_t minor;
}CANFD_ECCWrapRevisionId;

//*****************************************************************************
//
//! Structure for CANFD Tx Buffer element.
//
//*****************************************************************************
typedef struct
{
    //! Identifier
    uint32_t id;
    //! Remote Transmission Request. 0 = data frame; 1 = remote frame
    uint32_t rtr;
    //! Extended Identifier. 0 = 11-bit standard; 1 = 29-bit extended
    uint32_t xtd;
    //! Error State Indicator. 0 = ESI from error passive; 1 = ESI recessive
    uint32_t esi;
    //! Data Length Code. 0-8 bytes; 9-15 map to 8 (CAN) or 12..64 (FD)
    uint32_t dlc;
    //! Bit Rate Switching. 0 = without BRS; 1 = with BRS
    uint32_t brs;
    //! FD Format. 0 = Classic CAN; 1 = CAN FD
    uint32_t fdf;
    //! Event FIFO Control. 0 = do not store; 1 = store Tx events
    uint32_t efc;
    //! Message Marker
    uint32_t mm;
    //! Data bytes. Only first dlc number of bytes are valid.
    uint16_t  data[CANFD_MAX_PAYLOAD_BYTES];
}CANFD_TxBufElement;

//*****************************************************************************
//
//! Structure for CANFD Rx Buffer element.
//
//*****************************************************************************
typedef struct
{
    //! Identifier
    uint32_t id;
    //! Remote Transmission Request. 0 = data frame; 1 = remote frame
    uint32_t rtr;
    //! Extended Identifier. 0 = 11-bit standard; 1 = 29-bit extended
    uint32_t xtd;
    //! Error State Indicator. 0 = error active; 1 = error passive
    uint32_t esi;
    //! Rx Timestamp
    uint32_t rxts;
    //! Data Length Code. 0-8 bytes; 9-15 map to 8 (CAN) or 12..64 (FD)
    uint32_t dlc;
    //! Bit Rate Switching. 0 = without BRS; 1 = with BRS
    uint32_t brs;
    //! FD Format. 0 = Classic CAN; 1 = CAN FD
    uint32_t fdf;
    //! Filter Index
    uint32_t fidx;
    //! Accepted Non-matching Frame. 0 = matched FIDX; 1 = no filter match
    uint32_t anmf;
    //! Data bytes. Only first dlc number of bytes are valid.
    uint16_t  data[CANFD_MAX_PAYLOAD_BYTES];
}CANFD_RxBufElement;

//*****************************************************************************
//
//! Structure for CANFD Tx Event FIFO element.
//
//*****************************************************************************
typedef struct
{
    //! Identifier
    uint32_t id;
    //! Remote Transmission Request. 0 = data; 1 = remote frame transmitted
    uint32_t rtr;
    //! Extended Identifier. 0 = 11-bit standard; 1 = 29-bit extended
    uint32_t xtd;
    //! Error State Indicator. 0 = error active; 1 = error passive
    uint32_t esi;
    //! Tx Timestamp
    uint32_t txts;
    //! Data Length Code. 0-8 bytes; 9-15 map to 8 (CAN) or 12..64 (FD)
    uint32_t dlc;
    //! Bit Rate Switching. 0 = without BRS; 1 = with BRS
    uint32_t brs;
    //! FD Format. 0 = Classic CAN; 1 = CAN FD
    uint32_t fdf;
    //! Event Type. 01 = Tx event; 10 = Tx despite cancel (DAR); 00/11 reserved
    uint32_t et;
    //! Message Marker
    uint32_t mm;
}CANFD_TxEventFIFOElement;

//*****************************************************************************
//
//! Structure for CANFD Standard Message ID Filter Element.
//
//*****************************************************************************
typedef struct
{
    //! Standard Filter ID 2
    uint32_t sfid2;
    //! Standard Filter ID 1
    uint32_t sfid1;
    //! Standard Filter Element Configuration. Use CANFD_STDFILTEC_* macros.
    uint32_t sfec;
    //! Standard Filter Type. Use CANFD_STDFILT_* macros.
    uint32_t sft;
}CANFD_StdMsgIDFilterElement;

//*****************************************************************************
//
//! Structure for CANFD Extended Message ID Filter Element.
//
//*****************************************************************************
typedef struct
{
    //! Extended Filter ID 1
    uint32_t efid1;
    //! Extended Filter Element Configuration (same encoding as SFEC)
    uint32_t efec;
    //! Extended Filter ID 2
    uint32_t efid2;
    //! Extended Filter Type. 00 range; 01 dual; 10 classic; 11 range without mask
    uint32_t eft;
}CANFD_ExtMsgIDFilterElement;

//*****************************************************************************
//
// Global Variables
//
//*****************************************************************************

/* None */

//*****************************************************************************
//
// Function Declarations
//
//*****************************************************************************


//*****************************************************************************
//
//! Selects the specified clock source for the CANFD controller.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param source is the clock source to use for the CANFD controller.
//!
//! The \e source parameter can be any one of the following:
//! - \b CANFD_CLOCK_SOURCE_APB    - APBCLK (reset default)
//! - \b CANFD_CLOCK_SOURCE_XTAL   - External oscillator (XTAL)
//! - \b CANFD_CLOCK_SOURCE_AUXCLK - GPIO29 / AUXCLK
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_selectClockSource(uint32_t baseAddr, CANFD_ClockSource source);

//*****************************************************************************
//
//! Returns whether flexible data-rate operation is enabled.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return TRUE if flexible data-rate operation is enabled, otherwise FALSE.
//
//*****************************************************************************
extern uint32_t CANFD_isFDOpEnable(uint32_t baseAddr);

//*****************************************************************************
//
//! Enables or disables Wide Message Marker (CCCR.WMM).
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param enable is TRUE(1) for 16-bit Wide Message Marker, or FALSE(0) for
//! 8-bit markers. Only 0 or 1 is allowed; other values assert.
//!
//! When \e enable is TRUE, the Tx Event FIFO 16-bit internal timestamp is not
//! available. Write requires the CCCR configuration window (\c INIT=1 and
//! configuration change enabled). Call #CANFD_setOpMode with
//! #CANFD_OPERATION_MODE_SW_INIT before this function; the API unlocks and
//! re-locks protected CCCR access around the write.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_wideMessageMarkerEnable(uint32_t baseAddr,
                                          uint32_t enable);

//*****************************************************************************
//
//! Returns whether Wide Message Marker (CCCR.WMM) is enabled.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! Reads \c CCCR.WMM. Does not require configuration-change enable.
//! When WMM is TRUE, the Tx Event FIFO 16-bit internal timestamp is not
//! available.
//!
//! \return TRUE if Wide Message Marker is enabled, otherwise FALSE.
//
//*****************************************************************************
extern uint32_t CANFD_isWideMessageMarkerEnable(uint32_t baseAddr);

//*****************************************************************************
//
//! Checks whether Message RAM initialization is complete.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return TRUE if memory initialization is done, otherwise FALSE.
//
//*****************************************************************************
extern uint32_t CANFD_isMemInitDone(uint32_t baseAddr);

//*****************************************************************************
//
//! Starts Message RAM hardware initialization and waits for completion.
//!
//! Idempotent: returns #STW_SOK immediately if #CANFD_isMemInitDone is
//! already true. Call before #CANFD_msgRAMConfig, filter programming,
//! or Message RAM access. Required by the device manual before enabling
//! ECC via #CANFD_eccConfig; not invoked from #CANFD_init.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param timeoutCount is the poll iteration limit while waiting for
//!        RAM init done; use 0x000FFFFFU if unsure (same order as
//!        #CANFD_init internal timeouts).
//!
//! \return #STW_SOK on success, #STW_EFAIL on timeout.
//
//*****************************************************************************
extern int32_t CANFD_requestAndWaitMemInit(uint32_t baseAddr, uint32_t timeoutCount);

//*****************************************************************************
//
//! Sets the CANFD module mode of operation.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param mode is the mode of operation.
//!        Refer enum #CANFD_OperationMode.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_setOpMode(uint32_t baseAddr, uint32_t mode);

//*****************************************************************************
//
//! Returns the CANFD module mode of operation.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Mode of operation. Refer enum #CANFD_OperationMode.
//
//*****************************************************************************
extern uint32_t CANFD_getOpMode(uint32_t baseAddr);

//*****************************************************************************
//
//! Initializes the CANFD module.
//!
//! Does not perform Message RAM initialization; call
//! #CANFD_requestAndWaitMemInit before entering INIT mode when RAM
//! has not been initialized since reset.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param initParams are the initialization parameters.
//!        Refer struct #CANFD_InitParams.
//!
//! \return Initialization status.
//
//*****************************************************************************
extern int32_t CANFD_init(uint32_t baseAddr, const CANFD_InitParams *initParams);

//*****************************************************************************
//
//! Configures the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param configParams are the configuration parameters.
//!        Refer struct #CANFD_ConfigParams.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_config(uint32_t baseAddr, const CANFD_ConfigParams *configParams);

//*****************************************************************************
//
//! Enables or disables ECC on the Message RAM.
//!
//! Call only after Message RAM initialization
//! (#CANFD_requestAndWaitMemInit). BEC/BEU interrupts use dedicated
//! NVIC lines, not the main module interrupt status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param configParams are the ECC configuration parameters.
//!        Refer struct #CANFD_ECCConfigParams.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_eccConfig(uint32_t                    baseAddr,
                    const CANFD_ECCConfigParams *configParams);

//*****************************************************************************
//
//! Configures bit timings for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param configParams are the bit-timing configuration parameters.
//!        Refer struct #CANFD_BitTimingParams.
//!
//! \return Bit-timing configuration status.
//
//*****************************************************************************
extern int32_t CANFD_setBitTime(uint32_t                    baseAddr,
                        const CANFD_BitTimingParams *configParams);

//*****************************************************************************
//
//! Configures different sections of Message RAM.
//!
//! Message RAM must be initialized (#CANFD_requestAndWaitMemInit)
//! before this call. A receive-only layout (txBufNum=0 and
//! txFIFOSize=0) is valid and returns #STW_SOK.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param msgRAMConfigParams are the Message RAM configuration parameters.
//!        Refer struct #CANFD_MsgRAMConfigParams.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_msgRAMConfig(uint32_t                       baseAddr,
                          const CANFD_MsgRAMConfigParams *msgRAMConfigParams);

//*****************************************************************************
//
//! Configures the Extended ID AND Mask.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param idMask is the 29-bit Extended Id mask value.
//!
//! \return Extended ID AND Mask configuration status.
//
//*****************************************************************************
extern int32_t CANFD_setExtIDAndMask(uint32_t baseAddr, uint32_t idMask);

//*****************************************************************************
//
//! Writes a Tx message to Message RAM.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param memType selects the Message RAM region to write.
//!        Refer enum #CANFD_MemType.
//! \param bufNum is the buffer number where the message is written.
//!        Ignored if memType is FIFO/Q.
//! \param elem is the message object.
//!        Refer struct #CANFD_TxBufElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_writeMsgRam(uint32_t                 baseAddr,
                      uint32_t                 memType,
                      uint32_t                 bufNum,
                      const CANFD_TxBufElement *elem);

//*****************************************************************************
//
//! Sets a Tx Buffer Add Request.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param bufNum is the Tx Buffer number for which the request is added.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_txBufAddReq(uint32_t baseAddr, uint32_t bufNum);

//*****************************************************************************
//
//! Returns New Data Message Status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param newDataStatus receives the Rx Buffer new data status.
//!        Refer struct #CANFD_RxNewDataStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void  CANFD_getNewDataStatus(uint32_t              baseAddr,
                            CANFD_RxNewDataStatus *newDataStatus);

//*****************************************************************************
//
//! Clears New Data Message Status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param newDataStatus is the Rx Buffer new data status to clear.
//!        Refer struct #CANFD_RxNewDataStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void  CANFD_clearNewDataStatus(uint32_t                    baseAddr,
                              const CANFD_RxNewDataStatus *newDataStatus);

//*****************************************************************************
//
//! Reads a received message from Message RAM.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param memType selects the Message RAM region to read.
//!        Refer enum #CANFD_MemType.
//! \param bufNum is the buffer number to read from.
//!        Ignored if memType is FIFO/Q.
//! \param fifoNum is the FIFO number to read from.
//!        Refer enum #CANFD_RxFIFONum. Ignored if memType is buffer.
//! \param elem receives the message object.
//!        Refer struct #CANFD_RxBufElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_readMsgRam(uint32_t           baseAddr,
                     uint32_t           memType,
                     uint32_t           bufNum,
                     uint32_t           fifoNum,
                     CANFD_RxBufElement *elem);

//*****************************************************************************
//
//! Reads from the Tx Event FIFO.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param txEventElem receives the Tx Event FIFO message object.
//!        Refer struct #CANFD_TxEventFIFOElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_readTxEventFIFO(uint32_t           baseAddr,
                          CANFD_TxEventFIFOElement *txEventElem);

//*****************************************************************************
//
//! Adds a Standard Message ID Filter Element.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param filtNum is the filter number.
//! \param elem is the filter object.
//!        Refer struct #CANFD_StdMsgIDFilterElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_addStdMsgIDFilter(uint32_t                          baseAddr,
                            uint32_t                          filtNum,
                            const CANFD_StdMsgIDFilterElement *elem);

//*****************************************************************************
//
//! Adds an Extended Message ID Filter Element.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param filtNum is the filter number.
//! \param elem is the filter object.
//!        Refer struct #CANFD_ExtMsgIDFilterElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_addExtMsgIDFilter(uint32_t                          baseAddr,
                            uint32_t                          filtNum,
                            const CANFD_ExtMsgIDFilterElement *elem);

//*****************************************************************************
//
//! Enables or disables Loop Back Test Mode for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param lpbkMode is the loopback mode.
//!        Refer enum #CANFD_LpbkMode.
//! \param enable is TRUE to enable or FALSE to disable Loop Back Mode.
//!
//! This API can be called only when CANFD is in Software
//! Initialization mode of operation.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_lpbkModeEnable(uint32_t baseAddr,
                         uint32_t lpbkMode,
                         uint32_t enable);

//*****************************************************************************
//
//! Returns error counter status for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param errCounter receives the error counter status.
//!        Refer struct #CANFD_ErrCntStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void  CANFD_getErrCounters(uint32_t           baseAddr,
                          CANFD_ErrCntStatus *errCounter);

//*****************************************************************************
//
//! Returns protocol status for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param protStatus receives the protocol status.
//!        Refer struct #CANFD_ProtocolStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void  CANFD_getProtocolStatus(uint32_t             baseAddr,
                             CANFD_ProtocolStatus *protStatus);

//*****************************************************************************
//
//! Enables or disables interrupts.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param intrMask selects the interrupts to enable or disable.
//!        Refer enum #CANFD_IntrSrc.
//! \param enable is TRUE to enable or FALSE to disable the interrupt.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_enableIntr(uint32_t baseAddr, uint32_t intrMask, uint32_t enable);

//*****************************************************************************
//
//! Selects the interrupt line for the given interrupt sources.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param intrMask selects the interrupt sources.
//!        Refer enum #CANFD_IntrSrc.
//! \param lineNum is the interrupt line to select.
//!        Refer enum #CANFD_IntrLineNum.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_selectIntrLine(uint32_t baseAddr,
                         uint32_t intrMask,
                         uint32_t lineNum);

//*****************************************************************************
//
//! Returns the interrupt line selected for each interrupt.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Interrupt line select status.
//
//*****************************************************************************
extern uint32_t CANFD_getIntrLineSelectStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Enables or disables the selected interrupt line.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param lineNum is the interrupt line to select.
//!        Refer enum #CANFD_IntrLineNum.
//! \param enable is 1 to enable or 0 to disable the interrupt line.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_enableIntrLine(uint32_t baseAddr,
                         uint32_t lineNum,
                         uint32_t enable);

//*****************************************************************************
//
//! Returns interrupt status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Interrupt status.
//
//*****************************************************************************
extern uint32_t CANFD_getIntrStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Clears the interrupt status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param intrMask selects the interrupts whose status is cleared.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_clearIntrStatus(uint32_t baseAddr, uint32_t intrMask);

//*****************************************************************************
//
//! Returns High Priority Message Status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param hpm receives the high priority message status.
//!        Refer struct #CANFD_HighPriorityMsgInfo.
//!
//! \return None.
//
//*****************************************************************************
extern void  CANFD_getHighPriorityMsgStatus(uint32_t                  baseAddr,
                                    CANFD_HighPriorityMsgInfo *hpm);

//*****************************************************************************
//
//! Reads the High Priority message object from Message RAM.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param elem receives the message object.
//!        Refer struct #CANFD_RxBufElement.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_readHighPriorityMsgRam(uint32_t           baseAddr,
                                        CANFD_RxBufElement *elem);

//*****************************************************************************
//
//! Returns Rx FIFO status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param fifoStatus receives the Rx FIFO status.
//!        Refer struct #CANFD_RxFIFOStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_getRxFIFOStatus(uint32_t           baseAddr,
                          CANFD_RxFIFOStatus *fifoStatus);

//*****************************************************************************
//
//! Writes Rx FIFO Acknowledgement.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param fifoNum is the FIFO number.
//!        Refer enum #CANFD_RxFIFONum.
//! \param idx is the Rx FIFO Acknowledge Index.
//!
//! \return Acknowledgement status.
//
//*****************************************************************************
extern int32_t CANFD_writeRxFIFOAck(uint32_t baseAddr,
                            uint32_t fifoNum,
                            uint32_t idx);

//*****************************************************************************
//
//! Returns Tx FIFO status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param fifoStatus receives the Tx FIFO status.
//!        Refer struct #CANFD_TxFIFOStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_getTxFIFOQueStatus(uint32_t           baseAddr,
                             CANFD_TxFIFOStatus *fifoStatus);

//*****************************************************************************
//
//! Returns Tx Buffer Request Pending status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Tx Buffer Request Pending status.
//
//*****************************************************************************
extern uint32_t CANFD_getTxBufReqPend(uint32_t baseAddr);

//*****************************************************************************
//
//! Sets a Tx Buffer Cancellation Request.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param buffNum is the Tx Buffer number for the cancellation request.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_txBufCancellationReq(uint32_t baseAddr, uint32_t buffNum);

//*****************************************************************************
//
//! Returns Tx Buffer Transmission Occurred status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Tx Buffer Transmission Occurred status.
//
//*****************************************************************************
extern uint32_t CANFD_getTxBufTransmissionStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns Transmit Buffer Cancellation Finished status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Transmit Buffer Cancellation Finished status.
//
//*****************************************************************************
extern uint32_t CANFD_txBufCancellationStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Enables or disables Tx Buffer Transmission Interrupt.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param bufNum is the buffer number for which interrupt is enabled.
//! \param enable is TRUE to enable or FALSE to disable the interrupt.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_txBufTransIntrEnable(uint32_t baseAddr,
                                  uint32_t bufNum,
                                  uint32_t enable);

//*****************************************************************************
//
//! Enables or disables Tx Buffer Cancellation Finished Interrupt.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param bufNum is the buffer number for which interrupt is enabled.
//! \param enable is TRUE to enable or FALSE to disable the interrupt.
//!
//! \return Configuration status.
//
//*****************************************************************************
extern int32_t CANFD_getTxBufCancellationIntrEnable(uint32_t baseAddr,
                                            uint32_t bufNum,
                                            uint32_t enable);

//*****************************************************************************
//
//! Sets or clears the CANFD protocol-layer clock-stop request.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param enable is 1 to assert the request or 0 to de-assert it.
//!
//! Clock-stop uses two steps that work together:
//! - Protocol layer: #CANFD_addClockStopRequest and #CANFD_getClkStopAck.
//!   The CANFD core completes pending traffic, then acknowledges when ready.
//! - System control (clock gate): #CANFD_requestClockStop and
//!   #CANFD_isClockStopAcked shut off the CANFD peripheral clock after
//!   the protocol layer acknowledges.
//! Typical sequence: assert the request, poll #CANFD_getClkStopAck, then call
//! #CANFD_requestClockStop and poll #CANFD_isClockStopAcked.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_addClockStopRequest(uint32_t baseAddr, uint32_t enable);

//*****************************************************************************
//
//! Returns Tx Event FIFO status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param fifoStatus receives the Tx Event FIFO status.
//!        Refer struct #CANFD_TxEventFIFOStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_getTxEventFIFOStatus(uint32_t                baseAddr,
                               CANFD_TxEventFIFOStatus *fifoStatus);

//*****************************************************************************
//
//! Writes the Event FIFO Acknowledge Index.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param idx is the Event FIFO Acknowledge Index.
//!
//! \return Acknowledgement status.
//
//*****************************************************************************
extern int32_t CANFD_writeTxEventFIFOAck(uint32_t baseAddr, uint32_t idx);

//*****************************************************************************
//
//! Returns ECC Error status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param eccErr receives the ECC error status.
//!        Refer struct #CANFD_ECCErrStatus.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_eccGetErrorStatus(uint32_t           baseAddr,
                            CANFD_ECCErrStatus *eccErr);

//*****************************************************************************
//
//! Clears the ECC Error status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param errType is the error type whose status is cleared.
//!        Refer enum #CANFD_ECCErrType.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_eccClearErrorStatus(uint32_t baseAddr, uint32_t errType);

//*****************************************************************************
//
//! Enables or disables an ECC interrupt.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param errType selects the interrupt to enable or disable.
//!        Refer enum #CANFD_ECCErrType.
//! \param enable is TRUE to enable or FALSE to disable the ECC interrupt.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_eccEnableIntr(uint32_t baseAddr, uint32_t errType, uint32_t enable);

//*****************************************************************************
//
//! Returns ECC interrupt status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param errType selects the interrupt status to read.
//!        Refer enum #CANFD_ECCErrType.
//!
//! \return ECC interrupt status.
//
//*****************************************************************************
extern uint32_t CANFD_eccGetIntrStatus(uint32_t baseAddr, uint32_t errType);

//*****************************************************************************
//
//! Clears ECC interrupt status.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param errType selects the interrupt status to clear.
//!        Refer enum #CANFD_ECCErrType.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_eccClearIntrStatus(uint32_t baseAddr, uint32_t errType);

//*****************************************************************************
//
//! Configures the external timestamp counter for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param prescalar is the timestamp counter prescaler. Range:[0x0-0x3FFU]
//!
//! The actual programmed prescaler is (prescalar + 1).
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_extTSCounterConfig(uint32_t baseAddr,
                             uint32_t prescalar);

//*****************************************************************************
//
//! Enables or disables the external timestamp counter for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param enable is 1 to enable or 0 to disable the external timestamp.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_extTSCounterEnable(uint32_t baseAddr, uint32_t enable);

//*****************************************************************************
//
//! Gets the current external timestamp prescaler value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! The actual clock prescaler is (returned value + 1).
//!
//! \return The 10-bit external timestamp prescaler value.
//
//*****************************************************************************
extern uint16_t CANFD_extTSGetPrescaler(uint32_t baseAddr);

//*****************************************************************************
//
//! Gets the external timestamp counter value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return The 16-bit value of the external timestamp counter.
//
//*****************************************************************************
extern uint16_t CANFD_extTSGetCount(uint32_t baseAddr);

//*****************************************************************************
//
// Advance Functions
//
//*****************************************************************************

//*****************************************************************************
//
//! Checks whether the CANFD base address is valid.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Returns \b true if the base address is valid, otherwise \b false.
//
//*****************************************************************************
#ifdef DEBUG
static inline bool
CANFD_isBaseValid(uint32_t baseAddr)
{
    return(baseAddr == CANFDA_DRIVER_BASE);
}
#endif

//*****************************************************************************
//
//! Gets the CANFD revision ID.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param revId receives the revision ID of the CANFD module.
//!        Refer struct #CANFD_RevisionId.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_getRevisionId(uint32_t baseAddr, CANFD_RevisionId *revId);

//*****************************************************************************
//
//! Reads the protocol-layer clock-stop request status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! Despite the historical API name, this returns the clock-stop
//! \b request status, not the acknowledge status. Use
//! #CANFD_getClkStopAck for the acknowledge status.
//!
//! \return 1 if a clock-stop request is pending, 0 otherwise.
//
//*****************************************************************************
extern uint32_t CANFD_getClockStopAck(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns the Rx pin state of the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return 0 if the CAN bus is dominant, 1 if recessive.
//
//*****************************************************************************
extern uint32_t CANFD_getRxPinState(uint32_t baseAddr);

//*****************************************************************************
//
//! Sets the Tx pin state of the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param state is the CANFD Tx pin state:
//!        00 = Reset value
//!        01 = Sample Point can be monitored at tx pin
//!        10 = The CAN bus is dominant
//!        11 = The CAN bus is recessive
//!        other values are treated as 11.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_setTxPinState(uint32_t baseAddr, uint32_t state);

//*****************************************************************************
//
//! Returns the Tx pin state of the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Tx pin state:
//!         00 = Reset value
//!         01 = Sample Point can be monitored at tx pin
//!         10 = The CAN bus is dominant
//!         11 = The CAN bus is recessive
//
//*****************************************************************************
extern uint32_t CANFD_getTxPinState(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns the current timestamp counter value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Current timestamp counter value.
//
//*****************************************************************************
extern uint32_t CANFD_getTSCounterVal(uint32_t baseAddr);

//*****************************************************************************
//
//! Reads the protocol-layer clock-stop acknowledge status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! Poll this after #CANFD_addClockStopRequest before calling
//! #CANFD_requestClockStop. See #CANFD_addClockStopRequest.
//!
//! \return 0 if not acknowledged; 1 if CANFD is ready for clock removal.
//
//*****************************************************************************
extern uint32_t CANFD_getClkStopAck(uint32_t baseAddr);

//*****************************************************************************
//
//! Gets the configured bit timings for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param configParams receives the bit-timing configuration.
//!        Refer struct #CANFD_BitTimingParams.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_getBitTime(uint32_t              baseAddr,
                     CANFD_BitTimingParams *configParams);

//*****************************************************************************
//
//! Resets the timestamp counter value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_resetTSCounter(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns the current time-out counter value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Current time-out counter value.
//
//*****************************************************************************
extern uint32_t CANFD_getTOCounterVal(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns the endianness value of the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Endianness value (0x87654321).
//
//*****************************************************************************
extern uint32_t CANFD_getEndianVal(uint32_t baseAddr);

//*****************************************************************************
//
//! Gets the configured Extended ID AND Mask.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return Extended ID AND Mask.
//
//*****************************************************************************
extern uint32_t CANFD_getExtIDANDMask(uint32_t baseAddr);

//*****************************************************************************
//
//! Returns the message object size.
//!
//! \param elemSize is the element size.
//!
//! \return Size of the message object stored in Message RAM.
//
//*****************************************************************************
extern uint32_t CANFD_getMsgObjSize(uint32_t elemSize);

//*****************************************************************************
//
//! Enables or disables the CANFD wake-up interrupt.
//!
//! \param baseAddr is the base address of the CANFD module.
//! \param enable is non-zero to enable the interrupt or zero to disable it.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_enableWakeupInterrupt(uint32_t baseAddr, uint32_t enable);

//*****************************************************************************
//
//! Clears the CANFD wake-up interrupt status flag.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_wakeupClearIntrStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Enables the RAM initialization request in the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_enableRamInitRequest(uint32_t baseAddr);

//*****************************************************************************
//
//! Disables the RAM initialization request in the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_disableRamInitRequest(uint32_t baseAddr);

//*****************************************************************************
//
//! Gets the current external timestamp counter value.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return The current external timestamp counter value.
//
//*****************************************************************************
extern uint16_t CANFD_getExtTimeStampCounter(uint32_t baseAddr);

//*****************************************************************************
//
//! Clears the wake event status for the CANFD module.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_clearWakeStatus(uint32_t baseAddr);

//*****************************************************************************
//
//! Gets the CANFD wake-up event status.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! \return 1 if a wake event occurred, 0 otherwise.
//
//*****************************************************************************
extern uint32_t CANFD_getWakeUpState(uint32_t baseAddr);

//*****************************************************************************
//
//! Requests CANFD peripheral clock stop.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! Call only after #CANFD_getClkStopAck indicates the protocol-layer
//! clock-stop handshake is complete. See #CANFD_addClockStopRequest for
//! the recommended sequence.
//!
//! \return None.
//
//*****************************************************************************
extern void CANFD_requestClockStop(uint32_t baseAddr);

//*****************************************************************************
//
//! Checks whether the CANFD peripheral clock-stop request is acknowledged.
//!
//! \param baseAddr is the base address of the CANFD module.
//!
//! Poll after #CANFD_requestClockStop. See #CANFD_addClockStopRequest.
//!
//! \return 1 if the clock-stop request is acknowledged, 0 otherwise.
//
//*****************************************************************************
extern uint32_t CANFD_isClockStopAcked(uint32_t baseAddr);

// Close the Doxygen group.
//! @}

#endif  // #ifdef __G32R502__

#ifdef __cplusplus
}

#endif /*extern "C" */

#endif
