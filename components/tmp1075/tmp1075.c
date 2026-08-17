// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

/*!
 * @addtogroup tmp1075
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper functions for the TMP1075 I2C temperature sensor.
 */

#include "tmp1075.h"
#include "sm.h"
#include <sys/types.h>

/******************************************************************************
 * Definitions
 *****************************************************************************/

/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "components.tmp1075"
#endif

#define TMP1075_ADDRESS_SIZE             0x01
#define TMP1075_REGISTER_SIZE            0x02

/*******************************************************************************
 * Variables
 ******************************************************************************/

/******************************************************************************
 * Code
 *****************************************************************************/

/* Local Functions */

/*! Read TMP1075 temperature or temperature limit register
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[out]    val         Temperature in m°C
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t TMP1075_TempRegGet(const TMP1075_Type *dev, uint32_t subAddress, int32_t *val);

/*! Set TMP1075 temperature limit register
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[in]     val         Temperature in milliC°
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t TMP1075_TempRegSet(const TMP1075_Type *dev, uint32_t subAddress, int32_t val);

/*! Write a TMP1075 Register
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[in]     tx          register value
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t TMP1075_RegWrite(const TMP1075_Type *dev, uint32_t subAddress, uint16_t tx);

/*! Read a TMP1075 Register
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[out]    rx          register value
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t TMP1075_RegRead(const TMP1075_Type *dev, uint32_t subAddress, uint16_t *rx);

static int32_t reg_to_millic(uint16_t regval);
static uint16_t millic_to_reg(int32_t temp);

/*--------------------------------------------------------------------------*/
/* Initializes a TMP1075 device                                             */
/*--------------------------------------------------------------------------*/
status_t TMP1075_Init(const TMP1075_Type *dev,     const tmp1075_config_t *config)
{
    tmp1075_config_t defConfig;
    uint16_t data;
    status_t rc;

    TMP1075_GetDefaultConfig(&defConfig);

    rc = TMP1075_RegRead(dev, TMP1075_REG_DEVID, &data);
    if (rc == kStatus_Success)
    {
        if (data != TMP1075_REG_DEVID_DEFAULT)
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
            (void)TMP1075_ConfigSet(dev, data);
        }

        /* Set lower config */
        if (config->loLimit != defConfig.loLimit)
        {
            data = config->loLimit;
            (void)TMP1075_TempLimitSet(dev, true, data);
        }

        /* Set upper config */
        if (config->hiLimit != defConfig.hiLimit)
        {
            data = config->hiLimit;
            (void)TMP1075_TempLimitSet(dev, false, data);
        }
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* De-initializes a TMP1075 device                                        */
/*--------------------------------------------------------------------------*/
bool TMP1075_Deinit(const TMP1075_Type *dev)
{
    return true;
}

/*--------------------------------------------------------------------------*/
/* Get the default configuration structure (see TRM, values for TMP1075     */
/*--------------------------------------------------------------------------*/
void TMP1075_GetDefaultConfig(tmp1075_config_t *config)
{
    config->configuration = 0x00FFU;    /* config reg */
    config->loLimit       = 75U * 1000; /* milli °C */
    config->hiLimit       = 80U * 1000; /* milli °C */
}

/*--------------------------------------------------------------------------*/
/* Getter / Setter for TMP1075 device                                       */
/*--------------------------------------------------------------------------*/

status_t TMP1075_TempGet(const TMP1075_Type *dev, int32_t *val)
{
    return TMP1075_TempRegGet(dev, TMP1075_REG_TEMP, val);
}

status_t TMP1075_TempLimitSet(const TMP1075_Type *dev, bool isLow, int32_t val)
{
    return TMP1075_TempRegSet(dev, (isLow) ? TMP1075_REG_LOLIMIT : TMP1075_REG_HILIMIT, val);
}

status_t TMP1075_TempLimitGet(const TMP1075_Type *dev, bool isLow, int32_t *val)
{
    return TMP1075_TempRegGet(dev, (isLow) ? TMP1075_REG_LOLIMIT : TMP1075_REG_HILIMIT, val);
}

status_t TMP1075_ConfigSet(const TMP1075_Type *dev, uint16_t config)
{
    return TMP1075_RegWrite(dev, TMP1075_REG_CONFIG, config | TMP1075_REG_CONFIG_RESERVED);
}

status_t TMP1075_ConfigGet(const TMP1075_Type *dev, uint16_t *config)
{
    return TMP1075_RegRead(dev, TMP1075_REG_CONFIG, config);
}

/*--------------------------------------------------------------------------*/
/* Conversion Regval <=> milliC°                                            */
/*--------------------------------------------------------------------------*/

static int32_t reg_to_millic(uint16_t regval)
{
    /* internal sign extend */
    int32_t val = (int32_t)(int16_t)regval;

    return (int32_t)((val * 1000) / 256);
}

static uint16_t millic_to_reg(int32_t temp)
{
    uint16_t regval;
    int32_t val = temp;

    if (temp < TMP1075_TEMP_MIN)
    {
        val = TMP1075_TEMP_MIN;
    }
    else if (temp > TMP1075_TEMP_MAX)
    {
        val = TMP1075_TEMP_MAX;
    }

    /* conversion to 12 Bit register format */
    regval = (uint16_t)((val << 4) / 1000) << 4;
    /* mask out unused lower bits */
    regval &= 0xfff0;

    return regval;
}

/*--------------------------------------------------------------------------*/
/* Temperature register read / write: private, no register range check      */
/*--------------------------------------------------------------------------*/

static status_t TMP1075_TempRegGet(const TMP1075_Type *dev, uint32_t reg, int32_t *val)
{
    uint16_t data;
    status_t rc;

    rc = TMP1075_RegRead(dev, reg, &data);
    if (rc == kStatus_Success)
    {
        *val = reg_to_millic(data);
    }

    return rc;
}

static status_t TMP1075_TempRegSet(const TMP1075_Type *dev, uint32_t reg, int32_t val)
{
    uint16_t data;
    status_t rc;

    data = millic_to_reg(val);
    rc   = TMP1075_RegWrite(dev, reg, data);

    return rc;
}

/*--------------------------------------------------------------------------*/
/* LPI2C port transmit                                                      */
/*--------------------------------------------------------------------------*/
static status_t TMP1075_RegWrite(const TMP1075_Type *dev, uint32_t subAddress, uint16_t data)
{
    uint8_t buf8[TMP1075_REGISTER_SIZE];
    lpi2c_master_transfer_t xfer =
    {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Write,
        .subaddress     = subAddress,
        .subaddressSize = TMP1075_ADDRESS_SIZE,
        .data           = buf8,
        .dataSize       = TMP1075_REGISTER_SIZE,
    };

    buf8[0] = (data >> 8) & 0xFF;
    buf8[1] = data & 0xFF;

    return LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
}

/*--------------------------------------------------------------------------*/
/* LPI2C port receive                                                       */
/*--------------------------------------------------------------------------*/
static status_t TMP1075_RegRead(const TMP1075_Type *dev, uint32_t subAddress, uint16_t *data)
{
    uint8_t buf8[TMP1075_REGISTER_SIZE];
    lpi2c_master_transfer_t xfer =
    {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Read,
        .subaddress     = subAddress,
        .subaddressSize = TMP1075_ADDRESS_SIZE,
        .data           = buf8,
        .dataSize       = TMP1075_REGISTER_SIZE,
    };
    status_t result;

    result = LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
    if (result == kStatus_Success)
    {
        *data = (int16_t)((buf8[0] << 8) | buf8[1]);
    }

    return result;
}

/** @} */
