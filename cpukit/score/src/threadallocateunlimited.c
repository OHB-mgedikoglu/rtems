/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreThread
 *
 * @brief This source file contains the implementation of
 *   _Thread_Allocate_unlimited().
 */

/*
 * Copyright (C) 2019, 2026 embedded brains GmbH & Co. KG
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

#include <rtems/score/thread.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/wkspace.h>

/*
 * Each thread object needs one thread queue heads.  A shrink of the object
 * information leaves the thread queue heads of the freed objects on the free
 * chain.  Returns the number of free thread queue heads, at most the limit.
 */
static size_t _Thread_Count_free_heads(
  const Thread_Information *information,
  size_t                    limit
)
{
  const Chain_Node *node;
  const Chain_Node *tail;
  size_t            count;

  node = _Chain_Immutable_first( &information->Thread_queue_heads.Free.Free );
  tail = _Chain_Immutable_tail( &information->Thread_queue_heads.Free.Free );
  count = 0;

  while ( node != tail && count < limit ) {
    ++count;
    node = _Chain_Immutable_next( node );
  }

  return count;
}

static void _Thread_Extend_information( Objects_Information *base )
{
  Thread_Information *information;
  size_t              extend_count;
  size_t              new_count;
  char               *new_heads;
  Objects_Maximum     block;
  size_t              i;

  information = (Thread_Information *) base;
  extend_count = _Objects_Extend_size( &information->Objects );
  new_count = extend_count -
              _Thread_Count_free_heads( information, extend_count );
  new_heads = NULL;

  /*
   * Allocate the thread queue heads before the objects, so that a failed
   * allocation leaves the object information unchanged.
   */
  if ( new_count > 0 ) {
    new_heads = _Workspace_Allocate( new_count * _Thread_queue_Heads_size );

    if ( new_heads == NULL ) {
      return;
    }
  }

  block = _Objects_Extend_information( &information->Objects );

  if ( block == 0 ) {
    if ( new_heads != NULL ) {
      _Workspace_Free( new_heads );
    }

    return;
  }

  for ( i = 0; i < new_count; ++i ) {
    Chain_Node *node;

    node = (Chain_Node *) ( new_heads + i * _Thread_queue_Heads_size );
    _Chain_Initialize_node( node );
    _Chain_Append_unprotected(
      &information->Thread_queue_heads.Free.Free,
      node
    );
  }
}

Objects_Control *_Thread_Allocate_unlimited( Objects_Information *information )
{
  return _Objects_Allocate_with_extend(
    information,
    _Thread_Extend_information
  );
}
