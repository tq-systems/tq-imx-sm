// SPDX-License-Identifier: BSD-3-Clause
//*****************************************************************************
/*!
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>,
 * D-82229 Seefeld, Germany.
 * Author: Mohammad Tawsif Ahmad Ansari
 */
//******************************************************************************

#ifndef SE97B_H
#define SE97B_H

#include "fsl_lpi2c.h"
#include "stdint.h"

/*!
 * @addtogroup se97b
 * @{
 * @file
 * @brief
 *
 * Header file containing the API for the SE97B I2C remperature sensor.
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * Definitions
 *****************************************************************************/

/*! SE97B driver version. */
#define FSL_SE97B_DRIVER_VERSION (MAKE_VERSION(1, 0, 0))

/* SE97B Temperature Sensor Register Definitions  */
#define SE97B_CAPABILITY_REG           0x00
#define SE97B_CONFIGURATION_REG        0x01

#define SE97B_CONFIGURATION_RFU        0xf800
#define SE97B_CONFIGURATION_HEN_15     0x0200
#define SE97B_CONFIGURATION_HEN_30     0x0400
#define SE97B_CONFIGURATION_HEN_60     0x0600
#define SE97B_CONFIGURATION_SHDM       BIT(8)
#define SE97B_CONFIGURATION_CTLB       BIT(7)
#define SE97B_CONFIGURATION_AWLB       BIT(6)
#define SE97B_CONFIGURATION_CEVNT      BIT(5)
#define SE97B_CONFIGURATION_ESTAT      BIT(4)
#define SE97B_CONFIGURATION_EOCTL      BIT(3)
#define SE97B_CONFIGURATION_CVO        BIT(2)
#define SE97B_CONFIGURATION_EP         BIT(1)
#define SE97B_CONFIGURATION_EMD        BIT(0)

#define SE97B_UPPER_ALARM_REG          0x02
#define SE97B_LOWER_ALARM_REG          0x03
#define SE97B_CRITICAL_TEMP_REG        0x04
#define SE97B_TEMP_REG                 0x05
#define SE97B_MANUFACTURER_ID_REG      0x06
#define SE97B_DEVICE_ID_REG            0x07

#define SE97B_DEVICE_ID_REG_DEFAULT    0xa203

#define SE97B_LAST_REG                 0x07

#define SE97B_SMBUS_REG                0x22

#define SE97B_TEMP_MIN (-40 * 1000) /* SE97B variant! */
#define SE97B_TEMP_MAX (125 * 1000)

/*******************************************************************************
 * Structure Definition
 ******************************************************************************/

/**
 * @brief Structure to store base address of I2C bus and slave.
 *
 * This structure contains the base address of I2C bus connected to SE97B
 * and the slave address of the SE97B.
 */
typedef struct se97bSensor
{
    LPI2C_Type *i2cBase;  /*!< I2C base address */
    uint8_t devAddr;      /*!< Device I2C address */
} SE97B_Type;

/*! SE97B configuration structure. */
typedef struct
{
    uint16_t configuration;    /*!< config register */
    int32_t loLimit;           /*!< low limit */
    int32_t hiLimit;           /*!< high limit */
    int32_t critical;          /*!< critical temperature */
} se97b_config_t;

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @name SE97B initialization.
 * @{
 */

/*!
 * @brief Initializes a SE97B device.
 *
 * @param[in] dev Device info.
 * @param[in] config Pointer to a configuration structure.
 *
 * @return kStatus_Success if successful.
 */
status_t SE97B_Init(const SE97B_Type *dev, const se97b_config_t *config);

/*!
 * @brief De-initializes a TMP1075 device.
 *
 * @param[in] dev Device info.
 *
 * @return True if successful.
 */
bool SE97B_Deinit(const SE97B_Type *dev);

/*!
 * @brief Gets the default configuration structure.
 *
 * @param[out] config Pointer to a configuration structure.
 */
void SE97B_GetDefaultConfig(se97b_config_t *config);

/** @} */

/*!
 * @brief Read SE97B register
 *
 * @param[in] dev      Device info.
 * @param[in] reg      register address
 * @param[out] data    register value
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_ReadReg(const SE97B_Type sensor, const uint32_t subAddress, uint16_t *const data);

/*!
 * @brief Write SE97B register
 *
 * @param[in] dev      Device info.
 * @param[in] reg      register address
 * @param[out] data    register value
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_WriteReg(const SE97B_Type sensor, const uint32_t subAddress, uint16_t *const data);

/*!
 * @name SE97B data functions.
 * @{
 */

/*!
 * @brief Read temperature from SE97B register
 *
 * @param[in] dev Device info.
 * @param[in] reg temperatur / limit register address
 * @param[out] val temperature value in milliC°
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_TempGet(const SE97B_Type *dev, int32_t *const val);

/*!
 * @brief Write temperature limit to SE97B
 *
 * @param[in] dev Device info.
 * @param[in] reg limit register address
 * @param[in] val temperature value in milliC°
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_TempLimitSet(const SE97B_Type *dev, uint32_t subAddress, int32_t val);

/*!
 * @brief Read SE97B temperature limit register
 *
 * @param[in] dev Device info.
 * @param[in] reg register address
 * @param[out] val temperature value in milliC°
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_TempLimitGet(const SE97B_Type *dev, uint32_t subAddress, int32_t *val);

/*!
 * @brief Write SE97B configuration register
 *
 * @param[in] dev Device info.
 * @param[in] config register value
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_ConfigSet(const SE97B_Type *dev, uint16_t config);

/*!
 * @brief Read SE97B configuration register
 *
 * @param[in] dev Device info.
 * @param[out] config register value
 *
 * @return  kStatus_Success if successful.
 */
status_t SE97B_ConfigGet(const SE97B_Type *dev, uint16_t *config);

#ifdef __cplusplus
}
#endif

/** @} */

#endif
