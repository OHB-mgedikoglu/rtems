/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibValArc4randomGenerator
 */

/*
 * Copyright (C) 2026 embedded brains GmbH & Co. KG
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

#include <stdint.h>
#include <stdlib.h>

#include "tx-getentropy.h"

#include <rtems/test.h>

/**
 * @defgroup CStdlibValArc4randomGenerator \
 *   spec:/c/stdlib/val/arc4random-generator
 *
 * @ingroup TestsuitesValidationArc4random
 *
 * @brief Tests the state transitions of the arc4random generator with known
 *   seeds.
 *
 * The test case shall run before any other arc4random request of the test
 * program. The expected values come from a model of the generator which uses
 * an independent implementation of the ChaCha20 cipher.
 *
 * This test case performs the following actions:
 *
 * - Issue the first word request through a call of arc4random() with known
 *   seeds.
 *
 *   - Check that the generator took no seed before the request.
 *
 *   - Check that the generator took the first seed.
 *
 *   - Check that the output is the first output of the key stream buffer which
 *     the generator filled with the key and nonce of the first seed.
 *
 * - Issue a byte request through a call of arc4random_buf() which needs more
 *   bytes than available.
 *
 *   - Check that the output continues with the next key stream buffer.
 *
 *   - Check that the generator took no seed.
 *
 * - Issue a byte request through a call of arc4random_buf() which leaves two
 *   available bytes.
 *
 *   - Check that the output continues in the key stream buffer.
 *
 * - Issue a word request through a call of arc4random() while two bytes are
 *   available.
 *
 *   - Check that the generator refilled the key stream buffer before the
 *     output.
 *
 * - Issue byte requests through calls of arc4random_buf() until one byte is
 *   left of the reseed count.
 *
 *   - Check that the output continues in the key stream.
 *
 *   - Check that the generator took no seed.
 *
 * - Issue a byte request for one byte through a call of arc4random_buf().
 *
 *   - Check that the generator took the second seed.
 *
 *   - Check that the output is the first output of the key stream buffer which
 *     the generator filled with the key and nonce derived from the second
 *     seed.
 *
 * @{
 */

/**
 * @brief Test context for spec:/c/stdlib/val/arc4random-generator test case.
 */
typedef struct {
  /**
   * @brief This member contains the count of getentropy() calls before the
   *   first request.
   */
  uint32_t calls;

  /**
   * @brief This member contains the output of a word request.
   */
  uint32_t word;

  /**
   * @brief This member contains the hash of the output of byte requests.
   */
  uint32_t hash;
} CStdlibValArc4randomGenerator_Context;

static CStdlibValArc4randomGenerator_Context
  CStdlibValArc4randomGenerator_Instance;

#define HASH_INIT 0x811c9dc5

#define REFILL_BYTE_SIZE 1080

#define LEAVE_TWO_SIZE 882

#define HASH_REFILL_BYTE 0x94e34879

#define HASH_LEAVE_TWO 0x29bd86b4

#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define COUNT_DOWN_BYTES 1071280
#define HASH_COUNT_DOWN  0x9a386531
#define BYTE_RESEED      0x79
#else
#define COUNT_DOWN_BYTES 1050794
#define HASH_COUNT_DOWN  0xe982fa16
#define BYTE_RESEED      0x57
#endif

static const unsigned char seeds[] = {
  1,
  2,
  3,
  4,
  5,
  6,
  7,
  8,
  9,
  10,
  11,
  12,
  13,
  14,
  15,
  16,
  17,
  18,
  19,
  20,
  21,
  22,
  23,
  24,
  25,
  26,
  27,
  28,
  29,
  30,
  31,
  32,
  33,
  34,
  35,
  36,
  37,
  38,
  39,
  40,
  101,
  102,
  103,
  104,
  105,
  106,
  107,
  108,
  109,
  110,
  111,
  112,
  113,
  114,
  115,
  116,
  117,
  118,
  119,
  120,
  121,
  122,
  123,
  124,
  125,
  126,
  127,
  128,
  129,
  130,
  131,
  132,
  133,
  134,
  135,
  136,
  137,
  138,
  139,
  140
};

static const unsigned char word_first[] = { 0xc1, 0x0f, 0x45, 0x9c };

static const unsigned char word_refill[] = { 0x20, 0xfe, 0x8b, 0x24 };

static unsigned char buffer[ 4096 ];

static uint32_t Hash( uint32_t hash, const unsigned char *data, size_t n )
{
  size_t i;

  for ( i = 0; i < n; ++i ) {
    hash = ( hash ^ data[ i ] ) * 0x01000193;
  }

  return hash;
}

static T_fixture CStdlibValArc4randomGenerator_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = NULL,
  .initial_context = &CStdlibValArc4randomGenerator_Instance
};

/**
 * @brief Issue the first word request through a call of arc4random() with
 *   known seeds.
 */
static void CStdlibValArc4randomGenerator_Action_0(
  CStdlibValArc4randomGenerator_Context *ctx
)
{
  SetGetentropyData( seeds, sizeof( seeds ) );
  ctx->calls = GetGetentropyCalls();
  ctx->word = arc4random();

  /*
   * Check that the generator took no seed before the request.
   */
  T_step_eq_u32( 0, ctx->calls, 0 );

  /*
   * Check that the generator took the first seed.
   */
  T_step_eq_u32( 1, GetGetentropyCalls(), 1 );

  /*
   * Check that the output is the first output of the key stream buffer which
   * the generator filled with the key and nonce of the first seed.
   */
  T_step_eq_mem( 2, &ctx->word, word_first, sizeof( word_first ) );
}

/**
 * @brief Issue a byte request through a call of arc4random_buf() which needs
 *   more bytes than available.
 */
static void CStdlibValArc4randomGenerator_Action_1(
  CStdlibValArc4randomGenerator_Context *ctx
)
{
  arc4random_buf( buffer, REFILL_BYTE_SIZE );
  ctx->hash = Hash( HASH_INIT, buffer, REFILL_BYTE_SIZE );

  /*
   * Check that the output continues with the next key stream buffer.
   */
  T_step_eq_u32( 3, ctx->hash, HASH_REFILL_BYTE );

  /*
   * Check that the generator took no seed.
   */
  T_step_eq_u32( 4, GetGetentropyCalls(), 1 );
}

/**
 * @brief Issue a byte request through a call of arc4random_buf() which leaves
 *   two available bytes.
 */
static void CStdlibValArc4randomGenerator_Action_2(
  CStdlibValArc4randomGenerator_Context *ctx
)
{
  arc4random_buf( buffer, LEAVE_TWO_SIZE );
  ctx->hash = Hash( HASH_INIT, buffer, LEAVE_TWO_SIZE );

  /*
   * Check that the output continues in the key stream buffer.
   */
  T_step_eq_u32( 5, ctx->hash, HASH_LEAVE_TWO );
}

/**
 * @brief Issue a word request through a call of arc4random() while two bytes
 *   are available.
 */
static void CStdlibValArc4randomGenerator_Action_3(
  CStdlibValArc4randomGenerator_Context *ctx
)
{
  ctx->word = arc4random();

  /*
   * Check that the generator refilled the key stream buffer before the output.
   */
  T_step_eq_mem( 6, &ctx->word, word_refill, sizeof( word_refill ) );
}

/**
 * @brief Issue byte requests through calls of arc4random_buf() until one byte
 *   is left of the reseed count.
 */
static void CStdlibValArc4randomGenerator_Action_4(
  CStdlibValArc4randomGenerator_Context *ctx
)
{
  size_t left;

  ctx->hash = HASH_INIT;
  left = COUNT_DOWN_BYTES;

  while ( left > 0 ) {
    size_t n;

    n = left < sizeof( buffer ) ? left : sizeof( buffer );
    arc4random_buf( buffer, n );
    ctx->hash = Hash( ctx->hash, buffer, n );
    left -= n;
  }

  /*
   * Check that the output continues in the key stream.
   */
  T_step_eq_u32( 7, ctx->hash, HASH_COUNT_DOWN );

  /*
   * Check that the generator took no seed.
   */
  T_step_eq_u32( 8, GetGetentropyCalls(), 1 );
}

/**
 * @brief Issue a byte request for one byte through a call of arc4random_buf().
 */
static void CStdlibValArc4randomGenerator_Action_5( void )
{
  arc4random_buf( buffer, 1 );

  /*
   * Check that the generator took the second seed.
   */
  T_step_eq_u32( 9, GetGetentropyCalls(), 2 );

  /*
   * Check that the output is the first output of the key stream buffer which
   * the generator filled with the key and nonce derived from the second seed.
   */
  T_step_eq_u8( 10, buffer[ 0 ], BYTE_RESEED );
}

/**
 * @fn void T_case_body_CStdlibValArc4randomGenerator( void )
 */
T_TEST_CASE_FIXTURE(
  CStdlibValArc4randomGenerator,
  &CStdlibValArc4randomGenerator_Fixture
)
{
  CStdlibValArc4randomGenerator_Context *ctx;

  ctx = T_fixture_context();

  T_plan( 11 );

  CStdlibValArc4randomGenerator_Action_0( ctx );
  CStdlibValArc4randomGenerator_Action_1( ctx );
  CStdlibValArc4randomGenerator_Action_2( ctx );
  CStdlibValArc4randomGenerator_Action_3( ctx );
  CStdlibValArc4randomGenerator_Action_4( ctx );
  CStdlibValArc4randomGenerator_Action_5();
}

/** @} */
