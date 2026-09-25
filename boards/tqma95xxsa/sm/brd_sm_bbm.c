// SPDX-License-Identifier: BSD-3-Clause
/*
** ###################################################################
**
** Copyright 2025-2026 NXP
** Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** o Redistributions of source code must retain the above copyright notice, this list
**   of conditions and the following disclaimer.
**
** o Redistributions in binary form must reproduce the above copyright notice, this
**   list of conditions and the following disclaimer in the documentation and/or
**   other materials provided with the distribution.
**
** o Neither the name of the copyright holder nor the names of its
**   contributors may be used to endorse or promote products derived from this
**   software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
** ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
** WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
** ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
** (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
** LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
** ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
** SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
**
** ###################################################################
*/

/*==========================================================================*/
/* File containing the implementation of the RX8130 RTC.                   */
/*==========================================================================*/

/* Note this code is an example. The conversion functions between date and
   seconds have not been fully tested to match The PCA2131 and calling
   agents. */

/* Includes */

#include "sm.h"
#include "brd_sm.h"
#include "lmm.h"

/* Local defines */

/* Local types */

/* Local variables */

/* Local functions */

/*--------------------------------------------------------------------------*/
/* Write RTC raw data                                                       */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcWrite(uint32_t addr, uint32_t numVal,
    const uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check read size */
    if (numVal > 24U)
    {
        status = SM_ERR_INVALID_PARAMETERS;
    }
    else
    {
        uint8_t buf[24];

        /* Copy buffer (convert to 8-bit) */
        for (uint32_t idx = 0U; idx < numVal; idx++)
        {
            buf[idx] = U32_U8(val[idx]);
        }

        /* Write data */
        if (!RX8130_RtcWrite(&g_rx8130Dev, addr, buf, numVal))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Read RTC raw data                                                        */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcRead(uint32_t addr, uint32_t numVal, uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check read size */
    if (numVal > 24U)
    {
        status = SM_ERR_INVALID_PARAMETERS;
    }
    else
    {
        uint8_t buf[24] = { 0 };

        /* Read data */
        if (RX8130_RtcRead(&g_rx8130Dev, addr, buf, numVal))
        {
            /* Copy buffer (convert to 32-bit) */
            for (uint32_t idx = 0U; idx < numVal; idx++)
            {
                val[idx] = (uint32_t) buf[idx];
            }
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Return RTC name                                                          */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcNameGet(uint32_t rtcId, string *rtcNameAddr,
    int32_t *len)
{
    int32_t status = SM_ERR_SUCCESS;
    static int32_t s_maxLen = 0;

    static string const s_name[BRD_SM_NUM_RTC] =
    {
        "rx8130"
    };

    /* Get max string width */
    DEV_SM_MaxStringGet(len, &s_maxLen, s_name, BRD_SM_NUM_RTC);

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcNameGet(rtcId, rtcNameAddr, len);
    }
    else
    {
        /* gcov_excl_ntbr_nextline - range check above */
        if ((rtcId - DEV_SM_NUM_RTC) < BRD_SM_NUM_RTC)
        {
            /* Return pointer to name */
            *rtcNameAddr = s_name[rtcId - DEV_SM_NUM_RTC];
        }
        else
        {
            /* Set the status */
            status = SM_ERR_INVALID_PARAMETERS;  /* gcov_excl_line */
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Return RTC info                                                          */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcDescribe(uint32_t rtcId, uint32_t *secWidth,
    uint32_t *tickWidth, uint32_t *ticksPerSec)
{
    int32_t status = SM_ERR_SUCCESS;

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcDescribe(rtcId, secWidth, tickWidth,
            ticksPerSec);
    }
    else
    {
        if ((rtcId - DEV_SM_NUM_RTC) < BRD_SM_NUM_RTC)
        {
            /* Return RTC info */
            *secWidth = 32U;
            *tickWidth = 32U;
            *ticksPerSec = 1U;
        }
        else
        {
            /* Set the status */
            status = SM_ERR_INVALID_PARAMETERS;
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Set RTC time                                                             */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcTimeSet(uint32_t rtcId, uint64_t val, bool ticks)
{
    int32_t status = SM_ERR_SUCCESS;

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcTimeSet(rtcId, val, ticks);
    }
    else
    {
        /* No sub seconds resolution */
        if (ticks)
        {
            status = SM_ERR_INVALID_PARAMETERS;
        }

        if (status == SM_ERR_SUCCESS)
        {
            /* Write RTC */
            status = RX8130_RtcSet(&g_rx8130Dev, val);

            if (status == SM_ERR_SUCCESS)
            {
                /* Enable battery */
                (void) RX8130_PowerModeSet(&g_rx8130Dev, 0U);
            }
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get RTC time                                                             */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcTimeGet(uint32_t rtcId, uint64_t *val, bool ticks)
{
    int32_t status = SM_ERR_SUCCESS;

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcTimeGet(rtcId, val, ticks);
    }
    else
    {
        /* Read RTC */
        status = RX8130_RtcGet(&g_rx8130Dev, val);

        if (status == SM_ERR_SUCCESS)
        {
            /* Enable battery */
            (void) RX8130_PowerModeSet(&g_rx8130Dev, 0U);
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get BBM RTC state                                                        */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcStateGet(uint32_t rtcId, uint32_t *state)
{
    int32_t status = SM_ERR_SUCCESS;

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcStateGet(rtcId, state);
    }
    else
    {
        bool st;

        /* Default state */
        *state = 0U;

        /* Get time status */
        if (RX8130_TimeStatusGet(&g_rx8130Dev, &st))
        {
            if (st)
            {
                *state |= LMM_BBM_STATE_RESET;
            }
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }

        /* Get battery state */
        if (RX8130_BattStatusGet(&g_rx8130Dev, &st))
        {
            if (st)
            {
                *state |= LMM_BBM_STATE_BATT_LOW;
            }
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Set RTC alarm                                                            */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BbmRtcAlarmSet(uint32_t rtcId, bool enable, uint64_t val)
{
    int32_t status = SM_ERR_SUCCESS;

    if (rtcId < DEV_SM_NUM_RTC)
    {
        status = DEV_SM_BbmRtcAlarmSet(rtcId, enable, val);
    }
    else
    {
        /* Enable? */
        if (enable)
        {
            /* Check range */
            if (BITS_FIT_IN_MASK(val, 0xFFFFFFFFULL) == 0U)
            {
                status = SM_ERR_INVALID_PARAMETERS;
            }

            if (status == SM_ERR_SUCCESS)
            {
                /* Write to RTC */
                if (RX8130_AlarmSet(&g_rx8130Dev, val))
                {
                    /* Enable interrupt */
                    if (RX8130_IntEnable(&g_rx8130Dev, true))
                    {
                        /* Enable bus expander interrupt */
	                status = SM_ERR_HARDWARE_ERROR;
                    }
                }
                else
                {
                    status = SM_ERR_HARDWARE_ERROR;
                }
            }
        }
        else
        {
            /* Disable interrupt */
            if (RX8130_IntEnable(&g_rx8130Dev, false))
            {
                /* Disable bus expander interrupt */
                status = SM_ERR_HARDWARE_ERROR;
            }
            else
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* RX8130 interrupt handler                                                 */
/*--------------------------------------------------------------------------*/
void BRD_SM_BbmHandler(void)
{
    /* Handle alarm */
    LMM_BbmRtcAlarmEvent(BRD_SM_RTC_RX8130);

    /* Clear status flags */
    (void) RX8130_IntClear(&g_rx8130Dev);
}

/*==========================================================================*/
