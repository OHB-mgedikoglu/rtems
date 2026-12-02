/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This header file provides the getentropy() wrapper of the validation
 *   test suites.
 */

/*
 * Copyright (C) 2025, 2026 embedded brains GmbH & Co. KG
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _TX_GETENTROPY_H
#define _TX_GETENTROPY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup RTEMSTestSuitesValidation
 *
 * @{
 */

/**
 * @brief Gets the count of getentropy() calls.
 *
 * A test program which uses the wrapper links with --wrap=getentropy.
 *
 * @return Returns the count of getentropy() calls since the program start.
 */
uint32_t GetGetentropyCalls( void );

/**
 * @brief Sets the status which the next getentropy() call returns.
 *
 * @param status is the status which the next getentropy() call returns.  If
 *   the status is zero, the call returns the status of the getentropy()
 *   implementation.
 */
void SetGetentropyStatus( int status );

/**
 * @brief Sets the data which the following getentropy() calls return.
 *
 * Each getentropy() call copies the next bytes of the data into the memory
 * area of the call.  A call after the end of the data returns the data of the
 * getentropy() implementation.
 *
 * @param data is the begin address of the data.
 *
 * @param size is the size in bytes of the data.
 */
void SetGetentropyData( const void *data, size_t size );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TX_GETENTROPY_H */
