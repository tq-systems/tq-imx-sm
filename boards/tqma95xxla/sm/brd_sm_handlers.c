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

/* Temp Sensor TQMa95xxLA */
#define BOARD_SE97B_DEV_ADDR        0x1BU
/* RTC Address */
#define BOARD_RX8130_DEV_ADDR       0x32U

#endif /* SOM_REV */

#if (defined(MB_REV) && (MB_REV >= 200))

#define BOARD_PCAL9XXX_DEV_ADDR     0x77U

/*! Initial port expander interrupt mask: */
#define PCAL9XXX_INITIAL_MASK       0xFFFEU /* BUTTON_A# */
/*! port expander direction mask: input is '1' */
#define PCAL9XXX_DIRECTION_MASK     0xF33FU
/*! port outport mask: all outputs logical low */
#define PCAL9XXX_OUTPORT_MASK       0xF33FU

/* GPIO1 IRQ for port expander (mainboard) */
#define BOARD_EXP_GPIO1_IRQNUM     14U

#endif

/* GPIO1 IRQ for PMIC */
#define BOARD_PF09_GPIO1_IRQNUM     8U

/* Local types */

/* Local variables */

/* Global variables */

PF09_Type g_pf09Dev;
PF53_Type g_pf5301Dev;
PF53_Type g_pf5302Dev;

#if (defined(SOM_REV) && (SOM_REV >= 200))

/* RTC RX8130 TQMa95xxSA */
RX8130_Type g_rx8130Dev;
/* Temp Sensor TQMa95xxLA */
SE97B_Type g_se97bDev;

#endif /* SOM_REV */

#if (defined(MB_REV) && (MB_REV >= 200))

/* 16-Bit GPIO expander MBa95xxCA */
PCAL9XXX_Type g_pcal9xxxDev;

#endif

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

static int32_t BRD_SM_Rx8130Init(LPI2C_Type *const systemBus);
static int32_t BRD_SM_Se97bInit(LPI2C_Type *const systemBus);

#endif /* SOM_REV */

#if (defined(MB_REV) && (MB_REV >= 200))

static int32_t BRD_SM_Pcal9xxxInit(LPI2C_Type *const systemBus);

#endif

/*--------------------------------------------------------------------------*/
/* Init serial devices                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_SerialDevicesInit(void)
{
    int32_t status = SM_ERR_SUCCESS;
    LPI2C_Type *const s_i2cBases[] = LPI2C_BASE_PTRS;
    rgpio_pin_config_t gpioConfig =
    {
        kRGPIO_DigitalInput,
        0U
    };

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

	    if (status == SM_ERR_SUCCESS)
	    {
		/* Init PMIC IRQ */
		RGPIO_PinInit(GPIO1, BOARD_PF09_GPIO1_IRQNUM, &gpioConfig);
		RGPIO_SetPinInterruptConfig(GPIO1, BOARD_PF09_GPIO1_IRQNUM, kRGPIO_InterruptOutput0,
		    kRGPIO_InterruptLogicZero);
	    }
    } 
#if (defined(SOM_REV) && (SOM_REV >= 200))
    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Rx8130Init(s_i2cBases[BOARD_I2C_INSTANCE]);
    }

    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Se97bInit(s_i2cBases[BOARD_I2C_INSTANCE]);
    }
#endif /* SOM_REV */

#if (defined(MB_REV) && (MB_REV >= 200))
    if (status == SM_ERR_SUCCESS)
    {
        status = BRD_SM_Pcal9xxxInit(s_i2cBases[BOARD_I2C_INSTANCE]);

        if (status == SM_ERR_SUCCESS)
        {
            RGPIO_PinInit(GPIO1, BOARD_EXP_GPIO1_IRQNUM, &gpioConfig);
            RGPIO_SetPinInterruptConfig(GPIO1, BOARD_EXP_GPIO1_IRQNUM, kRGPIO_InterruptOutput0,
                                kRGPIO_InterruptLogicZero);
        }
    }
#endif /* MB_REV */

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
    /* Clear GPIO interrupts */
    RGPIO_ClearPinsInterruptFlags(GPIO1, kRGPIO_InterruptOutput0, flags);

    /* Handle PF09 interrupt */
    if ((flags & (0x1U << BOARD_PF09_GPIO1_IRQNUM)) != 0U)
    {
        /* Asserts low */
        if (RGPIO_PinRead(GPIO1, BOARD_PF09_GPIO1_IRQNUM) == 0U)
        {
            BRD_SM_Pf09Handler();
        }
    }

#if (defined(MB_REV) && (MB_REV >= 200))    /* Handle PEX_INT interrupt */
    if ((flags & (BIT32(BOARD_EXP_GPIO1_IRQNUM))) != 0U)
    {
        /* Asserts low */
        if (RGPIO_PinRead(GPIO1, BOARD_EXP_GPIO1_IRQNUM) == 0U)
        {
            uint32_t status;
            uint32_t value;

            /* Get PCAL9XXX status */
            (void) PCAL9XXX_IntStatusGet(&g_pcal9xxxDev, &status);

            /* Get value and Clear PCAL6408A interrupts */
            (void) PCAL9XXX_InputGet(&g_pcal9xxxDev, &value);

            /* Handle controls interrupts */
            BRD_SM_ControlHandler(status, value);
        }
    }
#endif /* SOM_REV */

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

static int32_t BRD_SM_Se97bInit(LPI2C_Type *const systemBus)
{
    uint32_t status = SM_ERR_SUCCESS;
    se97b_config_t se97bConfig;

    g_se97bDev.i2cBase = systemBus;
    g_se97bDev.devAddr = BOARD_SE97B_DEV_ADDR;

    /* Init the bus expander */
    SE97B_GetDefaultConfig(&se97bConfig);
    /* TODO: initial guess, check when trip points are tested */
    se97bConfig.loLimit = 50 * 1000;
    se97bConfig.hiLimit = 85 * 1000;
    se97bConfig.critical = 105 * 1000;

    /* Initialize SE97B sensor */
    if (kStatus_Success != SE97B_Init(&g_se97bDev, &se97bConfig))
    {
        status = SM_ERR_HARDWARE_ERROR;
    }

    return status;
}

#endif

#if (defined(MB_REV) && (MB_REV >= 200))

static int32_t BRD_SM_Pcal9xxxInit(LPI2C_Type *const systemBus)
{
    uint32_t status = SM_ERR_SUCCESS;
    pcal9xxx_config_t pcal9xxxConfig;

    /* Fill in PCAL9539 handle */
    g_pcal9xxxDev.i2cBase   = systemBus;
    g_pcal9xxxDev.devAddr   = BOARD_PCAL9XXX_DEV_ADDR;
    g_pcal9xxxDev.bankCount = 2U;

    /* Init the bus expander */
    PCAL9XXX_GetDefaultConfig(&g_pcal9xxxDev, &pcal9xxxConfig);
    /* all outputs are initial low and not latched */
    pcal9xxxConfig.inputLatch = PCAL9XXX_DIRECTION_MASK;
    pcal9xxxConfig.direction  = PCAL9XXX_DIRECTION_MASK;
    pcal9xxxConfig.outPort    = PCAL9XXX_OUTPORT_MASK;

    /* Initialize GPIO expander */
    if (kStatus_Success != PCAL9XXX_Init(&g_pcal9xxxDev, &pcal9xxxConfig))
    {
        status = SM_ERR_HARDWARE_ERROR;
    }
    else
    {
        if (kStatus_Success != PCAL9XXX_IntMaskSet(&g_pcal9xxxDev, PCAL9XXX_INITIAL_MASK))
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/* Set bus expander interrupt mask                                          */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_BusExpMaskSet(uint32_t val, uint32_t mask)
{
    static uint32_t cachedMask = PCAL9XXX_INITIAL_MASK;
    /* if a bit is set, the IRQ is masked */
    uint32_t newMask = (cachedMask & ~mask) | val;
    int32_t status = SM_ERR_SUCCESS;

    /* Mask changed? */
    if (cachedMask != newMask)
    {
        if (kStatus_Success == PCAL9XXX_IntMaskSet(&g_pcal9xxxDev, newMask))
        {
            cachedMask = newMask;
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

int32_t BRD_SM_BusExpOutputSet(uint32_t val, uint32_t mask)
{
    static uint32_t cachedOutput = PCAL9XXX_OUTPORT_MASK;

    uint32_t newOutput = cachedOutput | (mask & val);
    int32_t status = SM_ERR_SUCCESS;

    /* Mask changed? */
    if (cachedOutput != newOutput)
    {
        if (kStatus_Success == PCAL9XXX_OutputSet(&g_pcal9xxxDev, newOutput))
        {
            cachedOutput = newOutput;
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    /* Return status */
    return status;
}

#endif /* SOM_REV */
