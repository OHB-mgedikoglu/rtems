/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStringReqStrerror
 */

/*
 * Copyright (C) 2026 OHB System AG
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

#include <errno.h>
#include <limits.h>
#include <string.h>

#include <rtems/test.h>

/**
 * @defgroup CStringReqStrerror spec:/c/string/req/strerror
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of strerror().
 *
 * @{
 */

typedef enum {
  CStringReqStrerror_Pre_Errnum_Zero,
  CStringReqStrerror_Pre_Errnum_Listed,
  CStringReqStrerror_Pre_Errnum_Unknown,
  CStringReqStrerror_Pre_Errnum_NA
} CStringReqStrerror_Pre_Errnum;

typedef enum {
  CStringReqStrerror_Post_Result_Message,
  CStringReqStrerror_Post_Result_Success,
  CStringReqStrerror_Post_Result_Empty,
  CStringReqStrerror_Post_Result_NA
} CStringReqStrerror_Post_Result;

typedef enum {
  CStringReqStrerror_Post_Errno_Nop,
  CStringReqStrerror_Post_Errno_NA
} CStringReqStrerror_Post_Errno;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Errnum_NA : 1;
  uint8_t Post_Result : 2;
  uint8_t Post_Errno : 1;
} CStringReqStrerror_Entry;

/**
 * @brief Test context for spec:/c/string/req/strerror test case.
 */
typedef struct {
  /**
   * @brief This member specifies the `errnum` parameter value.
   */
  int errnum;

  /**
   * @brief This member specifies the kind of walk over error numbers of the
   *   test action.
   */
  int walk;

  /**
   * @brief This member contains the return value.
   */
  const char *retval;

  /**
   * @brief This member contains the message which the return value shall
   *   reference.
   */
  const char *expected;

  /**
   * @brief This member contains the value of errno after the strerror() call.
   */
  int errno_value;

  /**
   * @brief This member contains the value of errno before the test case.
   */
  int saved_errno;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 1 ];

    /**
     * @brief This member defines the representative index for the next action.
     */
    size_t rep;

    /**
     * @brief If this member is true, then the current run of the
     *   representatives should be skipped.
     */
    bool skip_rep;

    /**
     * @brief This member records the representatives which ran.
     */
    bool rep_ran[ 8 ];

    /**
     * @brief If this member is true, then the test action loop is executed.
     */
    bool in_action_loop;

    /**
     * @brief This member contains the next transition map index.
     */
    size_t index;

    /**
     * @brief This member contains the current transition map entry.
     */
    CStringReqStrerror_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStringReqStrerror_Context;

static CStringReqStrerror_Context CStringReqStrerror_Instance;

static const char *const CStringReqStrerror_PreDesc_Errnum[] = {
  "Zero",
  "Listed",
  "UnknownMin",
  "UnknownMinusOne",
  "UnknownGap",
  "UnknownAboveLargest",
  "UnknownMax",
  "NA"
};

static const char *const *const CStringReqStrerror_PreDesc[] = {
  CStringReqStrerror_PreDesc_Errnum,
  NULL
};

typedef enum {
  CStringReqStrerror_Pre_Errnum_Unknown_Min,
  CStringReqStrerror_Pre_Errnum_Unknown_MinusOne,
  CStringReqStrerror_Pre_Errnum_Unknown_Gap,
  CStringReqStrerror_Pre_Errnum_Unknown_AboveLargest,
  CStringReqStrerror_Pre_Errnum_Unknown_Max
} CStringReqStrerror_Pre_Errnum_Unknown_Rep;

static const uint8_t CStringReqStrerror_PreRepOffset_Errnum[] =
  { 0, 1, 2, 7, 8 };

static const uint8_t *const CStringReqStrerror_PreRepOffset[] = {
  CStringReqStrerror_PreRepOffset_Errnum
};

static size_t CStringReqStrerror_GetRepresentativeCountOf(
  const CStringReqStrerror_Context *ctx,
  size_t                            index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStringReqStrerror_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStringReqStrerror_GetRepresentative(
  const CStringReqStrerror_Context *ctx,
  size_t                            index
)
{
  size_t count;

  count = CStringReqStrerror_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStringReqStrerror_GetRepresentativeCount(
  const CStringReqStrerror_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStringReqStrerror_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStringReqStrerror_Pre_Errnum_Unknown_Rep
CStringReqStrerror_Pre_Errnum_Unknown_GetRepresentative(
  const CStringReqStrerror_Context *ctx
)
{
  return (
    CStringReqStrerror_Pre_Errnum_Unknown_Rep
  ) CStringReqStrerror_GetRepresentative( ctx, 0 );
}

static const uint8_t CStringReqStrerror_PreRepBase[] = { 0 };

static const uint8_t CStringReqStrerror_PreRepStates[] = { 3 };

static void CStringReqStrerror_ResetRepresentatives(
  CStringReqStrerror_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 8; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStringReqStrerror_MarkRepresentatives(
  CStringReqStrerror_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = CStringReqStrerror_PreRepBase[ i ] +
          CStringReqStrerror_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStringReqStrerror_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStringReqStrerror_CheckRepresentatives(
  const CStringReqStrerror_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStringReqStrerror_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStringReqStrerror_PreRepBase[ i ] ];

    for ( state = 0; state < CStringReqStrerror_PreRepStates[ i ]; ++state ) {
      size_t k;
      bool   any;

      any = false;

      for ( k = offsets[ state ]; k < offsets[ state + 1 ]; ++k ) {
        any = any || ran[ k ];
      }

      if ( any ) {
        for ( k = offsets[ state ]; k < offsets[ state + 1 ]; ++k ) {
          T_quiet_true(
            ran[ k ],
            "representative %s did not run",
            CStringReqStrerror_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef CStringReqStrerror_Context Context;

typedef struct {
  int         number;
  const char *message;
} TableEntry;

enum { WALK_NONE, WALK_LISTED, WALK_UNLISTED };

static const TableEntry Table[] = {
#if defined( EPERM ) && ( !defined( EACCES ) || ( EPERM != EACCES ) )
  { EPERM, "Not owner" },
#endif
#ifdef ENOENT
  { ENOENT, "No such file or directory" },
#endif
#ifdef ESRCH
  { ESRCH, "No such process" },
#endif
#ifdef EINTR
  { EINTR, "Interrupted system call" },
#endif
#ifdef EIO
  { EIO, "I/O error" },
#endif
#if defined( ENXIO ) && ( !defined( ENODEV ) || ( ENXIO != ENODEV ) )
  { ENXIO, "No such device or address" },
#endif
#ifdef E2BIG
  { E2BIG, "Arg list too long" },
#endif
#ifdef ENOEXEC
  { ENOEXEC, "Exec format error" },
#endif
#ifdef EALREADY
  { EALREADY, "Socket already connected" },
#endif
#ifdef EBADF
  { EBADF, "Bad file number" },
#endif
#ifdef ECHILD
  { ECHILD, "No children" },
#endif
#ifdef EDESTADDRREQ
  { EDESTADDRREQ, "Destination address required" },
#endif
#ifdef EAGAIN
  { EAGAIN, "No more processes" },
#endif
#ifdef ENOMEM
  { ENOMEM, "Not enough space" },
#endif
#ifdef EACCES
  { EACCES, "Permission denied" },
#endif
#ifdef EFAULT
  { EFAULT, "Bad address" },
#endif
#ifdef ENOTBLK
  { ENOTBLK, "Block device required" },
#endif
#ifdef EBUSY
  { EBUSY, "Device or resource busy" },
#endif
#ifdef EEXIST
  { EEXIST, "File exists" },
#endif
#ifdef EXDEV
  { EXDEV, "Cross-device link" },
#endif
#ifdef ENODEV
  { ENODEV, "No such device" },
#endif
#ifdef ENOTDIR
  { ENOTDIR, "Not a directory" },
#endif
#ifdef EHOSTDOWN
  { EHOSTDOWN, "Host is down" },
#endif
#ifdef EINPROGRESS
  { EINPROGRESS, "Connection already in progress" },
#endif
#ifdef EISDIR
  { EISDIR, "Is a directory" },
#endif
#ifdef EINVAL
  { EINVAL, "Invalid argument" },
#endif
#ifdef ENETDOWN
  { ENETDOWN, "Network interface is not configured" },
#endif
#ifdef ENETRESET
  { ENETRESET, "Connection aborted by network" },
#endif
#ifdef ENFILE
  { ENFILE, "Too many open files in system" },
#endif
#ifdef EMFILE
  { EMFILE, "File descriptor value too large" },
#endif
#ifdef ENOTTY
  { ENOTTY, "Not a character device" },
#endif
#ifdef ETXTBSY
  { ETXTBSY, "Text file busy" },
#endif
#ifdef EFBIG
  { EFBIG, "File too large" },
#endif
#ifdef EHOSTUNREACH
  { EHOSTUNREACH, "Host is unreachable" },
#endif
#ifdef ENOSPC
  { ENOSPC, "No space left on device" },
#endif
#ifdef ENOTSUP
  { ENOTSUP, "Not supported" },
#endif
#ifdef ESPIPE
  { ESPIPE, "Illegal seek" },
#endif
#ifdef EROFS
  { EROFS, "Read-only file system" },
#endif
#ifdef EMLINK
  { EMLINK, "Too many links" },
#endif
#ifdef EPIPE
  { EPIPE, "Broken pipe" },
#endif
#ifdef EDOM
  { EDOM, "Mathematics argument out of domain of function" },
#endif
#ifdef ERANGE
  { ERANGE, "Result too large" },
#endif
#ifdef ENOMSG
  { ENOMSG, "No message of desired type" },
#endif
#ifdef EIDRM
  { EIDRM, "Identifier removed" },
#endif
#ifdef EILSEQ
  { EILSEQ, "Illegal byte sequence" },
#endif
#ifdef EDEADLK
  { EDEADLK, "Deadlock" },
#endif
#ifdef ENETUNREACH
  { ENETUNREACH, "Network is unreachable" },
#endif
#ifdef ENOLCK
  { ENOLCK, "No lock" },
#endif
#ifdef ENOSTR
  { ENOSTR, "Not a stream" },
#endif
#ifdef ETIME
  { ETIME, "Stream ioctl timeout" },
#endif
#ifdef ENOSR
  { ENOSR, "No stream resources" },
#endif
#ifdef ENONET
  { ENONET, "Machine is not on the network" },
#endif
#ifdef ENOPKG
  { ENOPKG, "No package" },
#endif
#ifdef EREMOTE
  { EREMOTE, "Resource is remote" },
#endif
#ifdef ENOLINK
  { ENOLINK, "Virtual circuit is gone" },
#endif
#ifdef EADV
  { EADV, "Advertise error" },
#endif
#ifdef ESRMNT
  { ESRMNT, "Srmount error" },
#endif
#ifdef ECOMM
  { ECOMM, "Communication error" },
#endif
#ifdef EPROTO
  { EPROTO, "Protocol error" },
#endif
#ifdef EPROTONOSUPPORT
  { EPROTONOSUPPORT, "Unknown protocol" },
#endif
#ifdef EMULTIHOP
  { EMULTIHOP, "Multihop attempted" },
#endif
#ifdef EBADMSG
  { EBADMSG, "Bad message" },
#endif
#ifdef ELIBACC
  { ELIBACC, "Cannot access a needed shared library" },
#endif
#ifdef ELIBBAD
  { ELIBBAD, "Accessing a corrupted shared library" },
#endif
#ifdef ELIBSCN
  { ELIBSCN, ".lib section in a.out corrupted" },
#endif
#ifdef ELIBMAX
  { ELIBMAX, "Attempting to link in more shared libraries than system limit" },
#endif
#ifdef ELIBEXEC
  { ELIBEXEC, "Cannot exec a shared library directly" },
#endif
#ifdef ENOSYS
  { ENOSYS, "Function not implemented" },
#endif
#ifdef ENMFILE
  { ENMFILE, "No more files" },
#endif
#ifdef ENOTEMPTY
  { ENOTEMPTY, "Directory not empty" },
#endif
#ifdef ENAMETOOLONG
  { ENAMETOOLONG, "File or path name too long" },
#endif
#ifdef ELOOP
  { ELOOP, "Too many symbolic links" },
#endif
#ifdef ENOBUFS
  { ENOBUFS, "No buffer space available" },
#endif
#ifdef ENODATA
  { ENODATA, "No data" },
#endif
#ifdef EAFNOSUPPORT
  { EAFNOSUPPORT, "Address family not supported by protocol family" },
#endif
#ifdef EPROTOTYPE
  { EPROTOTYPE, "Protocol wrong type for socket" },
#endif
#ifdef ENOTSOCK
  { ENOTSOCK, "Socket operation on non-socket" },
#endif
#ifdef ENOPROTOOPT
  { ENOPROTOOPT, "Protocol not available" },
#endif
#ifdef ESHUTDOWN
  { ESHUTDOWN, "Can't send after socket shutdown" },
#endif
#ifdef ECONNREFUSED
  { ECONNREFUSED, "Connection refused" },
#endif
#ifdef ECONNRESET
  { ECONNRESET, "Connection reset by peer" },
#endif
#ifdef EADDRINUSE
  { EADDRINUSE, "Address already in use" },
#endif
#ifdef EADDRNOTAVAIL
  { EADDRNOTAVAIL, "Address not available" },
#endif
#ifdef ECONNABORTED
  { ECONNABORTED, "Software caused connection abort" },
#endif
#if (                                                 \
  defined( EWOULDBLOCK ) &&                           \
  ( !defined( EAGAIN ) || ( EWOULDBLOCK != EAGAIN ) ) \
)
  { EWOULDBLOCK, "Operation would block" },
#endif
#ifdef ENOTCONN
  { ENOTCONN, "Socket is not connected" },
#endif
#ifdef ESOCKTNOSUPPORT
  { ESOCKTNOSUPPORT, "Socket type not supported" },
#endif
#ifdef EISCONN
  { EISCONN, "Socket is already connected" },
#endif
#ifdef ECANCELED
  { ECANCELED, "Operation canceled" },
#endif
#ifdef ENOTRECOVERABLE
  { ENOTRECOVERABLE, "State not recoverable" },
#endif
#ifdef EOWNERDEAD
  { EOWNERDEAD, "Previous owner died" },
#endif
#ifdef ESTRPIPE
  { ESTRPIPE, "Streams pipe error" },
#endif
#if defined( EOPNOTSUPP ) && \
  ( !defined( ENOTSUP ) || ( ENOTSUP != EOPNOTSUPP ) )
  { EOPNOTSUPP, "Operation not supported on socket" },
#endif
#ifdef EOVERFLOW
  { EOVERFLOW, "Value too large for defined data type" },
#endif
#ifdef EMSGSIZE
  { EMSGSIZE, "Message too long" },
#endif
#ifdef ETIMEDOUT
  { ETIMEDOUT, "Connection timed out" },
#endif
};

#define TABLE_SIZE ( sizeof( Table ) / sizeof( Table[ 0 ] ) )

static const char *GetMessage( int number )
{
  size_t i;

  for ( i = 0; i < TABLE_SIZE; ++i ) {
    if ( Table[ i ].number == number ) {
      return Table[ i ].message;
    }
  }

  return NULL;
}

static int GetLargestNumber( void )
{
  size_t i;
  int    largest;

  largest = 0;

  for ( i = 0; i < TABLE_SIZE; ++i ) {
    if ( Table[ i ].number > largest ) {
      largest = Table[ i ].number;
    }
  }

  return largest;
}

static int GetLastUnlisted( void )
{
  int number;

  for ( number = GetLargestNumber() - 1; number > 0; --number ) {
    if ( GetMessage( number ) == NULL ) {
      return number;
    }
  }

  return 0;
}

static void CheckCall( int number, const char *expected )
{
  const char *message;
  int         errno_value;

  errno = -1;
  message = strerror( number );
  errno_value = errno;
  T_eq_str( message, expected );
  T_eq_int( errno_value, -1 );
}

static void CheckWalk( Context *ctx )
{
  size_t i;
  int    number;
  int    largest;

  if ( ctx->walk == WALK_LISTED ) {
    for ( i = 0; i < TABLE_SIZE; ++i ) {
      CheckCall( Table[ i ].number, Table[ i ].message );
    }
  } else if ( ctx->walk == WALK_UNLISTED ) {
    largest = GetLargestNumber();

    for ( number = 1; number <= largest; ++number ) {
      if ( GetMessage( number ) == NULL ) {
        CheckCall( number, "" );
      }
    }
  }
}

static void CStringReqStrerror_Pre_Errnum_Prepare(
  CStringReqStrerror_Context   *ctx,
  CStringReqStrerror_Pre_Errnum state
)
{
  switch ( state ) {
    case CStringReqStrerror_Pre_Errnum_Zero: {
      /*
       * While the `errnum` parameter is zero.
       */
      ctx->walk = WALK_NONE;
      ctx->errnum = 0;
      ctx->expected = "Success";
      break;
    }

    case CStringReqStrerror_Pre_Errnum_Listed: {
      /*
       * While the `errnum` parameter is each error number which has an error
       * message.
       */
      ctx->walk = WALK_LISTED;
      ctx->errnum = Table[ TABLE_SIZE - 1 ].number;
      ctx->expected = Table[ TABLE_SIZE - 1 ].message;
      break;
    }

    case CStringReqStrerror_Pre_Errnum_Unknown: {
      /*
       * While the `errnum` parameter is not equal to zero, while the `errnum`
       * parameter is no error number which has an error message.
       */
      switch (
        CStringReqStrerror_Pre_Errnum_Unknown_GetRepresentative( ctx )
      ) {
        case CStringReqStrerror_Pre_Errnum_Unknown_Min: {
          ctx->walk = WALK_NONE;
          ctx->errnum = INT_MIN;
          ctx->expected = "";
          break;
        }

        case CStringReqStrerror_Pre_Errnum_Unknown_MinusOne: {
          ctx->walk = WALK_NONE;
          ctx->errnum = -1;
          ctx->expected = "";
          break;
        }

        case CStringReqStrerror_Pre_Errnum_Unknown_Gap: {
          ctx->walk = WALK_UNLISTED;
          ctx->errnum = GetLastUnlisted();
          ctx->expected = "";
          break;
        }

        case CStringReqStrerror_Pre_Errnum_Unknown_AboveLargest: {
          ctx->walk = WALK_NONE;
          ctx->errnum = GetLargestNumber() + 1;
          ctx->expected = "";
          break;
        }

        case CStringReqStrerror_Pre_Errnum_Unknown_Max: {
          ctx->walk = WALK_NONE;
          ctx->errnum = INT_MAX;
          ctx->expected = "";
          break;
        }
      }
      break;
    }

    case CStringReqStrerror_Pre_Errnum_NA:
      break;
  }
}

static void CStringReqStrerror_Post_Result_Check(
  CStringReqStrerror_Context    *ctx,
  CStringReqStrerror_Post_Result state
)
{
  switch ( state ) {
    case CStringReqStrerror_Post_Result_Message: {
      /*
       * The return value of strerror() shall be a pointer to the error message
       * of the error number specified by the `errnum` parameter.
       */
      T_eq_str( ctx->retval, ctx->expected );
      break;
    }

    case CStringReqStrerror_Post_Result_Success: {
      /*
       * The return value of strerror() shall be a pointer to the string
       * `Success`.
       */
      T_eq_str( ctx->retval, "Success" );
      break;
    }

    case CStringReqStrerror_Post_Result_Empty: {
      /*
       * The return value of strerror() shall be a pointer to an empty string.
       */
      T_eq_str( ctx->retval, "" );
      break;
    }

    case CStringReqStrerror_Post_Result_NA:
      break;
  }
}

static void CStringReqStrerror_Post_Errno_Check(
  CStringReqStrerror_Context   *ctx,
  CStringReqStrerror_Post_Errno state
)
{
  switch ( state ) {
    case CStringReqStrerror_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, -1 );
      break;
    }

    case CStringReqStrerror_Post_Errno_NA:
      break;
  }
}

static void CStringReqStrerror_Setup( CStringReqStrerror_Context *ctx )
{
  ctx->saved_errno = errno;
}

static void CStringReqStrerror_Setup_Wrap( void *arg )
{
  CStringReqStrerror_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStringReqStrerror_Setup( ctx );
}

static void CStringReqStrerror_Prepare( CStringReqStrerror_Context *ctx )
{
  ctx->errnum = 0;
  ctx->walk = WALK_NONE;
  ctx->retval = NULL;
  ctx->expected = NULL;
  ctx->errno_value = 0;
}

static void CStringReqStrerror_Action( CStringReqStrerror_Context *ctx )
{
  CheckWalk( ctx );
  errno = -1;
  ctx->retval = strerror( ctx->errnum );
  ctx->errno_value = errno;
}

static void CStringReqStrerror_Cleanup( CStringReqStrerror_Context *ctx )
{
  errno = ctx->saved_errno;
}

/* clang-format off */

static const CStringReqStrerror_Entry
CStringReqStrerror_Entries[] = {
  { 0, 0, CStringReqStrerror_Post_Result_Success,
    CStringReqStrerror_Post_Errno_Nop },
  { 0, 0, CStringReqStrerror_Post_Result_Message,
    CStringReqStrerror_Post_Errno_Nop },
  { 0, 0, CStringReqStrerror_Post_Result_Empty,
    CStringReqStrerror_Post_Errno_Nop }
};

static const uint8_t
CStringReqStrerror_Map[] = {
  0, 1, 2
};

/* clang-format on */

static size_t CStringReqStrerror_Scope( void *arg, char *buf, size_t n )
{
  CStringReqStrerror_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = CStringReqStrerror_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStringReqStrerror_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStringReqStrerror_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStringReqStrerror_Fixture = {
  .setup = CStringReqStrerror_Setup_Wrap,
  .stop = NULL,
  .teardown = NULL,
  .scope = CStringReqStrerror_Scope,
  .initial_context = &CStringReqStrerror_Instance
};

static inline CStringReqStrerror_Entry CStringReqStrerror_PopEntry(
  CStringReqStrerror_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStringReqStrerror_Entries[ CStringReqStrerror_Map[ index ] ];
}

static void CStringReqStrerror_TestVariant( CStringReqStrerror_Context *ctx )
{
  CStringReqStrerror_Pre_Errnum_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStringReqStrerror_Action( ctx );
  CStringReqStrerror_Post_Result_Check( ctx, ctx->Map.entry.Post_Result );
  CStringReqStrerror_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
}

/**
 * @fn void T_case_body_CStringReqStrerror( void )
 */
T_TEST_CASE_FIXTURE( CStringReqStrerror, &CStringReqStrerror_Fixture )
{
  CStringReqStrerror_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStringReqStrerror_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStringReqStrerror_Pre_Errnum_Zero;
    ctx->Map.pcs[ 0 ] < CStringReqStrerror_Pre_Errnum_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = CStringReqStrerror_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep < CStringReqStrerror_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      CStringReqStrerror_Prepare( ctx );
      CStringReqStrerror_TestVariant( ctx );
      CStringReqStrerror_Cleanup( ctx );

      CStringReqStrerror_MarkRepresentatives( ctx );
    }
  }

  CStringReqStrerror_CheckRepresentatives( ctx );
}

/** @} */
