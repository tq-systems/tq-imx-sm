// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

#ifndef TMP1075_H
#define TMP1075_H

#include "fsl_common.h"
#include "fsl_lpi2c.h"

/*!
 * @addtogroup tmp1075
 * @{
 * @file
 * @brief
 *
 * Header file containing the API for the TMP1075 I2C temperature sensor.
 */

#if defined(__cplusplus)
extern "C" {
#endif

/******************************************************************************
 * Definitions
 *****************************************************************************/

/*! TMP1075 driver version. */
#define FSL_TMP1075_DRIVER_VERSION (MAKE_VERSION(1, 0, 0))

/* Sensor Registers */
#define TMP1075_REG_TEMP      0x00U
#define TMP1075_REG_CONFIG    0x01U
#define TMP1075_REG_LOLIMIT   0x02U
#define TMP1075_REG_HILIMIT   0x03U
#define TMP1075_REG_DEVID     0x0fU

#define TMP1075_REG_CONFIG_ONESHOT   BIT(15)
#define TMP1075_REG_CONFIG_RATE_27_5 0x0000
#define TMP1075_REG_CONFIG_RATE_55   0x2000
#define TMP1075_REG_CONFIG_RATE_110  0x4000
#define TMP1075_REG_CONFIG_RATE_220  0x6000
#define TMP1075_REG_CONFIG_FAULT_1   0x0000
#define TMP1075_REG_CONFIG_FAULT_2   0x0800
#define TMP1075_REG_CONFIG_FAULT_3   0x1000
#define TMP1075_REG_CONFIG_FAULT_4   0x1800
#define TMP1075_REG_CONFIG_ALERTPOL  BIT(10)
#define TMP1075_REG_CONFIG_ALERTIRQ  BIT(9)
#define TMP1075_REG_CONFIG_SHUTDOWN  BIT(8)
#define TMP1075_REG_CONFIG_RESERVED  0x00ff

#define TMP1075_REG_DEVID_DEFAULT    0x7500

#define TMP1075_TEMP_MIN (-55 * 1000)
#define TMP1075_TEMP_MAX (125 * 1000)

/*! TMP1075 device info. */
typedef struct
{
    LPI2C_Type *i2cBase;  /*!< I2C base address */
    uint8_t devAddr;      /*!< Device I2C address */
} TMP1075_Type;

/*! TMP1075 configuration structure. */
typedef struct
{
    uint16_t configuration;    /*!< config register */
    int32_t loLimit;           /*!< low limit in milliC° */
    int32_t hiLimit;           /*!< high limit in milliC° */
} tmp1075_config_t;

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @name TMP1075 initialization.
 * @{
 */

/*!
 * @brief Initializes a TMP1075 device.
 *
 * @param[in] dev Device info.
 * @param[in] config Pointer to a configuration structure.
 *
 * @return kStatus_Success if successful.
 */
status_t TMP1075_Init(const TMP1075_Type *dev, const tmp1075_config_t *config);

/*!
 * @brief De-initializes a TMP1075 device.
 *
 * @param[in] dev Device info.
 *
 * @return True if successful.
 */
bool TMP1075_Deinit(const TMP1075_Type *dev);

/*!
 * @brief Get the default configuration structure.
 *
 * @param[out] config Pointer to a configuration structure.
 */
void TMP1075_GetDefaultConfig(tmp1075_config_t *config);

/** @} */

/*!
 * @name TMP1075 data functions.
 * @{
 */

/*!
 * @brief Read TMP1075 temperature
 *
 * @param[in] dev Device info.
 * @param[in] reg register address
 * @param[out] val temperature value in milliC°
 *
 * @return  kStatus_Success if successful.
 */
status_t TMP1075_TempGet(const TMP1075_Type *dev, int32_t *val);

/*!
 * @brief Write TMP1075 temperature alarm
 *
 * @param[in] dev Device info.
 * @param[in] isLo use either TMP1075_REG_LOLIMIT or TMP1075_REG_HILIMIT
 * @param[out] val temperature value (in milliC°)
 *
 * @return  kStatus_Success if successful.
 */
status_t TMP1075_TempLimitSet(const TMP1075_Type *dev, bool isLow, int32_t val);

/*!
 * @brief Read TMP1075 temperature alarm
 *
 * @param[in] dev Device info.
 * @param[in] isLo use either TMP1075_REG_LOLIMIT or TMP1075_REG_HILIMIT
 * @param[out] val points to temperature value (in milliC°)
 *
 * @return  kStatus_Success if successful.
 */
status_t TMP1075_TempLimitGet(const TMP1075_Type *dev, bool isLow, int32_t *val);

/*!
 * @brief Write TMP1075 configuration register.
 *
 * @param[in] dev Device info.
 * @param[in] config new configuration register value.
 *
 * @return  kStatus_Success if successful.
 */
status_t TMP1075_ConfigSet(const TMP1075_Type *dev, uint16_t config);

/*!
 * @brief Read TMP1075 configuration register.
 *
 * @param[in]  dev Device info.
 * @param[out] config current configuration register value.
 *
 * @return  kStatus_Success if successful.
 */
status_t TMP1075_ConfigGet(const TMP1075_Type *dev, uint16_t *config);

#if defined(__cplusplus)
}
#endif /*_cplusplus*/

/** @} */

/** @} */

#endif /* TMP1075_H */
