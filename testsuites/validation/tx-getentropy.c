/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the getentropy()
 *   wrapper of the validation test suites.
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stddef.h>
#include <string.h>

#include "tx-getentropy.h"

static uint32_t getentropy_calls;

static int getentropy_status;

static const unsigned char *getentropy_data;

static size_t getentropy_size;

int __real_getentropy( void *ptr, size_t n );

int __wrap_getentropy( void *ptr, size_t n );

int __wrap_getentropy( void *ptr, size_t n )
{
  int status;

  ++getentropy_calls;
  status = getentropy_status;

  if ( status != 0 ) {
    getentropy_status = 0;
    return status;
  }

  if ( getentropy_data != NULL && n <= getentropy_size ) {
    memcpy( ptr, getentropy_data, n );
    getentropy_data += n;
    getentropy_size -= n;
    return 0;
  }

  return __real_getentropy( ptr, n );
}

uint32_t GetGetentropyCalls( void )
{
  return getentropy_calls;
}

void SetGetentropyStatus( int status )
{
  getentropy_status = status;
}

void SetGetentropyData( const void *data, size_t size )
{
  getentropy_data = data;
  getentropy_size = size;
}
