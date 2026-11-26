/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSImplDoxygen
 *
 * @brief This header file provides the page of the software design of the software
 *   design document.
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
 * @page RTEMSSDDDesign @sddclause{5} Software design
 *
 * @section RTEMSSDDDesignGeneral @sddclause{5.1} General
 *
 * A software component of RTEMS is a Doxygen group.  The
 * <a href="topics.html">topic list</a> shows the groups in their hierarchy.
 * A group description states the purpose of the component, its members and
 * its subgroups.  The include lists of the header files show the
 * dependencies between the components.
 *
 * The software requirements of RTEMS state no in-flight modification.  An
 * update of the software replaces the complete executable, which contains the
 * application and RTEMS.
 *
 * @section RTEMSSDDOverallArchitecture @sddclause{5.2} Overall architecture
 *
 * @ref RTEMSSDDStaticArchitecture describes the static architecture.
 * @ref RTEMSSDDBehaviour describes the behaviour with the thread states and
 * the thread dispatch.  The static, dynamic and behavioural views follow the
 * design method of @ref RTEMSSDDDesignStandards.
 *
 * @subsection RTEMSSDDComputationalModel Mechanisms for the computational model of the application
 *
 * | Element | Design | Groups |
 * | ------- | ------ | ------ |
 * | Types of Components | [Tasks](@rtemsdocs/c-user/task/index.html), periodic with the [rate-monotonic manager](@rtemsdocs/c-user/rate-monotonic/index.html) or sporadic.  Interrupt service routines.  Timer service routines.  Mutexes as protected resources.  One idle thread per processor. | @ref RTEMSAPIClassicTasks, @ref RTEMSAPIClassicRatemon, @ref RTEMSAPIClassicIntr, @ref RTEMSAPIClassicTimer |
 * | Scheduling Type | Multithreaded.  In SMP configurations, the threads of a scheduler instance execute in parallel on the processors of its cluster. | @ref RTEMSScoreThread, @ref RTEMSScoreScheduler |
 * | Scheduling Model | Preemptive with optional timeslicing, see [Scheduling Concepts](@rtemsdocs/c-user/scheduling-concepts/index.html). | @ref RTEMSScoreScheduler |
 * | Analytical Model | RTEMS performs no schedulability analysis.  The rate-monotonic manager reports an expired period and counts the missed periods. | @ref RTEMSAPIClassicRatemon |
 * | Tasks and Priorities | The application creates its tasks and assigns their [priorities](@rtemsdocs/c-user/task/background.html#taskpriority).  The idle threads have the lowest priority of their scheduler instance. | @ref RTEMSAPIClassicTasks, @ref RTEMSApplConfig |
 * | Communication and Synchronization | See [Communication and Synchronization](@rtemsdocs/c-user/key_concepts.html#communication-and-synchronization).  A mutex uses one of the locking protocols of @ref RTEMSSDDDynamicArchitecture. | @ref RTEMSAPIClassicEvent, @ref RTEMSAPIClassicMessage, @ref RTEMSAPIClassicSignal, @ref RTEMSAPIClassicSem, @ref RTEMSAPIClassicBarrier |
 * | Distribution | The build option `RTEMS_MULTIPROCESSING` enables the [multiprocessing support](@rtemsdocs/c-user/multiprocessing/index.html).  The option is disabled by default. | MPCI handler |
 * | Time Management | See [Time](@rtemsdocs/c-user/key_concepts.html#time) and [Timer and Timeouts](@rtemsdocs/c-user/key_concepts.html#timer-and-timeouts). | @ref RTEMSScoreWatchdog, @ref RTEMSScoreTimecounter, @ref RTEMSAPIClassicClock |
 * | Asynchronous Transfer of Control | The [signal manager](@rtemsdocs/c-user/signal/index.html) invokes the asynchronous signal routine of a task.  The restart of a task starts it again at its entry point. | @ref RTEMSAPIClassicSignal, @ref RTEMSAPIClassicTasks |
 *
 * @subsection RTEMSSDDErrorHandling Error handling and fault tolerance
 *
 * A directive which detects an error returns a status code (@ref
 * RTEMSAPIClassicStatus).  An error which no directive can return ends the
 * system with a fatal error.  The internal error handler (@ref
 * RTEMSScoreIntErr) carries out the
 * [system termination procedure](@rtemsdocs/c-user/fatal-error/background.html#terminate).
 * The section
 * [Fatal Sources](@rtemsdocs/c-user/fatal-error/background.html#fatalerrorsources)
 * lists the sources of fatal errors.
 *
 * The application and RTEMS share one address space without memory
 * protection.  So the executable is one fault containment region.  The fatal
 * extensions are the place where the application adds its fault handling,
 * for example a reset into a safe mode.
 *
 * @section RTEMSSDDComponentsGeneral @sddclause{5.3} Software components design, general
 *
 * The <a href="topics.html">topic list</a> identifies each component by its
 * group, and the group description states its purpose and relationships.
 *
 * Each component is existing software of the RTEMS project and is written
 * for reuse.  The groups below @ref RTEMSAPI give the functionality of RTEMS
 * from an external point of view.  @ref RTEMSSDDInterfacesContext lists the
 * external interfaces.  The RTEMS sources contain the reused components of
 * @ref RTEMSSDDDesignStandards.  A change of a reused component follows the
 * same process as a change of any other component.
 *
 * @section RTEMSSDDComponentsAspects @sddclause{5.4} Software components design, aspects of each component
 *
 * The documentation gives the aspects of a component in these places:
 *
 * | Aspect | Place |
 * | ------ | ----- |
 * | Component Identifier | The name of the group, for example `RTEMSScoreThread`. |
 * | Type | The group is a component of C code.  The group page lists the header and source files of the group. |
 * | Purpose | The brief description of the group. |
 * | Function | The detailed description of the group and the descriptions of its members. |
 * | Subordinates | The subgroups on the group page. |
 * | Dependencies | The paragraph *Constraints* of a directive states the constraints on its use. |
 * | Interfaces | The functions, macros and types of the group with their parameters and return values. |
 * | Resources | The application configuration options (@ref RTEMSApplConfig) state the objects, the memory and the stacks which the components need. |
 * | References | The documents of @ref RTEMSSDDReferences and the traceability of @ref RTEMSSDDTraceability. |
 * | Data | The data structures and the variables of the group. |
 *
 * @section RTEMSSDDInternalInterfaces @sddclause{5.5} Internal interface design
 *
 * The functions and data structures of the groups below @ref RTEMSImpl and
 * @ref RTEMSScore form the internal interfaces.  The page of each group lists
 * them with their parameters and return values and is the interface map of
 * the group.
 */
