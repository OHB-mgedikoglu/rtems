/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSImplDoxygen
 *
 * @brief This header file provides the page of the requirements to design components
 *   traceability of the software design document.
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

/**
 * @page RTEMSSDDTraceability @sddclause{6} Requirements to design components traceability
 *
 * The specification items in the directory `spec` of RTEMS hold the software
 * requirements, see [Specification items](@sdh/spec-items.html).  An
 * interface item generates the declaration of a design element, for example a
 * function or a type, together with its Doxygen comment.  The links between
 * the items relate a requirement to the design elements which implement it.
 *
 * A package build adds the traceability to this document.  It adds the
 * paragraph *Traceability* to each design element which a specification item
 * relates to.  The paragraph links the requirements and the validation tests
 * of the element in the documents of the package.  The paragraphs give the
 * backward traceability from the design elements to the requirements.
 * @rtemstraceability A build of RTEMS without a package shows this page
 * without the paragraphs.
 *
 * The specific measures for critical software are part of the software
 * development plan and the software product assurance plan of a package.
 */
