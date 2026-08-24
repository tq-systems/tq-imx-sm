// SPDX-License-Identifier: BSD-3-Clause
/*
 * Time conversion code based on code from freebsd v15.1
 * source/sys/kern/subr_clock.c
 * Copyright (c) 1988 University of Utah.
 * Copyright (c) 1982, 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Copyright (c) 2026 TQ-Systems GmbH <oss@ew.tq-group.com>, D-82229 Seefeld, Germany.
 * Author: Markus Niebel
 */

/*!
 * @addtogroup clk_time
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper for uint64_t seconds to RTC and vice versa
 */


/* Includes */

#include "clk_time.h"
#include "sm.h"

/* Defines */

/* Traditional POSIX base year */
#define	POSIX_BASE_YEAR	1970
/* Some handy constants. */
#define SECDAY		(24 * 60 * 60)
#define SECYR		(SECDAY * 365)
#define	FEBRUARY	2

/* Types */

/* Local variables */

static const uint8_t rtc_months_days[] = {
	31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

/*
 * Optimization: using a precomputed count of days between POSIX_BASE_YEAR and
 * some recent year avoids lots of unnecessary loop iterations in conversion.
 * recent_base_days is the number of days before the start of recent_base_year.
 */
static const int recent_base_year = 2017;
static const int recent_base_days = 17167;

/* Local Functions */

/*
 * This inline avoids some unnecessary modulo operations
 * as compared with the usual macro:
 *   ( ((year % 4) == 0 &&
 *      (year % 100) != 0) ||
 *     ((year % 400) == 0) )
 * It is otherwise equivalent.
 */
static int IsLeapYear(int year)
{
	int rv = 0;

	if ((year & 3) == 0) {
		rv = 1;
		if ((year % 100) == 0) {
			rv = 0;
			if ((year % 400) == 0)
				rv = 1;
		}
	}
	return (rv);
}

static uint32_t DaysInYear(uint32_t year)
{
    return (IsLeapYear(year) ? 366 : 365);
}

static uint32_t DaysInMonth(uint32_t year, uint32_t month)
{
    return (rtc_months_days[month - 1] + ((month == FEBRUARY) ? IsLeapYear(year) : 0));
}

/* Day of week. Days are counted from 1/1/1970, which was a Thursday */
static uint32_t DayOfWeek(uint32_t days)
{
    return ((days + 4) % 7);
}

int32_t SecondsToClockTime(const uint64_t seconds, struct clocktime *ct)
{
    uint64_t i, year, days;
    uint64_t rsec;	/* remainder seconds */
    int32_t status = SM_ERR_SUCCESS;

    if (ct == NULL)
    {
        status = SM_ERR_INVALID_PARAMETERS;
    }

    if (status == SM_ERR_SUCCESS)
    {
        days = seconds / SECDAY;
        rsec = seconds % SECDAY;

        ct->dow = DayOfWeek(days);

        /* Subtract out whole years. */
        if (days >= recent_base_days)
        {
            year = recent_base_year;
            days -= recent_base_days;
        }
        else
        {
            year = POSIX_BASE_YEAR;
        }

        for (; days >= DaysInYear(year); year++)
        {
            days -= DaysInYear(year);
        }
        ct->year = year;

        /* Subtract out whole months, counting them in i. */
        for (i = 1; days >= DaysInMonth(year, i); i++)
        {
            days -= DaysInMonth(year, i);
        }
        ct->mon = i;

        /* Days are what is left over (+1) from all that. */
        ct->day = days + 1;

        /* Hours, minutes, seconds are easy */
        ct->hour = rsec / 3600;
        rsec = rsec % 3600;
        ct->min  = rsec / 60;
        rsec = rsec % 60;
        ct->sec  = rsec;

        printf("Date: %d %d %d\n", (int)ct->year, (int)ct->mon, (int)ct->day);
        printf("Time: %d %d %d\n", (int)ct->hour, (int)ct->min, (int)ct->sec);
    }

    return status;
}

int32_t ClockTimeToSeconds(const struct clocktime *ct, uint64_t *seconds)
{
    uint32_t i, year, days;
    int32_t status = SM_ERR_SUCCESS;

    if ((ct == NULL) || (seconds == NULL))
    {
        status = SM_ERR_INVALID_PARAMETERS;
    }

    if (status == SM_ERR_SUCCESS)
    {
        /* Sanity checks. */
        if (ct->mon < 1 || ct->mon > 12 ||
            ct->day < 1 || ct->day > DaysInMonth(ct->year, ct->mon) ||
            ct->hour > 23 || ct->min > 59 || ct->sec > 59 ||
            ct->year < POSIX_BASE_YEAR)
        {
            printf("ERR: Date: %d/%d/%d\n", (int)ct->year, (int)ct->mon, (int)ct->day);
            printf("ERR: Time: %d:%d:%d\n", (int)ct->hour, (int)ct->min, (int)ct->sec);
            status = SM_ERR_INVALID_PARAMETERS;
        }
    }

    if (status == SM_ERR_SUCCESS)
    {
        year = ct->year;
        /*
         * Compute days since start of time
         * First from years, then from months.
         * Optimisation: check if using the precomputed values if possible, to reduce
         * the iterations of the first loop. Otherwise start with POSIX_EPOCH
         */
        if (year >= recent_base_year)
        {
            i = recent_base_year;
            days = recent_base_days;
        }
        else
        {
            i = POSIX_BASE_YEAR;
            days = 0;
        }

        for (; i < year; i++)
        {
            days += DaysInYear(i);
        }

        /* Months */
        for (i = 1; i < ct->mon; i++)
        {
            days += DaysInMonth(year, i);
        }

        days += (ct->day - 1);

        *seconds = (((uint64_t)days * 24 + ct->hour) * 60 + ct->min) * 60 + ct->sec;
    }

    return status;
}
