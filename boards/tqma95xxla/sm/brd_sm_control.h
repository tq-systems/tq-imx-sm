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
/*!
 * @addtogroup BRD_SM_TQMA95XXLA
 * @{
 *
 * @file
 * @brief
 *
 * Header file containing the SM API for the board controls.
 */
/*==========================================================================*/

#ifndef BRD_SM_CONTROL_H
#define BRD_SM_CONTROL_H

/* Includes */

#include "sm.h"
#include "dev_sm.h"

/* Defines */

/*!
 * @name Board redirection defines
 * @{
 */
#define SM_CONTROLSET          BRD_SM_ControlSet          /*!< Control set */
#define SM_CONTROLGET          BRD_SM_ControlGet          /*!< Control get */
#define SM_CONTROLEXTSET       BRD_SM_ControlExtSet       /*!< Extended control set */
#define SM_CONTROLEXTGET       BRD_SM_ControlExtGet       /*!< Extended control get */
#define SM_CONTROLACTION       BRD_SM_ControlAction       /*!< Control action */
#define SM_CONTROLFLAGSSET     BRD_SM_ControlFlagsSet     /*!< Control flags */
/** @} */

/*! Number of board controls */
#if (defined(SOM_REV) && (SOM_REV >= 200))
#if (defined(MB_REV) && (MB_REV >= 200))
#define BRD_SM_NUM_CTRL  17UL
#else
#define BRD_SM_NUM_CTRL  11UL
#endif
#else
#define BRD_SM_NUM_CTRL  10UL
#endif

/*! Total number of controls */
#define SM_NUM_CTRL  (DEV_SM_NUM_CTRL + BRD_SM_NUM_CTRL)

/*!
 * @name BRD_SM control domain indexes
 */
/** @{ */
#define BRD_SM_CTRL_BUTTON         (DEV_SM_NUM_CTRL + 0U)  /*!< PCAL9539-0 */
#define BRD_SM_CTRL_TEMPEVT        (DEV_SM_NUM_CTRL + 1U)  /*!< PCAL9539-1 */
#define BRD_SM_CTRL_GYROEVT        (DEV_SM_NUM_CTRL + 2U)  /*!< PCAL9539-2 */
#define BRD_SM_CTRL_SDIO_WAKE      (DEV_SM_NUM_CTRL + 3U)  /*!< PCAL9539-3 */
#define BRD_SM_CTRL_M2KE_BT_WAKE   (DEV_SM_NUM_CTRL + 4U)  /*!< PCAL9539-4 */
#define BRD_SM_CTRL_M2KE_PE_WAKE   (DEV_SM_NUM_CTRL + 5U)  /*!< PCAL9539-5 */
#define BRD_SM_CTRL_M2KB_PE_WAKE   (DEV_SM_NUM_CTRL + 6U)  /*!< PCAL9539-15 */
#define BRD_SM_CTRL_M2KB_WOWWAN    (DEV_SM_NUM_CTRL + 7U)  /*!< PCAL9539-14 */
#define BRD_SM_CTRL_TEST           (DEV_SM_NUM_CTRL + 8U)  /*!< Test */
#define BRD_SM_CTRL_TEST_A         (DEV_SM_NUM_CTRL + 9U)  /*!< Test action */
#if (defined(SOM_REV) && (SOM_REV >= 200))
#define BRD_SM_CTRL_RX8130         (DEV_SM_NUM_CTRL + 10U) /*!< RX8130 RTC raw access */
#endif
#if (defined(MB_REV) && (MB_REV >= 200))
#define BRD_SM_CTRL_USB_SEL        (DEV_SM_NUM_CTRL + 11U) /*!< PCAL9539-12 (USB boot status) */
#define BRD_SM_CTRL_DIG_IN4        (DEV_SM_NUM_CTRL + 12U) /*!< PCAL9539-13 (DIG_IN4) */
#define BRD_SM_CTRL_KEYB_SUSCLK_EN (DEV_SM_NUM_CTRL + 13U) /*!< PCAL9539-6 KEYB_SUSCLK_EN*/
#define BRD_SM_CTRL_KEYE_SUSCLK_EN (DEV_SM_NUM_CTRL + 14U) /*!< PCAL9539-7 KEYE_SUSCLK_EN */
#define BRD_SM_CTRL_3V3A_10G_EN    (DEV_SM_NUM_CTRL + 15U) /*!< PCAL9539-10 3V3A_10G_EN */
#define BRD_SM_CTRL_12V_EN         (DEV_SM_NUM_CTRL + 16U) /*!< PCAL9539-11 12V_EN */
#endif
/** @} */

/* Types */

/* Functions */

/*!
 * @name Board control functions
 * @{
 */

/*!
 * Set a board control value.
 *
 * @param[in]     ctrlId   Index of control to write
 * @param[in]     numVal   Number of array elements
 * @param[in]     val      Pointer to array of values to set
 *
 * This function allows a caller to write an array of values for
 * a control.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 */
int32_t BRD_SM_ControlSet(uint32_t ctrlId, uint32_t numVal,
    const uint32_t *val);

/*!
 * Get a board control value.
 *
 * @param[in]     ctrlId   Index of control to read
 * @param[out]    numRtn   Return pointer to number of array elements
 * @param[out]    rtn      Pointer to array to store return
 *
 * This function allows a caller to read an array of values for
 * a control.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 */
int32_t BRD_SM_ControlGet(uint32_t ctrlId, uint32_t *numRtn, uint32_t *rtn);

/*!
 * Set an extended board control value.
 *
 * @param[in]     ctrlId   Index of control to write
 * @param[in]     addr     Address of write
 * @param[in]     numVal   Number of array elements
 * @param[in]     val      Pointer to array of values to set
 *
 * This function allows a caller to write an array of values for
 * a control. Extra parameters allow this write to be more complex
 * such as to an I2C.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 * - ::SM_ERR_INVALID_PARAMETERS: if addr or numVal are not valid.
 */
int32_t BRD_SM_ControlExtSet(uint32_t ctrlId, uint32_t addr,
    uint32_t numVal, const uint32_t *val);

/*!
 * Get an extended board control value.
 *
 * @param[in]     ctrlId   Index of control to read
 * @param[in]     addr     Address of read
 * @param[in]     numRtn   Number of array elements
 * @param[out]    rtn      Pointer to array to store return
 *
 * This function allows a caller to read an array of values for
 * a control. Extra parameters allow this read to be more complex
 * such as from an I2C.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 * - ::SM_ERR_INVALID_PARAMETERS: if addr or numRtn are not valid.
 */
int32_t BRD_SM_ControlExtGet(uint32_t ctrlId, uint32_t addr,
    uint32_t numRtn, uint32_t *rtn);

/*!
 * Perform action on a board control.
 *
 * @param[in]     ctrlId   Index of control to take action
 * @param[in]     action   Action to take
 * @param[in]     numArg   Number of argument array elements
 * @param[in]     arg      Pointer to array of argument values
 * @param[out]    numRtn   Return pointer to number of array elements
 * @param[out]    rtn      Pointer to array to store return
 *
 * This function allows a caller to perform an action on a control. The
 * actions are device and control specific.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 * - ::SM_ERR_INVALID_PARAMETERS: if action or numArg are not valid.
 */
int32_t BRD_SM_ControlAction(uint32_t ctrlId, uint32_t action,
    uint32_t numArg, const uint32_t *arg, uint32_t *numRtn, uint32_t *rtn);

/*!
 * Configure notification flags for a control.
 *
 * @param[in]     ctrlId   Index of control to take action
 * @param[in]     flags    Action to take
 *
 * This function allows a caller to configure the notification flags.
 * These often enable/disable hardware interrupts.
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 * - ::SM_ERR_NOT_FOUND: if ctrlId is not valid.
 */
int32_t BRD_SM_ControlFlagsSet(uint32_t ctrlId, uint32_t flags);

/*!
 * Control handler.
 *
 * @param[in]     status   Interrupt status
 * @param[in]     val      Signal state
 */
void BRD_SM_ControlHandler(uint32_t status, uint32_t val);

/** @} */

#endif /* BRD_SM_CONTROL_H */

/** @} */
