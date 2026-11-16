// * SPDX-License-Identifier: BSD-3-Clause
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


#ifndef CLK_TIME_H
#define CLK_TIME_H

/*!
 * @addtogroup clk_time
 * @{
 * @file
 * @brief
 *
 * Implementation of API and helper for uint64_t seconds to RTC and vice versa
 */

/*!
 * @file
 * @brief Header file containing CRC functions.
 */

/* Includes */

#include <stdbool.h>
#include <stdint.h>

/*! Internal representation of time and calendar */
struct clocktime {
	uint32_t	year;			/*!< year (4 digit year) */
	uint32_t	mon;			/*!< month (1 - 12) */
	uint32_t	day;			/*!< day (1 - 31) */
	uint32_t	hour;			/*!< hour (0 - 23) */
	uint32_t	min;			/*!< minute (0 - 59) */
	uint32_t	sec;			/*!< second (0 - 59) */
	uint32_t	dow;			/*!< day of week (0 - 6; 0 = Sunday) */
};

/* Functions */

#ifdef __cplusplus
extern "C"{
#endif

/*!
 * @name  functions
 * @{
 */

/*!
 * Convert posix seconds to clocktime
 *
 * @param[in]     secs     seconds since POSIX EPOCH
 * @param[out]    ct       pointer to clocktime struct
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 */
int32_t SecondsToClockTime(const uint64_t secs, struct clocktime *ct);

/*!
 * Convert clocktime to posix seconds
 *
 * @param[in]     ct       pointer to clocktime struct
 * @param[out]    seconds  seconds since POSIX EPOCH
 *
 * @return Returns the status (::SM_ERR_SUCCESS = success).
 *
 * Return errors (see @ref STATUS "SM error codes"):
 */
int32_t ClockTimeToSeconds(const struct clocktime *ct, uint64_t *seconds);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* CLK_TIME_H */

/** @} */
