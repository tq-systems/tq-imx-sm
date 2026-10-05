// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>,
 * D-82229 Seefeld, Germany.
 * Author: Mohammad Tawsif Ahmad Ansari
 */

/*!
 * @addtogroup se97b
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper for the Epson RX8130 RTC.
 */

#include "se97b.h"
#include "sm.h"
#include <sys/types.h>

/******************************************************************************
 * Definitions
 *****************************************************************************/

/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "components.se97b"
#endif

#define SE97B_ADDRESS_SIZE             0x01
#define SE97B_REGISTER_SIZE            0x02

/*******************************************************************************
 * Variables
 ******************************************************************************/

/******************************************************************************
 * Code
 *****************************************************************************/

/*!
 * @brief Set Temperature register
 *
 * The function takes temperature value in mC°, convert the value with clamping to
 * the allowed range and format and writes the register
 *
 * @param[in] dev            Pointer to the SE97B device instance.
 * @param[in] subAddress     register address.
 * @param[in] temp           Temperature value in mC°
 *
 * @retval kStatus_Success Read completed successfully.
 * @retval Other           LPI2C driver error code.
 */
static status_t SE97B_TempRegSet(const SE97B_Type *dev, uint32_t subAddress, int32_t temp);

/*!
 * @brief Read Temperature in milli Degree Celsius.
 *
 * This function reads temperature in milli Degree Celsius.
 *
 * @param[in] dev            Pointer to the SE97B device instance.
 * @param[in] subAddress     register address.
 * @param[out] temp          Pointer cenverted dtemperature value from register
 *
 * @retval kStatus_Success Read completed successfully.
 * @retval Other           LPI2C driver error code.
 */
static status_t SE97B_TempRegGet(const SE97B_Type *dev, uint32_t subAddress, int32_t *temp);

/*!
 * @brief Check if register address is valid.
 *
 * @param subAddress  address of the register to validate.
 *
 * @retval true       valid register address.
 * @retval false      not a valid register address.
 */
static bool SE97B_IsValidReg(uint32_t subAddress);

/*!
 * @brief Write one Register to the SE97B.
 *
 * Performs an I2C transfer using the MCUXpresso LPI2C driver.
 * The register address is sent first followed by the data bytes.
 *
 * @param dev          Pointer to the SE97B device instance.
 * @param subAddress   Register address to write.
 * @param data         register value.
 *
 * @retval kStatus_Success Write completed successfully.
 * @retval Other           LPI2C driver error code.
 */
static status_t SE97B_RegWrite(const SE97B_Type *dev, const uint32_t subAddress, uint16_t data);

/*!
 * @brief Read one Register from the SE97B.
 *
 * Performs an I2C transfer using the MCUXpresso LPI2C driver.
 * The function sends the address and then reads the requested number of bytes.
 *
 * @param sensor     Pointer to the SE97B device instance.
 * @param subAddress Address of register to read.
 * @param data       Pointer to register value.
 *
 * @retval kStatus_Success Read completed successfully.
 * @retval Other           LPI2C driver error code.
 */
static status_t SE97B_RegRead(const SE97B_Type *dev, const uint32_t subAddress, uint16_t *data);

static int32_t reg_to_millic(uint16_t regval);

static uint16_t millic_to_reg(int32_t temp);

/*******************************************************************************
 * Global Functions
 ******************************************************************************/

/*--------------------------------------------------------------------------*/
/* Initializes a TMP1075 device                                             */
/*--------------------------------------------------------------------------*/
status_t SE97B_Init(const SE97B_Type *dev, const se97b_config_t *config)
{
    se97b_config_t defConfig;
    uint16_t data;
    status_t rc;

    SE97B_GetDefaultConfig(&defConfig);

    rc = SE97B_RegRead(dev, SE97B_DEVICE_ID_REG, &data);
    if (rc == kStatus_Success)
    {
        if (data != SE97B_DEVICE_ID_REG_DEFAULT)
        {
            rc = kStatus_Fail;
        }
    }

    if (rc == kStatus_Success)
    {
        /* Set output config */
        if (config->configuration != defConfig.configuration)
        {
            data = config->configuration;
            (void)SE97B_ConfigSet(dev, data);
        }

        /* Set lower config */
        if (config->loLimit != defConfig.loLimit)
        {
            data = config->loLimit;
            (void)SE97B_TempLimitSet(dev, SE97B_LOWER_ALARM_REG, data);
        }

        /* Set upper config */
        if (config->hiLimit != defConfig.hiLimit)
        {
            data = config->hiLimit;
            (void)SE97B_TempLimitSet(dev, SE97B_UPPER_ALARM_REG, data);
        }
        /* Set upper config */
        if (config->critical != defConfig.critical)
        {
            data = config->critical;
            (void)SE97B_TempLimitSet(dev, SE97B_CRITICAL_TEMP_REG, data);
        }
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* De-initializes a SE97B device                                        */
/*--------------------------------------------------------------------------*/
bool SE97B_Deinit(const SE97B_Type *dev)
{
    return true;
}

/*--------------------------------------------------------------------------*/
/* Get the default configuration structure                                  */
/*--------------------------------------------------------------------------*/
void SE97B_GetDefaultConfig(se97b_config_t *config)
{
    config->configuration = 0x0000U;   /* config reg */
    config->loLimit       = 0U * 1000; /* milli °C */
    config->hiLimit       = 0U * 1000; /* milli °C */
    config->critical      = 0U * 1000; /* milli °C */
}

status_t SE97B_TempGet(const SE97B_Type *dev, int32_t *const temperature)
{
    return SE97B_TempRegGet(dev, SE97B_TEMP_REG, temperature);
}

status_t SE97B_TempLimitSet(const SE97B_Type *dev, uint32_t subAddress, int32_t val)
{
    return SE97B_TempRegSet(dev, subAddress, val);
}

status_t SE97B_TempLimitGet(const SE97B_Type *dev, uint32_t subAddress, int32_t *val)
{
    return SE97B_TempRegGet(dev, subAddress, val);
}

status_t SE97B_ConfigSet(const SE97B_Type *dev, uint16_t config)
{
    return SE97B_RegWrite(dev, SE97B_CONFIGURATION_REG, config & ~(SE97B_CONFIGURATION_RFU));
}

status_t SE97B_ConfigGet(const SE97B_Type *dev, uint16_t *config)
{
    return SE97B_RegRead(dev, SE97B_CONFIGURATION_REG, config);
}

static status_t SE97B_TempRegSet(const SE97B_Type *dev, uint32_t subAddress, int32_t val)
{
    status_t status = kStatus_Success;
    uint16_t data;

    if ((subAddress < SE97B_UPPER_ALARM_REG) || (subAddress > SE97B_CRITICAL_TEMP_REG))
    {
        status = kStatus_InvalidArgument;
    }
    if (status == kStatus_Success)
    {
        data   = millic_to_reg(val);
        status = SE97B_RegWrite(dev, subAddress, data);
    }

    return status;
}

static status_t SE97B_TempRegGet(const SE97B_Type *dev, uint32_t subAddress, int32_t *val)
{
    status_t status = kStatus_Success;
    uint16_t readData;

    if ((subAddress < SE97B_UPPER_ALARM_REG) || (subAddress > SE97B_TEMP_REG))
    {
        status = kStatus_InvalidArgument;
    }
    if (status == kStatus_Success)
    {
        status = SE97B_RegRead(dev, subAddress, &readData);
    }
    if (status == kStatus_Success)
    {
        *val = reg_to_millic(readData);
    }

    return status;
}

static bool SE97B_IsValidReg(uint32_t subAddress)
{
    if ((subAddress > SE97B_LAST_REG) && (subAddress != SE97B_SMBUS_REG))
    {
        return false;
    }
    else
    {
        return true;
    }
}

static status_t SE97B_RegWrite(const SE97B_Type *dev, const uint32_t subAddress, uint16_t data)
{
    uint8_t dataBuffer8Bit[SE97B_REGISTER_SIZE];

    if (SE97B_IsValidReg(subAddress))
    {
        lpi2c_master_transfer_t xfer =
        {
            .flags          = kLPI2C_TransferDefaultFlag,
            .slaveAddress   = dev->devAddr,
            .direction      = kLPI2C_Write,
            .subaddress     = subAddress,
            .subaddressSize = SE97B_ADDRESS_SIZE,
            .data           = dataBuffer8Bit,
            .dataSize       = SE97B_REGISTER_SIZE,
        };

        dataBuffer8Bit[0] = (data >> 8) & 0x00FF;
        dataBuffer8Bit[1] = data & 0x00FF;

        return LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
    }
    else
    {
        return kStatus_InvalidArgument;
    }
}

static status_t SE97B_RegRead(const SE97B_Type *dev, const uint32_t subAddress, uint16_t *data)
{
    uint8_t dataBuffer8Bit[SE97B_REGISTER_SIZE] = { 0, 0 };
    status_t status;

    if (SE97B_IsValidReg(subAddress))
    {
        lpi2c_master_transfer_t xfer =
        {
            .flags          = kLPI2C_TransferDefaultFlag,
            .slaveAddress   = dev->devAddr,
            .direction      = kLPI2C_Read,
            .subaddress     = subAddress,
            .subaddressSize = SE97B_ADDRESS_SIZE,
            .data           = dataBuffer8Bit,
            .dataSize       = SE97B_REGISTER_SIZE,
        };

        status = LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
        if (status == kStatus_Success)
        {
            *data = (int16_t)((dataBuffer8Bit[0] << 8) | dataBuffer8Bit[1]);
        }
        return status;
    }

    return kStatus_InvalidArgument;
}

static int32_t reg_to_millic(uint16_t regval)
{
    int32_t val;
    uint32_t tval = regval & 0x1fff;

    /* sign extend, RFU bits are always zero, 12 bit temperature */
    val = (int32_t)(tval << 19) >> 19;
    /* convert resolution: 0.0625 -> 0.001 */
    val = val * 125 / 2;

    return val;
}

static uint16_t millic_to_reg(int32_t temp)
{
    int32_t buf = temp;

    /* clamp */
    if (buf < SE97B_TEMP_MIN)
    {
        buf = SE97B_TEMP_MIN;
    }
    else if (buf > SE97B_TEMP_MAX)
    {
        buf = SE97B_TEMP_MAX;
    }
    /* convert resolution: 0.001 -> 0.0625, mask out RFU bits */
    return (uint16_t)(buf * 2 / 125) & 0x1ffc;
}

/** @} */
