// SPDX-License-Identifier: BSD-3-Clause
/*
** ###################################################################
**
**     Copyright 2023-2024 NXP
**     Copyright (c) 2024-2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
**
**     Redistribution and use in source and binary forms, with or without modification,
**     are permitted provided that the following conditions are met:
**
**     o Redistributions of source code must retain the above copyright notice, this list
**       of conditions and the following disclaimer.
**
**     o Redistributions in binary form must reproduce the above copyright notice, this
**       list of conditions and the following disclaimer in the documentation and/or
**       other materials provided with the distribution.
**
**     o Neither the name of the copyright holder nor the names of its
**       contributors may be used to endorse or promote products derived from this
**       software without specific prior written permission.
**
**     THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
**     ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
**     WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
**     DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
**     ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
**     (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
**     LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
**     ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
**     (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
**     SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
**
** ###################################################################
*/

/*==========================================================================*/
/* File containing the implementation of the board controls.                */
/*==========================================================================*/

/* Includes */

#include "sm.h"
#include "brd_sm.h"
#include "lmm.h"

/* Local defines */

/* PCAL9XXX (MBa95xxCA REV.20x) signals */
#define PCAL9XXX_INPUT_BUTTON_A            0U
#define PCAL9XXX_INPUT_TEMP_EVT_TQMA95     1U
#define PCAL9XXX_INPUT_GYRO_EVT_TQMA95     2U
#define PCAL9XXX_INPUT_M2E_SDIO_WAKE       3U
#define PCAL9XXX_INPUT_M2E_UART_WAKE       4U
#define PCAL9XXX_INPUT_M2E_PEWAKE          5U

#define PCAL9XXX_OUTPUT_KEYB_SUSCLK_EN     6U
#define PCAL9XXX_OUTPUT_KEYE_SUSCLK_EN     7U
#define PCAL9XXX_OUTPUT_12V_EN            10U
#define PCAL9XXX_OUTPUT_3V3A_10G_EN       11U

#define PCAL9XXX_INPUT_USB_SEL            12U
#define PCAL9XXX_INPUT_DIG_IN4            13U

#define PCAL9XXX_INPUT_M2B_WOWWAN         14U
#define PCAL9XXX_INPUT_M2B_PEWAKE         15U

#define GPIO_NUM                          16U
#define GPIO_INVALID                      0xFFFFFFFFU

/* Local types */

typedef struct
{
    uint32_t gpioNum;
    bool     gpioGet;
    bool     gpioSet;
    bool     gpioNotify;
} board_control_map_t;

/* Local variables */

#if (defined(MB_REV) && (MB_REV >= 200))

static const board_control_map_t controlMap[BRD_SM_NUM_CTRL] = {
    [BRD_SM_CTRL_BUTTON - DEV_SM_NUM_CTRL]         = {PCAL9XXX_INPUT_BUTTON_A, true, false, true},
    [BRD_SM_CTRL_TEMPEVT - DEV_SM_NUM_CTRL]        = {PCAL9XXX_INPUT_TEMP_EVT_TQMA95, true, false, true},
    [BRD_SM_CTRL_GYROEVT - DEV_SM_NUM_CTRL]        = {PCAL9XXX_INPUT_GYRO_EVT_TQMA95, true, false, true},
    [BRD_SM_CTRL_SDIO_WAKE - DEV_SM_NUM_CTRL]      = {PCAL9XXX_INPUT_M2E_SDIO_WAKE, true, false, true},
    [BRD_SM_CTRL_M2KE_BT_WAKE - DEV_SM_NUM_CTRL]   = {PCAL9XXX_INPUT_M2E_UART_WAKE, true, false, true},
    [BRD_SM_CTRL_M2KE_PE_WAKE - DEV_SM_NUM_CTRL]   = {PCAL9XXX_INPUT_M2E_PEWAKE, true, false, true},
    [BRD_SM_CTRL_M2KB_PE_WAKE - DEV_SM_NUM_CTRL]   = {PCAL9XXX_INPUT_M2B_PEWAKE, true, false, true},
    [BRD_SM_CTRL_M2KB_WOWWAN - DEV_SM_NUM_CTRL]    = {PCAL9XXX_INPUT_M2B_WOWWAN, true, false, true},
    [BRD_SM_CTRL_TEST - DEV_SM_NUM_CTRL]           = {GPIO_INVALID, true, false, false},
    [BRD_SM_CTRL_TEST_A - DEV_SM_NUM_CTRL]         = {GPIO_INVALID, true, false, false},
    [BRD_SM_CTRL_RX8130 - DEV_SM_NUM_CTRL]         = {GPIO_INVALID, false, false, false},
    [BRD_SM_CTRL_USB_SEL - DEV_SM_NUM_CTRL]        = {PCAL9XXX_INPUT_USB_SEL, true, false, true},
    [BRD_SM_CTRL_DIG_IN4 - DEV_SM_NUM_CTRL]        = {PCAL9XXX_INPUT_DIG_IN4, true, false, true},
    [BRD_SM_CTRL_KEYB_SUSCLK_EN - DEV_SM_NUM_CTRL] = {PCAL9XXX_OUTPUT_KEYB_SUSCLK_EN, true, true, false},
    [BRD_SM_CTRL_KEYE_SUSCLK_EN - DEV_SM_NUM_CTRL] = {PCAL9XXX_OUTPUT_KEYE_SUSCLK_EN, true, true, false},
    [BRD_SM_CTRL_3V3A_10G_EN - DEV_SM_NUM_CTRL]    = {PCAL9XXX_OUTPUT_3V3A_10G_EN, true, true, false},
    [BRD_SM_CTRL_12V_EN - DEV_SM_NUM_CTRL]         = {PCAL9XXX_OUTPUT_12V_EN, true, true, false},
};

#endif

/*--------------------------------------------------------------------------*/
/* Set a control value                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlSet(uint32_t ctrlId, uint32_t numVal,
    const uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlSet(ctrlId, numVal, val);
        }
        else
        {
#if (defined(MB_REV) && (MB_REV >= 200))
            uint32_t brdCtrlId = ctrlId - DEV_SM_NUM_CTRL;

            if ((controlMap[brdCtrlId].gpioNum < GPIO_NUM) &&
                 controlMap[brdCtrlId].gpioSet && (numVal == 1U))
            {
                uint32_t mask  = BIT32(controlMap[brdCtrlId].gpioNum);
                uint32_t value = (val) ? mask : 0U;

                status = BRD_SM_BusExpOutputSet(value, mask);
            }
            else
            {
                status = SM_ERR_NOT_SUPPORTED;
            }
#else
            status = SM_ERR_NOT_SUPPORTED;
#endif
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get a control value                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlGet(uint32_t ctrlId, uint32_t *numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Default to no return */
    *numRtn = 0U;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlGet(ctrlId, numRtn, rtn);
        }
        else {
#if (defined(MB_REV) && (MB_REV >= 200))
            uint32_t brdCtrlId = ctrlId - DEV_SM_NUM_CTRL;

            if ((controlMap[brdCtrlId].gpioNum < GPIO_NUM) &&
                 controlMap[brdCtrlId].gpioGet)
            {
                uint32_t data;

                /* Read expander data input */
                if (kStatus_Success == PCAL9XXX_InputGet(&g_pcal9xxxDev, &data))
                {
                    uint32_t shift = controlMap[brdCtrlId].gpioNum;

                    *numRtn = 1U;
                    rtn[0] = (data >> shift) & 0x1UL;
                }
                else
                {
                    status = SM_ERR_HARDWARE_ERROR;
                }
            }
            else
            {
                status = SM_ERR_NOT_SUPPORTED;
            }
#else
            status = SM_ERR_NOT_SUPPORTED;
#endif
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Set an extended control value                                            */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlExtSet(uint32_t ctrlId, uint32_t addr,
    uint32_t numVal, const uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlExtSet(ctrlId, addr, numVal, val);
        }
#if (defined(SOM_REV) && (SOM_REV >= 200))
        else if (ctrlId == BRD_SM_CTRL_RX8130)
        {
            status = BRD_SM_BbmRtcWrite(addr, numVal, val);
        }
#endif
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get an extended control value                                            */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlExtGet(uint32_t ctrlId, uint32_t addr,
    uint32_t numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlExtGet(ctrlId, addr, numRtn, rtn);
        }
#if (defined(SOM_REV) && (SOM_REV >= 200))
        else if (ctrlId == BRD_SM_CTRL_RX8130)
        {
            status = BRD_SM_BbmRtcRead(addr, numRtn, rtn);
        }
#endif
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Do a control action                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlAction(uint32_t ctrlId, uint32_t action,
    uint32_t numArg, const uint32_t *arg, uint32_t *numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Default to no return */
    *numRtn = 0U;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlAction(ctrlId, action, numArg, arg,
                numRtn, rtn);
        }
        else if (ctrlId == BRD_SM_CTRL_TEST)
        {
            /* Test response to a reported SM error */
            SM_Error(SM_ERR_GENERIC_ERROR);
        }
        else if (ctrlId == BRD_SM_CTRL_TEST_A)
        {
            for (uint32_t idx = 0U; idx < numArg; idx++)
            {
                rtn[idx] = arg[idx];
            }

            *numRtn = numArg;
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Configure notification flags                                             */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlFlagsSet(uint32_t ctrlId, uint32_t flags)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlFlagsSet(ctrlId, flags);
        }
        else {
#if (defined(MB_REV) && (MB_REV >= 200))
            uint32_t brdCtrlId = ctrlId - DEV_SM_NUM_CTRL;

            if ((controlMap[brdCtrlId].gpioNum < GPIO_NUM) &&
                 controlMap[brdCtrlId].gpioNotify)
            {
                uint32_t enb   = (flags != 0U) ? 0U : 1U;
                uint32_t mask  = BIT32(controlMap[brdCtrlId].gpioNum);
                uint32_t value = (enb) ? mask : 0U;

                status = BRD_SM_BusExpMaskSet(value, mask);
            }
            else
            {
                status = SM_ERR_NOT_SUPPORTED;
            }
#else
            switch (ctrlId)
            {
                case BRD_SM_CTRL_TEST:
                    status = SM_ERR_NOT_SUPPORTED;
                    break;
                default:
                    status = SM_ERR_NOT_FOUND;
                    break;
            }
#endif
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/* Control handler                                                          */
/*--------------------------------------------------------------------------*/
void BRD_SM_ControlHandler(uint32_t status, uint32_t value)
{
#if (defined(MB_REV) && (MB_REV >= 200))
    for (size_t i = 0; i < ARRAY_SIZE(controlMap); ++i)
    {
        uint32_t gpioNum = controlMap[i].gpioNum;

        if ((gpioNum < GPIO_NUM) && controlMap[i].gpioNotify && (status & BIT32(gpioNum)))
        {
            LMM_MiscControlEvent(i + DEV_SM_NUM_CTRL, ((value >> gpioNum) & 0x1U) + 1U);
        }
    }
#endif
}
