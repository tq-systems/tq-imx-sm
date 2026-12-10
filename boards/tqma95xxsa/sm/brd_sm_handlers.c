// SPDX-License-Identifier: BSD-3-Clause
/*
** ###################################################################
**
** Copyright 2023-2025 NXP
** Copyright (c) 2024-2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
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
/* File containing the implementation of the handlers for the board.        */
/*==========================================================================*/

/* Includes */

#include "sm.h"
#include "brd_sm.h"
#include "dev_sm.h"
#include "fsl_lpi2c.h"
#include "fsl_rgpio.h"

/* Local defines */

/* I2C device addresses */
#define BOARD_PF09_DEV_ADDR         0x08U
#define BOARD_PF5301_DEV_ADDR       0x2AU
#define BOARD_PF5302_DEV_ADDR       0x29U

#if (defined(SOM_REV) && (SOM_REV >= 200))

/* RTC Address */
#define BOARD_RX8130_DEV_ADDR       0x32U
/* Temp Sensor TQMa95xxSA */
#define BOARD_TMP1075_DEV_ADDR      0x4AU
/* GPIO Expander Address */
#define BOARD_PCAL9538_DEV_ADDR     0x73U
/*! Initial port expander interrupt mask */
#define PCAL9538_INITIAL_MASK                  0x80U
/* GPIO1 IRQ for port expander */
#define BOARD_PCAL9538_GPIO1_IRQNUM  0U

#endif /* SOM_REV */


/* GPIO1 IRQ for PMIC */
#define BOARD_PF09_GPIO1_IRQNUM     14U

/* Local types */

/* Local variables */

/* Global variables */

PF09_Type g_pf09Dev;
PF53_Type g_pf5301Dev;
PF53_Type g_pf5302Dev;

#if (defined(SOM_REV) && (SOM_REV >= 200))

/* GPIO Expander TQMa95xxSA */
PCAL6408A_Type g_pcal9538Dev;
/* RTC RX8130 TQMa95xxSA */
RX8130_Type g_rx8130Dev;
/* Temp Sensor TQMa95xxSA */
TMP1075_Type g_tmp1075Dev;

#endif /* SOM_REV */

irq_prio_info_t g_brdIrqPrioInfo[BOARD_NUM_IRQ_PRIO_IDX] =
{
    [BOARD_IRQ_PRIO_IDX_GPIO1_0] =
    {
        .irqId = GPIO1_0_IRQn,
        .irqCntr = 0U,
        .basePrio = 0U,
        .dynPrioEn = false
    }
};

uint32_t g_pmicFaultFlags = 0U;

/* Local functions */

static void BRD_SM_Pf09Handler(void);

#if (defined(SOM_REV) && (SOM_REV >= 200))

static int32_t BRD_SM_Pcal9538Init(LPI2C_Type *const systemBus);
static void BRD_SM_Pcal9538Handler(void);

static int32_t BRD_SM_Rx8130Init(LPI2C_Type *const systemBus);
static int32_t BRD_SM_Tmp1075Init(LPI2C_Type *const systemBus);

#endif /* SOM_REV */

/*--------------------------------------------------------------------------*/
/* Init serial devices                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_SerialDevicesInit(void)
{
    int32_t status = SM_ERR_SUCCESS;
    LPI2C_Type *const s_i2cBases[] = LPI2C_BASE_PTRS;

    if (status == SM_ERR_SUCCESS)
    {
        /* Fill in PF09 PMIC handle */
        g_pf09Dev.i2cBase = s_i2cBases[BOARD_I2C_INSTANCE];
        g_pf09Dev.devAddr = BOARD_PF09_DEV_ADDR;
        g_pf09Dev.crcEn = true;

        /* Initialize PF09 PMIC */
        if (!PF09_Init(&g_pf09Dev))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }

        /* Disable voltage monitor 1 */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_MonitorEnable(&g_pf09Dev, PF09_VMON1, false))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Disable voltage monitor 2 */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_MonitorEnable(&g_pf09Dev, PF09_VMON2, false))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Disable the PWRUP interrupt */
        if (status == SM_ERR_SUCCESS)
        {
            const uint8_t mask[PF09_MASK_LEN] =
            {
                [PF09_MASK_IDX_STATUS1] = 0x08U
            };

            if (!PF09_IntEnable(&g_pf09Dev, mask, PF09_MASK_LEN, false))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Change the LDO3 sequence */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_PmicWrite(&g_pf09Dev, 0x4AU, 0x1EU, 0xFFU))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Set the LDO3 OV bypass */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_PmicWrite(&g_pf09Dev, 0x7FU, 0xFCU, 0xFFU))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Enable the LDO3 in RUN mode */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_PmicWrite(&g_pf09Dev, 0x7DU, 0x20U, 0xFFU))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Set the OV debounce to 50us due to errata ER011/12 */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_PmicWrite(&g_pf09Dev, 0x37U, 0x94U, 0xFFU))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Save and clear any fault flags */
        if (status == SM_ERR_SUCCESS)
        {
            if (!PF09_FaultFlags(&g_pf09Dev, &g_pmicFaultFlags, true))
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }

        /* Handle any already pending PF09 interrupts */
        if (status == SM_ERR_SUCCESS)
        {
            BRD_SM_Pf09Handler();
        }
    }

    if (status == SM_ERR_SUCCESS)
    {
        /* Fill in PF5301 PMIC handle */
        g_pf5301Dev.i2cBase = s_i2cBases[BOARD_I2C_INSTANCE];
        g_pf5301Dev.devAddr = BOARD_PF5301_DEV_ADDR;

        /* Initialize PF5301 PMIC */
        if (!PF53_Init(&g_pf5301Dev))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }

    }

    if (status == SM_ERR_SUCCESS)
    {
        /* Fill in PF5302 PMIC handle */
        g_pf5302Dev.i2cBase = s_i2cBases[BOARD_I2C_INSTANCE];
        g_pf5302Dev.devAddr = BOARD_PF5302_DEV_ADDR;

        /* Initialize PF5302 PMIC */
        if (!PF53_Init(&g_pf5302Dev))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    if (status == SM_ERR_SUCCESS)
    {
        rgpio_pin_config_t gpioConfig =
        {
            kRGPIO_DigitalInput,
            0U
        };

        /* Init PMIC IRQ */
        RGPIO_PinInit(GPIO1, BOARD_PF09_GPIO1_IRQNUM, &gpioConfig);
        RGPIO_SetPinInterruptConfig(GPIO1, BOARD_PF09_GPIO1_IRQNUM, kRGPIO_InterruptOutput0,
            kRGPIO_InterruptLogicZero);
    }

#if (defined(SOM_REV) && (SOM_REV >= 200))
    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Tmp1075Init(s_i2cBases[BOARD_I2C_INSTANCE]);
    }
    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Rx8130Init(s_i2cBases[BOARD_I2C_INSTANCE]);
    }

    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Pcal9538Init(s_i2cBases[BOARD_I2C_INSTANCE]);
    }
#endif /* SOM_REV */

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* GPIO1 handler                                                            */
/*--------------------------------------------------------------------------*/
void GPIO1_0_IRQHandler(void)
{
    uint32_t flags;

    /* Get GPIO status */
    flags = RGPIO_GetPinsInterruptFlags(GPIO1, kRGPIO_InterruptOutput0);

    /* Handle PF09 interrupt */
    if ((flags & (0x1U << BOARD_PF09_GPIO1_IRQNUM)) != 0U)
    {
        /* Asserts low */
        if (RGPIO_PinRead(GPIO1, BOARD_PF09_GPIO1_IRQNUM) == 0U)
        {
            BRD_SM_Pf09Handler();
        }
    }

#if (defined(SOM_REV) && (SOM_REV >= 200))
    /* Handle PCAL9538 expander interrupt */
    if ((flags & (0x1U << BOARD_PCAL9538_GPIO1_IRQNUM)) != 0U)
    {
        /* Asserts low */
        if (RGPIO_PinRead(GPIO1, BOARD_PCAL9538_GPIO1_IRQNUM) == 0U)
        {
             BRD_SM_Pcal9538Handler();
        }
    }
#endif

    /* Clear GPIO interrupts */
    RGPIO_ClearPinsInterruptFlags(GPIO1, kRGPIO_InterruptOutput0, flags);

    /* Adjust dynamic IRQ priority */
    (void) DEV_SM_IrqPrioUpdate();
}

/*==========================================================================*/

/*--------------------------------------------------------------------------*/
/* PF09 handler                                                             */
/*--------------------------------------------------------------------------*/
static void BRD_SM_Pf09Handler(void)
{
    uint8_t stat[PF09_MASK_LEN] = { 0 };

    /* Read status of interrupts */
    (void) PF09_IntStatus(&g_pf09Dev, stat, PF09_MASK_LEN);

    /* Clear pending */
    (void) PF09_IntClear(&g_pf09Dev, stat, PF09_MASK_LEN);

    /* Handle pending temp interrupts */
    if ((stat[PF09_MASK_IDX_STATUS2] & 0x0FU) != 0U)
    {
        BRD_SM_SensorHandler();
    }
}

#if (defined(SOM_REV) && (SOM_REV >= 200))

static int32_t BRD_SM_Rx8130Init(LPI2C_Type *const systemBus)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Fill in RX8130 RTC handle */
    g_rx8130Dev.i2cBase = systemBus;
    g_rx8130Dev.devAddr = BOARD_RX8130_DEV_ADDR;

    /* Initialize RX8130 RTC */
    if (!RX8130_Init(&g_rx8130Dev))
    {
        status = SM_ERR_HARDWARE_ERROR;
    }

    return status;
}

static int32_t BRD_SM_Pcal9538Init(LPI2C_Type *const systemBus)
{
    int32_t status = SM_ERR_SUCCESS;
    pcal6408a_config_t pcal9538Config;

    /* Fill in PCAL9538 dev */
    g_pcal9538Dev.i2cBase = systemBus;
    g_pcal9538Dev.devAddr = BOARD_PCAL9538_DEV_ADDR;

    /* Init the bus expander */
    PCAL6408A_GetDefaultConfig(&pcal9538Config);
    pcal9538Config.inputLatch = 0xFFU;
    if (!PCAL6408A_Init(&g_pcal9538Dev, &pcal9538Config))
    {
        status = SM_ERR_HARDWARE_ERROR;
    }
    else
    {
        if (!PCAL6408A_IntMaskSet(&g_pcal9538Dev, PCAL9538_INITIAL_MASK))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/* PCAL9538 handler (port expander)                                         */
/*--------------------------------------------------------------------------*/
static void BRD_SM_Pcal9538Handler(void)
{
    uint8_t status = 0, val;

    /* Read status of interrupts */
    (void) PCAL6408A_IntStatusGet(&g_pcal9538Dev, &status);

    /* Get value and Clear PCAL6408A interrupts */
    (void) PCAL6408A_InputGet(&g_pcal9538Dev, &val);
}

static int32_t BRD_SM_Tmp1075Init(LPI2C_Type *const systemBus)
{
    uint32_t status = SM_ERR_SUCCESS;
    tmp1075_config_t tmp1075Config;

    /* Fill in PCAL9538 handle */
    g_tmp1075Dev.i2cBase = systemBus;
    g_tmp1075Dev.devAddr = BOARD_TMP1075_DEV_ADDR;

    /* Init the sensor */
    TMP1075_GetDefaultConfig(&tmp1075Config);
    /* TODO: initial guess, check when trip points are tested */
    tmp1075Config.hiLimit = 85 * 1000;
    tmp1075Config.loLimit = 80 * 1000;

    /* Initialize TMP1075 sensor */
    if (kStatus_Success != TMP1075_Init(&g_tmp1075Dev, &tmp1075Config))
    {
        status = SM_ERR_HARDWARE_ERROR;
    }

    return status;
}

#endif /* SOM_REV */
