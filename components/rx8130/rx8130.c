// * SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

/*!
 * @addtogroup rx8130
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper for the Epson RX8130 RTC.
 */

/* Includes */

#include "clk_time.h"
#include "rx8130.h"
#include "sm.h"
#include <sys/types.h>

/* Local Defines */

/* register space */
#define RX8130_FIRST_REG                0x10U
#define RX8130_LAST_REG                 0x31U

#define RX8130_REG_SEC                  0x10U
#define RX8130_REG_MIN                  0x11U
#define RX8130_REG_HOUR                 0x12U
#define RX8130_REG_WDAY                 0x13U
#define RX8130_REG_MDAY                 0x14U
#define RX8130_REG_MONTH                0x15U
#define RX8130_REG_YEAR                 0x16U
#define RX8130_REG_ALARM_MIN            0x17U
#define RX8130_REG_ALARM_MIN_AE         BIT8(7)

#define RX8130_REG_ALARM_HOUR           0x18U
#define RX8130_REG_ALARM_HOUR_AE        BIT8(7)

#define RX8130_REG_ALARM_WEEK_OR_DAY    0x19U
#define RX8130_REG_ALARM_WEEK_OR_DAY_AE BIT8(7)

#define RX8130_REG_EXTENSION            0x1cU
#define RX8130_REG_EXTENSION_TSEL0      BIT8(0)
#define RX8130_REG_EXTENSION_TSEL1      BIT8(1)
#define RX8130_REG_EXTENSION_TSEL2      BIT8(2)
#define RX8130_REG_EXTENSION_WADA	    BIT8(3)
#define RX8130_REG_EXTENSION_TE         BIT8(4)
#define RX8130_REG_EXTENSION_USEL       BIT8(5)
#define RX8130_REG_EXTENSION_FSEL0      BIT8(6)
#define RX8130_REG_EXTENSION_FESL1	    BIT8(7)

#define RX8130_REG_FLAG                 0x1dU
#define RX8130_REG_FLAG_VBFF            BIT8(0)
#define RX8130_REG_FLAG_VLF             BIT8(1)
#define RX8130_REG_FLAG_RSF             BIT8(2)
#define RX8130_REG_FLAG_AF              BIT8(3)
#define RX8130_REG_FLAG_TF              BIT8(4)
#define RX8130_REG_FLAG_UF              BIT8(5)
#define RX8130_REG_FLAG_VBLF            BIT8(7)

#define RX8130_REG_CONTROL0             0x1eU
#define RX8130_REG_CONTROL0_TBKE        BIT8(0)
#define RX8130_REG_CONTROL0_TBKON       BIT8(1)
#define RX8130_REG_CONTROL0_TSTP        BIT8(2)
#define RX8130_REG_CONTROL0_AIE         BIT8(3)
#define RX8130_REG_CONTROL0_TIE         BIT8(4)
#define RX8130_REG_CONTROL0_UIE         BIT8(5)
#define RX8130_REG_CONTROL0_STOP        BIT8(6)
#define RX8130_REG_CONTROL0_TEST        BIT8(7)

#define RX8130_REG_CONTROL1             0x1fU
#define RX8130_REG_CONTROL1_VSEL0       BIT8(0)
#define RX8130_REG_CONTROL1_VSEL1       BIT8(1)
#define RX8130_REG_CONTROL1_VSEL        BIT8(2)
#define RX8130_REG_CONTROL1_INIEN       BIT8(4)
#define RX8130_REG_CONTROL1_CHGEN       BIT8(5)
#define RX8130_REG_CONTROL1_TSEL0       BIT8(6)
#define RX8130_REG_CONTROL1_TSEL1       BIT8(7)

#define RX8130_REG_USR0                 0x20U
#define RX8130_REG_USR1                 0x21U
#define RX8130_REG_USR2                 0x22U
#define RX8130_REG_USR3                 0x23U

#define RX8130_REG_DIG_OFFSET           0x30U
#define RX8130_REG_DIG_OFFSET_DTE       BIT8(7)

#define RX8130_REG_EXTENSION1           0x31U
#define RX8130_REG_EXTENSION1_VBLFE     BIT8(0)

/* Local Types */
typedef struct
{
    uint8_t offset;
    uint8_t value;
} rx8130_reg_t;

/*******************************************************************************
 * Local Functions
 ******************************************************************************/

/*! Generic Write to RX8130
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[in]     txBuff      buffer to transmit
 * @param[in]     len         Bytes in buffer to write.
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t RX8130_LPI2C_Send(const RX8130_Type *dev,
    uint32_t subAddress, uint8_t *txBuff, size_t txBuffSize);

/*! Generic Read from RX8130
 *
 * @param[in]     dev         Device info.
 * @param[in]     subAddress  Register address.
 * @param[in]     rxBuff      buffer to receive data
 * @param[in]     len         Bytes in buffer to read.
 *
 * @return kStatus_Success if successful, otherwise MCUXSDK error code
 */
static status_t RX8130_LPI2C_Receive(const RX8130_Type *dev,
    uint32_t subAddress, uint8_t *rxBuff, size_t rxBuffSize);

/*! software reset handler
 *
 * @param[in]     dev         Device info.
 *
 * Implements the software reset flow according o manufacturer data sheet
 */
static void RX8130_SwReset(const RX8130_Type *dev);

/*! Register dump if compiled with DEBUG
 *
 * @param[in]     dev         Device info.
 *
 * Dump registers starting with RX8130_FIRST_REG.
 */
static void RX8130_Dump(const RX8130_Type *dev);

static uint8_t Bin2Bcd(uint32_t dec);
static uint32_t Bcd2Bin(uint8_t bcd);

/*******************************************************************************
 * Global Functions
 ******************************************************************************/

/*--------------------------------------------------------------------------*/
/* Initialize RTC                                                           */
/*--------------------------------------------------------------------------*/
bool RX8130_Init(const RX8130_Type *dev)
{
    bool status = true;
    uint64_t seconds;
    uint8_t reg;

    /* see RM fig 42 init sequence */
    /* 1) POR + 30 msec: OEI, ELE firmware etc ...  */
    /* 2) Dummy read */
    (void) RX8130_RtcRead(dev, RX8130_REG_FLAG, &reg, sizeof(reg));
    /* Query VLF / Oscillator loss */
    if (RX8130_RtcRead(dev, RX8130_REG_FLAG, &reg, sizeof(reg)))
    {
        if (reg & RX8130_REG_FLAG_VLF)
        {
            printf("RX8130: VLF detected, do SW Reset\n");
            /* SW reset sequence + wait for VLF clear */
            RX8130_SwReset(dev);
            /* Disable Digital Offset */
            (void) RX8130_RtcModifyReg(dev, RX8130_REG_DIG_OFFSET, 0, RX8130_REG_DIG_OFFSET_DTE);
            /* Clear Extension Register: FOUT=OFF, TE (Timer Enable) = OFF */
            (void) RX8130_RtcModifyReg(dev, RX8130_REG_EXTENSION,
                RX8130_REG_EXTENSION_FSEL0 | RX8130_REG_EXTENSION_FESL1,
                RX8130_REG_EXTENSION_FSEL0 | RX8130_REG_EXTENSION_FESL1 | RX8130_REG_EXTENSION_TE);
            /* Control0 Register: Clear TEST, Alarm / Timer / Update IRQ Enable */
            (void) RX8130_RtcModifyReg(dev, RX8130_REG_CONTROL0, 0,
                RX8130_REG_CONTROL0_TEST | RX8130_REG_CONTROL0_AIE | RX8130_REG_CONTROL0_TIE | RX8130_REG_CONTROL0_UIE);
            /* Control1 Register: Enable power switching, disable charge */
            (void) RX8130_RtcModifyReg(dev, RX8130_REG_CONTROL1, RX8130_REG_CONTROL1_INIEN,
                RX8130_REG_CONTROL1_INIEN | RX8130_REG_CONTROL1_CHGEN);
            SystemTimeDelay(10);
            /* Set Initial Time */
            seconds = (u_int64_t)(2001 - 1970) * (u_int64_t)(24 * 60 * 60) * 365;
            (void) RX8130_RtcSet(dev, seconds);
        }

        RX8130_Dump(dev);
    }
    else
    {
        status = false;
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/* Registers write                                                          */
/*--------------------------------------------------------------------------*/
bool RX8130_RtcWrite(const RX8130_Type *dev, uint32_t regAddr, uint8_t *val, size_t len)
{
    bool rc;

    printf("INFO: %s: try %x -> %x\n", __func__, regAddr, (uint32_t)val[0]);

    if ((regAddr >= RX8130_FIRST_REG) && (regAddr + len <= RX8130_LAST_REG))
    {
        if ((dev == NULL) || (val == NULL))
        {
            rc = false;
        }
        else
        {
            rc = (RX8130_LPI2C_Send(dev, regAddr, val, len) == kStatus_Success);
        }
    }
    else
    {
        rc = false;
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* Registers read                                                           */
/*--------------------------------------------------------------------------*/
bool RX8130_RtcRead(const RX8130_Type *dev, uint32_t regAddr, uint8_t *val, size_t len)
{
    bool rc;

    if ((regAddr >= RX8130_FIRST_REG) && (regAddr + len <= RX8130_LAST_REG))
    {
        if ((dev == NULL) || (val == NULL))
        {
            rc = false;
        }
        else
        {
            rc = (RX8130_LPI2C_Receive(dev, regAddr, val, len) == kStatus_Success);
        }
    }
    else
    {
        rc = false;
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/* Register modify one byte                                                  */
/*--------------------------------------------------------------------------*/
bool RX8130_RtcModifyReg(const RX8130_Type *dev, uint32_t regAddr,
    uint8_t val, uint8_t mask)
{
    bool rc = true;

    if ((regAddr >= RX8130_FIRST_REG) && (regAddr < RX8130_LAST_REG))
    {
        if (dev == NULL)
        {
            rc = false;
        }
        else
        {
            uint8_t data = val;

            /* If not updating entire register, perform a read-modify-write */
            if (mask != 0xFFU)
            {
                rc = RX8130_RtcRead(dev, regAddr, &data, sizeof(data));
                if (rc)
                {
                    data = (val & mask) | (data & (~mask));
                }
            }

            if (rc)
            {
                rc = (RX8130_LPI2C_Send(dev, regAddr, &data, sizeof(data)) == kStatus_Success);
            }
        }
    }
    else
    {
        rc = false;
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/*  Write RTC time                                                          */
/*--------------------------------------------------------------------------*/
int32_t RX8130_RtcSet(const RX8130_Type *dev, uint64_t sec)
{
    struct clocktime ct;
    int32_t status = SM_ERR_SUCCESS;

    if (dev == NULL)
    {
        status = SM_ERR_INVALID_PARAMETERS;
    }

    if (status == SM_ERR_SUCCESS)
    {
        status = SecondsToClockTime(sec, &ct);
    }

    if (status == SM_ERR_SUCCESS)
    {
        if ((ct.year < 2000) && (ct.year >= 2100))
        {
            status = SM_ERR_INVALID_PARAMETERS;
        }
    }

    if (status == SM_ERR_SUCCESS)
    {
        /* Stop timer */
        if (RX8130_RtcModifyReg(dev, RX8130_REG_CONTROL0, RX8130_REG_CONTROL0_STOP,
                                RX8130_REG_CONTROL0_STOP))
        {
            uint8_t txBuf[7];

            /* Convert to BCD */
            txBuf[RX8130_REG_SEC - RX8130_FIRST_REG] = Bin2Bcd(ct.sec);
            txBuf[RX8130_REG_MIN - RX8130_FIRST_REG] = Bin2Bcd(ct.min);
            txBuf[RX8130_REG_HOUR - RX8130_FIRST_REG] = Bin2Bcd(ct.hour);
            txBuf[RX8130_REG_WDAY - RX8130_FIRST_REG] = 1 << ct.dow;
            txBuf[RX8130_REG_MDAY - RX8130_FIRST_REG] = Bin2Bcd(ct.day);
            txBuf[RX8130_REG_MONTH - RX8130_FIRST_REG] = Bin2Bcd(ct.mon);
            /* counter from 0 .. 99, map to 2000 .. 2099 */
            txBuf[RX8130_REG_YEAR - RX8130_FIRST_REG] = Bin2Bcd(ct.year - 2000);

            /* Set all date/time values */
            if (RX8130_RtcWrite(dev, RX8130_REG_SEC, txBuf, sizeof(txBuf)))
            {
                /* Start timer */
                (void)RX8130_RtcModifyReg(dev, RX8130_REG_CONTROL0, 0x00U,
                                         RX8130_REG_CONTROL0_STOP);
            }
            else
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/*  Read RTC time                                                           */
/*--------------------------------------------------------------------------*/
int32_t RX8130_RtcGet(const RX8130_Type *dev, uint64_t *seconds)
{
    int32_t status = SM_ERR_SUCCESS;
    uint8_t rxBuf[7] = { 0 };
    uint8_t rflag;

    if (RX8130_RtcRead(dev, RX8130_REG_FLAG, &rflag, sizeof(rflag)))
    {
        if (rflag & RX8130_REG_FLAG_VLF)
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
        else
        {
            /* Read all date/time values */
            if (RX8130_RtcRead(dev, RX8130_REG_SEC, rxBuf, sizeof(rxBuf)))
            {
                struct clocktime ct = {0};

                /* Convert from BCD */
                ct.sec = Bcd2Bin(rxBuf[RX8130_REG_SEC - RX8130_FIRST_REG]);
                ct.min = Bcd2Bin(rxBuf[RX8130_REG_MIN - RX8130_FIRST_REG]);
                ct.hour = Bcd2Bin(rxBuf[RX8130_REG_HOUR - RX8130_FIRST_REG]);
                /* not used ... */
                /* weekday = rxBuf[RX8130_REG - RX8130_FIRST_REG]; */
                ct.day = Bcd2Bin(rxBuf[RX8130_REG_MDAY - RX8130_FIRST_REG]);
                ct.mon = Bcd2Bin(rxBuf[RX8130_REG_MONTH - RX8130_FIRST_REG]);
                /* counter from 0 .. 99, map to 2000 .. 2099 */
                ct.year = Bcd2Bin(rxBuf[RX8130_REG_YEAR - RX8130_FIRST_REG]) + 2000;

                status = ClockTimeToSeconds(&ct, seconds);
            }
            else
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }
    }
    else
    {
        status = SM_ERR_HARDWARE_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/*  Write RTC alarm                                                         */
/*--------------------------------------------------------------------------*/
int32_t RX8130_AlarmSet(const RX8130_Type *dev, u_int64_t seconds)
{
    struct clocktime ct;
    int32_t status = SM_ERR_SUCCESS;

    status = SecondsToClockTime(seconds, &ct);   

    if (status == SM_ERR_SUCCESS)
    {
        /* Disable and clear alarm */
        if (RX8130_IntEnable(dev, false))
        {
            uint8_t txBuf[3];

            /* Convert to BCD */
            txBuf[/* RX8130_REG_ALARM_MIN */         0] = Bin2Bcd(ct.min);
            txBuf[/* RX8130_REG_ALARM_HOUR */        1] = Bin2Bcd(ct.hour);
            txBuf[/* RX8130_REG_ALARM_WEEK_OR_DAY */ 2] = Bin2Bcd(ct.day);

            /* Set all alarm date/time values */
            if (RX8130_RtcWrite(dev, RX8130_REG_ALARM_MIN, txBuf, sizeof(txBuf)))
            {
                /* set day as alarm target */
                if (RX8130_RtcModifyReg(dev, RX8130_REG_EXTENSION, RX8130_REG_EXTENSION_WADA,
                                       RX8130_REG_EXTENSION_WADA))
                {
                    status = SM_ERR_SUCCESS;
                }
                else
                {
                    status = SM_ERR_HARDWARE_ERROR;
                }
            }
            else
            {
                status = SM_ERR_HARDWARE_ERROR;
            }
        }
        else
        {
            status = SM_ERR_HARDWARE_ERROR;
        }
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/*  Set power mode                                                          */
/*  see BRD_SM_BbmRtcTimeSet, VLF handled during Init, triggers reset       */
/*  TODO: disable trickle charge / enable power switching,                  */
/*        FOUT bit function, CHGEN bit function is handled in reset         */
/*        sequence if VLF was detected                                      */
/*--------------------------------------------------------------------------*/
bool RX8130_PowerModeSet(const RX8130_Type *dev, uint32_t mode)
{
    return true;
}

/*--------------------------------------------------------------------------*/
/*  Configure interrupt enable                                              */
/*--------------------------------------------------------------------------*/
bool RX8130_IntEnable(const RX8130_Type *dev, bool enable)
{
    uint8_t val = enable ? RX8130_REG_CONTROL0_AIE : 0x00U;
    bool rc;

    /* Set AIE */
    rc = RX8130_RtcModifyReg(dev, RX8130_REG_CONTROL0, val, RX8130_REG_CONTROL0_AIE);

    /* Clear interrupt if disable */
    if (rc && !enable)
    {
        rc = RX8130_IntClear(dev);
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/*  Clear interrupt                                                         */
/*--------------------------------------------------------------------------*/
bool RX8130_IntClear(const RX8130_Type *dev)
{
    bool rc;

    rc = RX8130_RtcModifyReg(dev, RX8130_REG_FLAG, 0U, RX8130_REG_FLAG_AF);

    return rc;
}

/*--------------------------------------------------------------------------*/
/*  Get status of the time                                                  */
/*--------------------------------------------------------------------------*/
bool RX8130_TimeStatusGet(const RX8130_Type *dev, bool *status)
{
    uint8_t val;
    bool rc;

    rc = RX8130_RtcRead(dev, RX8130_REG_FLAG, &val, sizeof(val));
    if (rc)
    {
        *status = ((val & RX8130_REG_FLAG_VLF) != 0U);
    }

    return rc;
}

/*--------------------------------------------------------------------------*/
/*  Get status of the battery                                               */
/*--------------------------------------------------------------------------*/
bool RX8130_BattStatusGet(const RX8130_Type *dev, bool *status)
{
    uint8_t val;
    bool rc;

    rc = RX8130_RtcRead(dev, RX8130_REG_FLAG, &val, sizeof(val));
    if (rc)
    {
        *status = ((val & RX8130_REG_FLAG_VBLF) != 0U);
    }

    return rc;
}

/*==========================================================================*/

static void RX8130_SwReset(const RX8130_Type *dev)
{
    /*
     * RX8130CE manual, 18.2 Software Reset
     */

    /*
     * SW Reset: RM fig 43
     * ensure initial power up time, write to undocumented registers
     * - 00h -> Reg 1eh
     * - 80h -> Reg 1eh
     * - 6ch -> Reg 50h
     * - 01h -> Reg 53h
     * - 03h -> Reg 66h
     * - 02h -> Reg 6bh
     * - 01h -> Reg 6bh
     * - Wait 125 msec
     */
    static const rx8130_reg_t resetSequence[] =
    {
        { 0x1e, 0x00 },
        { 0x1e, 0x80 },
        { 0x50, 0x6c },
        { 0x53, 0x01 },
        { 0x66, 0x03 },
        { 0x6b, 0x02 },
        { 0x6b, 0x01 },
    };
    uint8_t reg;

    SystemTimeDelay(25 * 1000);

    for (size_t i = 0; i < ARRAY_SIZE(resetSequence); ++i)
    {
        /* Write data without address check, use of undocumented registers */
        uint8_t val = resetSequence[i].value;
        (void)RX8130_LPI2C_Send(dev, resetSequence[i].offset, &val, sizeof(val));
    }

    SystemTimeDelay(150 * 1000);

    /* TODO: endless loop in case of error */
    do {
        (void) RX8130_RtcModifyReg(dev, RX8130_REG_FLAG, 0, RX8130_REG_FLAG_VLF | RX8130_REG_FLAG_RSF);
        SystemTimeDelay(1);
        (void)(RX8130_RtcRead(dev, RX8130_REG_FLAG, &reg, sizeof(reg)));
    } while (reg & RX8130_REG_FLAG_VLF);
}

static void RX8130_Dump(const RX8130_Type *dev)
{
#if defined(DEBUG)
    /* All Time / Alarm / Status / Config regs, no nvMem and undocumented regs */
    uint8_t regs[RX8130_REG_USR0 - RX8130_FIRST_REG];
    size_t i;

    RX8130_RtcRead(dev, RX8130_FIRST_REG, regs, sizeof(regs));
    for (i = 0; i < ARRAY_SIZE(regs); ++i)
    {
        printf("%x\t\%x\n", i + RX8130_FIRST_REG, (uint32_t)regs[i]);
    }
#endif
}

/*--------------------------------------------------------------------------*/
/* Convert decimal to BCD                                                   */
/*--------------------------------------------------------------------------*/
static uint8_t Bin2Bcd(uint32_t dec)
{
    return (uint8_t) (((dec / 10U) << 4U) | (dec % 10U));
}

/*--------------------------------------------------------------------------*/
/* Convert BCD to decimal                                                   */
/*--------------------------------------------------------------------------*/
static uint32_t Bcd2Bin(uint8_t bcd)
{
    uint32_t bcd32 = (uint32_t) bcd;

    return (((bcd32 >> 4U) & 0x0FU) * 10U) + (bcd32 & 0x0FU);
}

/*--------------------------------------------------------------------------*/
/* LPI2C port transmit                                                      */
/*--------------------------------------------------------------------------*/
static status_t RX8130_LPI2C_Send(const RX8130_Type *dev,
    uint32_t subAddress, uint8_t *txBuff, size_t txBuffSize)
{
    lpi2c_master_transfer_t xfer = {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Write,
        .subaddress     = subAddress,
        .subaddressSize = 1U,
        .data           = txBuff,
        .dataSize       = txBuffSize,
    };

    return LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
}

/*--------------------------------------------------------------------------*/
/* LPI2C port receive                                                       */
/*--------------------------------------------------------------------------*/
static status_t RX8130_LPI2C_Receive(const RX8130_Type *dev,
    uint32_t subAddress, uint8_t *rxBuff, size_t rxBuffSize)
{
    lpi2c_master_transfer_t xfer = {
        .flags          = kLPI2C_TransferDefaultFlag,
        .slaveAddress   = dev->devAddr,
        .direction      = kLPI2C_Read,
        .subaddress     = subAddress,
        .subaddressSize = 1U,
        .data           = rxBuff,
        .dataSize       = rxBuffSize,
    };

    return LPI2C_MasterTransferBlocking(dev->i2cBase, &xfer);
}
