// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

#ifndef RX8130_H
#define RX8130_H

#include "fsl_lpi2c.h"

/*!
 * @addtogroup rx8130
 * @{
 * @file
 * @brief
 *
 * Header file containing the API for the RX8130 RTC.
 */

/******************************************************************************
 * Definitions
 *****************************************************************************/

/*! RX8130 driver version. */
#define RX8130_DRIVER_VERSION (MAKE_VERSION(1, 0, 0))

/*! RX8130 device info. */
typedef struct
{
    LPI2C_Type *i2cBase;  /*!< I2C base address */
    uint8_t devAddr;      /*!< Device I2C address */
} RX8130_Type;

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * Initialize a RX8130.
 *
 * @param[in]     dev        Device info.
 *
 * @return True if successful.
 */
bool RX8130_Init(const RX8130_Type *dev);

/*!
 * Write RX8130 registers.
 *
 * @param[in]     dev      Device info.
 * @param[in]     regAddr  Register address.
 * @param[in]     val      Buffer with values to write.
 * @param[in]     len      Bytes to write.
 *
 * @return True if successful.
 */
bool RX8130_RtcWrite(const RX8130_Type *dev, uint32_t regAddr, uint8_t *val, size_t len);

/*!
 * Read RX8130 registers.
 *
 * @param[in]     dev      Device info.
 * @param[in]     regAddr  Register address.
 * @param[out]    val      Buffer for values read from RX8130.
 * @param[in]     len      Bytes to read.
 *
 * @return True if successful.
 */
bool RX8130_RtcRead(const RX8130_Type *dev, uint32_t regAddr, uint8_t *val, size_t len);

/*!
 * Modify bits in a RX8130 register.
 *
 * @param[in]     dev      Device info.
 * @param[in]     regAddr  Register address.
 * @param[in]     val      Bits to write.
 * @param[in]     mask     Mask for RMW.
 *
 * @return True if successful.
 */
bool RX8130_RtcModifyReg(const RX8130_Type *dev, uint32_t regAddr,
    uint8_t val, uint8_t mask);

/*!
 * Write the date/time into the RX8130.
 *
 * The SM API uses seconds. conversion is part of device API and makes use
 * of [clk_time](@ref clk_time) API.
 *
 * @param[in]     dev      Device info.
 * @param[in]     seconds  Seconds since epoch.
 *
 * @return SM error code.
 */
int32_t RX8130_RtcSet(const RX8130_Type *dev, uint64_t seconds);

/*!
 * Read the date/time from the RX8130.
 *
 * The SM API uses seconds. conversion is part of device API and makes use
 * of [clk_time](@ref clk_time) API.
 *
 * @param[in]     dev      Device info.
 * @param[out]    seconds  Pointer to seconds since epoch.
 *
 * @return SM error code.
 */
int32_t RX8130_RtcGet(const RX8130_Type *dev, uint64_t *seconds);

/*!
 * Write the alarm into the RX8130.
 *
 * @param[in]     dev      Device info.
 * @param[in]     seconds  Seconds since epoch.
 *
 * @return SM error code.
 */
int32_t RX8130_AlarmSet(const RX8130_Type *dev, uint64_t seconds);

/*!
 * Set the RX8130 power mode.
 *
 * @param[in]     dev      Device info.
 * @param[in]     mode     Power mode.
 *
 * @return True if successful.
 */
bool RX8130_PowerModeSet(const RX8130_Type *dev, uint32_t mode);

/*!
 * Enable/disable the interrupt.
 *
 * @param[in]     dev      Device info.
 * @param[in]     enable   True to enable.
 *
 * @return True if successful.
 */
bool RX8130_IntEnable(const RX8130_Type *dev, bool enable);

/*!
 * Clear the alarm.
 *
 * @param[in]     dev      Device info.
 *
 * @return True if successful.
 */
bool RX8130_IntClear(const RX8130_Type *dev);

/*!
 * Get the time status.
 *
 * @param[in]     dev      Device info.
 * @param[out]    status   Pointer to return the status of the time.
 *
 * The status is true if the time value has been lost and the
 * clock integrity is not guaranteed. This is usually due to a
 * low battery.
 *
 * @return True if successful.
 */
bool RX8130_TimeStatusGet(const RX8130_Type *dev, bool *status);

/*!
 * Get the battery status.
 *
 * @param[in]     dev      Device info.
 * @param[out]    status   Pointer to return the status of the battery.
 *
 * The status is true if the battery is low. Note this cannot be read
 * unless the power mode is set to use the battery.
 *
 * @return True if successful.
 */
bool RX8130_BattStatusGet(const RX8130_Type *dev, bool *status);

#if defined(__cplusplus)
}
#endif /*_cplusplus*/
/** @} */

#endif /* RX8130_H */
