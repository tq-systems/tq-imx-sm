// * SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

/*!
 * @addtogroup pcal9xxx
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper for PCAL9xxx compatible GPIO expander.
 */

#include "pcal9xxx.h"

/******************************************************************************
 * Definitions
 *****************************************************************************/

/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "components.pcal9xxx"
#endif

#define PCAL9XXX_MAX_BANK 2U

/*******************************************************************************
 * Variables
 ******************************************************************************/

/******************************************************************************
 * Code
 *****************************************************************************/

static status_t PCAL9XXX_SetupXfer(const PCAL9XXX_Type *dev, uint32_t regAddrId, lpi2c_master_transfer_t *xfer);

static bool isSucceeded(status_t status)
{
    return (status == kStatus_Success);
}

static status_t PCAL9XXX_WriteRegister(const PCAL9XXX_Type *dev, uint32_t regAddrId, uint32_t regVal);
static status_t PCAL9XXX_ReadRegister(const PCAL9XXX_Type *dev, uint32_t regAddrId, uint32_t *regVal);

/*--------------------------------------------------------------------------*/
/* Initializes a PCAL9XXX device                                           */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_Init(const PCAL9XXX_Type *dev, const pcal9xxx_config_t *config)
{
    pcal9xxx_config_t defConfig;
    status_t rc = kStatus_Success;

    if ((dev->bankCount < 1U) || (dev->bankCount > PCAL9XXX_MAX_BANK))
    {
        rc = kStatus_InvalidArgument;
    }

    if (isSucceeded(rc))
    {
        PCAL9XXX_GetDefaultConfig(dev, &defConfig);

        /* Set output config */
        if (config->outConfig != defConfig.outConfig)
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_OD_CFG, config->outConfig);
        }

        /* Set output drive strength 0 */
        if (isSucceeded(rc) && (config->drvStrength[0] != defConfig.drvStrength[0]))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_DSE0, config->drvStrength[0]);
        }

        /* Set output drive strength 0 */
        if (isSucceeded(rc) && (config->drvStrength[1] != defConfig.drvStrength[1]))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_DSE1, config->drvStrength[1]);
        }

        /* Set direction */
        if (isSucceeded(rc) && (config->direction != defConfig.direction))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_CONFIG, config->direction);
        }

        /* Set pull select */
        if (isSucceeded(rc) && (config->pullSelect != defConfig.pullSelect))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_PULL_SEL, config->pullSelect);
        }

        /* Set pull enable */
        if (isSucceeded(rc) && (config->pullEnable != defConfig.pullEnable))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_PULL_EN, config->pullEnable);
        }

        /* Set polarity */
        if (isSucceeded(rc) && (config->polarity != defConfig.polarity))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_POLINV, config->polarity);
        }

        /* Set latch */
        if (isSucceeded(rc) && (config->inputLatch != defConfig.inputLatch))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_INP_LATCH, config->inputLatch);
        }

        /* Set output port value after all properties set */
        if (isSucceeded(rc) && (config->outPort != defConfig.outPort))
        {
            rc = PCAL9XXX_WriteRegister(dev, PCAL9XXX_OUTPUT, config->direction);
        }
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* De-initializes a PCAL9XXX device                                        */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_Deinit(const PCAL9XXX_Type *dev)
{
    return PCAL9XXX_IntMaskSet(dev, (dev->bankCount * 8U) - 1U);
}

/*--------------------------------------------------------------------------*/
/* Get the default configuration structure                                  */
/*--------------------------------------------------------------------------*/
void PCAL9XXX_GetDefaultConfig(const PCAL9XXX_Type *dev, pcal9xxx_config_t *config)
{
    uint32_t mask = (dev->bankCount * 8U) - 1U;

    config->polarity       = 0x00U;             /* No inversion */
    config->outPort        = 0xFFFFFFFF & mask; /* All output high */
    config->direction      = 0xFFFFFFFF & mask; /* All inputs */
    config->drvStrength[0] = 0xFFFFFFFF & mask; /* Full drive */
    config->drvStrength[1] = 0xFFFFFFFF & mask; /* Full drive */
    config->inputLatch     = 0x00U;             /* Not latched */
    config->pullEnable     = 0x00U;             /* No pull */
    config->pullSelect     = 0xFFFFFFFF & mask; /* 100K pull-up */
    /* 1 Byte Register, bitmap per bank */
    config->outConfig      = 0x00U;             /* Push-pull */
}

/*--------------------------------------------------------------------------*/
/* Read a PCAL9XXX device's input pins                                      */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_InputGet(const PCAL9XXX_Type *dev, uint32_t *inData)
{
    return PCAL9XXX_ReadRegister(dev, PCAL9XXX_INPUT, inData);
}

/*--------------------------------------------------------------------------*/
/* Read a PCAL9XXX device's output setting                                  */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_OutputGet(const PCAL9XXX_Type *dev, uint32_t *outData)
{
    return PCAL9XXX_ReadRegister(dev, PCAL9XXX_OUTPUT, outData);
}

/*--------------------------------------------------------------------------*/
/* Write a PCAL9XXX device's output pins                                    */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_OutputSet(const PCAL9XXX_Type *dev, uint32_t outData)
{
    return PCAL9XXX_WriteRegister(dev, PCAL9XXX_OUTPUT, outData);
}

/*--------------------------------------------------------------------------*/
/* Get a PCAL9XXX device's interrupt mask                                   */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_IntMaskGet(const PCAL9XXX_Type *dev, uint32_t *mask)
{
    return PCAL9XXX_ReadRegister(dev, PCAL9XXX_INT_MASK, mask);
}

/*--------------------------------------------------------------------------*/
/* Configure a PCAL9XXX device's interrupt mask                             */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_IntMaskSet(const PCAL9XXX_Type *dev, uint32_t mask)
{
    return PCAL9XXX_WriteRegister(dev, PCAL9XXX_INT_MASK, mask);
}

/*--------------------------------------------------------------------------*/
/* Read a PCAL9XXX device's interrupt status                                */
/*--------------------------------------------------------------------------*/
status_t PCAL9XXX_IntStatusGet(const PCAL9XXX_Type *dev, uint32_t *mask)
{
    return PCAL9XXX_ReadRegister(dev, PCAL9XXX_INT_STAT, mask);
}

/*==========================================================================*/

static status_t PCAL9XXX_SetupXfer(const PCAL9XXX_Type *dev, uint32_t regAddrId, lpi2c_master_transfer_t *xfer)
{
    status_t rc = kStatus_Success;

    xfer->dataSize = dev->bankCount;
    if (regAddrId <= PCAL9XXX_CONFIG)
    {
        xfer->subaddress = dev->bankCount * regAddrId;
    }
    else if ((regAddrId >= PCAL9XXX_DSE0) && (regAddrId <= PCAL9XXX_INT_STAT))
    {
        xfer->subaddress = (regAddrId - PCAL9XXX_DSE0) * dev->bankCount + PCAL9XXX_DSE0;
    }
    else if (regAddrId == PCAL9XXX_OD_CFG)
    {
        xfer->subaddress = PCAL9XXX_OD_CFG;
        xfer->dataSize   = 1U;
    }
    else
    {
        rc = kStatus_InvalidArgument;
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* LPI2C port transmit                                                      */
/*--------------------------------------------------------------------------*/
static status_t PCAL9XXX_WriteRegister(const PCAL9XXX_Type *dev, uint32_t regAddrId, uint32_t val)
{
    lpi2c_master_transfer_t xfer = {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Write,
        .subaddressSize = 1U,
    };
    status_t rc;

    rc = PCAL9XXX_SetupXfer(dev, regAddrId, &xfer);
    if (isSucceeded(rc))
    {
        uint8_t buffer[PCAL9XXX_MAX_BANK];

        buffer[0] = (uint8_t)(val & 0xffU);
        if (xfer.dataSize == 2U)
        {
            buffer[1] = (uint8_t)(val >> 8U) & 0xffU;
        }

        xfer.data = buffer;
        rc        = LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* LPI2C port receive                                                       */
/*--------------------------------------------------------------------------*/
static status_t PCAL9XXX_ReadRegister(const PCAL9XXX_Type *dev, uint32_t regAddrId, uint32_t *val)
{
    lpi2c_master_transfer_t xfer = {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Read,
        .subaddressSize = 1U,
    };
    status_t rc;

    rc = PCAL9XXX_SetupXfer(dev, regAddrId, &xfer);
    if (isSucceeded(rc))
    {
        uint8_t buffer[PCAL9XXX_MAX_BANK];

        xfer.data = buffer;
        rc        = LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
        if (rc == kStatus_Success)
        {
            *val |= (uint32_t)buffer[0];
            if (xfer.dataSize == 2U)
            {
                *val |= (uint32_t)buffer[1] << 8U;
            }
        };
    }

    return rc;
}
