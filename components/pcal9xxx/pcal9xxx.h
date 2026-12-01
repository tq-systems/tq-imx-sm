// * SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

#ifndef PCAL9XXX_H
#define PCAL9XXX_H

#include "fsl_common.h"
#include "fsl_lpi2c.h"

/*!
 * @addtogroup pcal9xxx
 * @{
 * @file
 * @brief
 *
 * Header file containing the API for the PCAL9XXX I2C GPIO expander.
 */

#if defined(__cplusplus)
extern "C" {
#endif

/******************************************************************************
 * Definitions
 *****************************************************************************/

/*!
 * @name PCAL9XXX I2C Bus Expander Register ID.
 *
 * The driver supports 8- and 16-Bit expanders. API uses register ID and
 * register addresses are calculated based on back count in chip config data
 * (see @ref PCAL9XXX_Type)
 * @{
 */
#define PCAL9XXX_INPUT  0x00U /*!< Input Port Register */
#define PCAL9XXX_OUTPUT 0x01U
#define PCAL9XXX_POLINV 0x02U
#define PCAL9XXX_CONFIG 0x03U

#define PCAL9XXX_DSE0      0x40U
#define PCAL9XXX_DSE1      0x41U
#define PCAL9XXX_INP_LATCH 0x42U
#define PCAL9XXX_PULL_EN   0x43U
#define PCAL9XXX_PULL_SEL  0x44U
#define PCAL9XXX_INT_MASK  0x45U
#define PCAL9XXX_INT_STAT  0x46U
#define PCAL9XXX_OD_CFG    0x4FU

/** @} */

/*! PCAL9XXX driver version. */
#define FSL_PCAL9XXX_DRIVER_VERSION (MAKE_VERSION(1, 0, 0))

/*! PCAL9XXX device info. */
typedef struct
{
    LPI2C_Type *i2cBase; /*!< I2C base address */
    uint8_t devAddr;     /*!< Device I2C address */
    size_t bankCount;    /*!< count of banks in device */
} PCAL9XXX_Type;

/*! PCAL9XXX configuration structure. */
typedef struct
{
    uint32_t polarity;       /*!< Polarity inversion */
    uint32_t direction;      /*!< Direction (in/out) */
    uint32_t outPort;        /*!< output pins logical level */
    uint32_t drvStrength[2]; /*!< Output drive strength */
    uint32_t inputLatch;     /*!< Input latch */
    uint32_t pullEnable;     /*!< Pull-up/pull-down enable */
    uint32_t pullSelect;     /*!< Pull-up/pull-down selection register */
    uint32_t outConfig;      /*!< Output port configuration */
} pcal9xxx_config_t;

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @name PCAL9XXX initialization.
 * @{
 */

/*!
 * @brief Initializes a PCAL9XXX device.
 *
 * @param[in] dev Device info.
 * @param[in] config Pointer to a configuration structure.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_Init(const PCAL9XXX_Type *dev, const pcal9xxx_config_t *config);

/*!
 * @brief De-initializes a PCAL9XXX device.
 *
 * @param[in] dev Device info.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_Deinit(const PCAL9XXX_Type *dev);

/*!
 * @brief Gets the default configuration structure.
 *
 * @param[in]  dev Device info.
 * @param[out] config Pointer to a configuration structure.
 */
void PCAL9XXX_GetDefaultConfig(const PCAL9XXX_Type *dev, pcal9xxx_config_t *config);

/** @} */

/*!
 * @name PCAL9XXX data functions.
 * @{
 */

/*!
 * @brief Read a PCAL9XXX device's input pins.
 *
 * @param[in]  dev Device info.
 * @param[out] inData Pointer to return the input data.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_InputGet(const PCAL9XXX_Type *dev, uint32_t *inData);

/*!
 * @brief Read a PCAL9XXX device's output setting.
 *
 * @param[in]  dev Device info.
 * @param[out] outData pointer to return the current data out.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_OutputGet(const PCAL9XXX_Type *dev, uint32_t *outData);

/*!
 * @brief Write a PCAL9XXX device's output pins.
 *
 * @param[in] dev Device info.
 * @param[in] outData Data to drive out.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_OutputSet(const PCAL9XXX_Type *dev, uint32_t outData);

/** @} */

/*!
 * @name PCAL9XXX interrupt functions.
 * @{
 */

/*!
 * @brief Get a PCAL9XXX device's interrupt mask.
 *
 * @param[in]  dev Device info.
 * @param[out] mask Pointer to return the Interrupt mask.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_IntMaskGet(const PCAL9XXX_Type *dev, uint32_t *mask);

/*!
 * @brief Configure a PCAL9XXX device's interrupt mask.
 *
 * @param[in] dev Device info.
 * @param[in] mask Interrupt mask.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_IntMaskSet(const PCAL9XXX_Type *dev, uint32_t mask);

/*!
 * @brief Read a PCAL9XXX device's interrupt status.
 *
 * @param[in]  dev Device info.
 * @param[out] status Status of interrupts.
 *
 * @return kStatus_Success if successful, MCUXSDK error value otherwise
 */
status_t PCAL9XXX_IntStatusGet(const PCAL9XXX_Type *dev, uint32_t *status);

/** @} */

#if defined(__cplusplus)
}
#endif /*_cplusplus*/
/** @} */

#endif /* PCAL9XXX_H */
