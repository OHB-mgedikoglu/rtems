/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSImplDoxygen
 *
 * @brief This header file provides the main page of the generated
 *   documentation.
 */

/*
 * Copyright (C) 2021, 2026 embedded brains GmbH & Co. KG
 * Copyright (C) 1989, 2014 On-Line Applications Research Corporation (OAR)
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
 * @mainpage
 *
 * <div class="rtems-hero">
 * <div class="rtems-hero-text">
 * <span class="rtems-lead">RTEMS is a real-time operating system for embedded
 * systems with one processor or many.</span>
 * <span class="rtems-scope">@rtemsscope @rtemspackage</span>
 * <ul class="rtems-facts">
 * <li>The application and RTEMS link into one executable and run in one
 * address space.  The application calls RTEMS directly, without a system
 * call.</li>
 * <li>Applications use the @ref RTEMSAPIClassic, POSIX threads, C11 threads
 * and C++ threads.</li>
 * <li>On SMP systems, @ref RTEMSAPIClassicScheduler "clustered scheduling"
 * and the locking protocols @ref RTEMSScoreMRSP "MrsP" and
 * @ref RTEMSGlossaryOMIP "OMIP" bound the blocking times.</li>
 * <li>The
 * <a href="https://gitlab.rtems.org/rtems/rtos/rtems/-/blob/main/LICENSE.md">licenses</a>
 * of RTEMS do not reach the application code.</li>
 * </ul>
 * </div>
 * <div class="rtems-hero-figure">
 * @image html sdd-static-architecture.svg "Layers of RTEMS"
 * </div>
 * </div>
 *
 * @section RTEMSMainTasks Start with a task
 *
 * <div class="rtems-cards rtems-cards-3">
 * @if RTEMS_EXAMPLES
 * <div class="rtems-card">
 * <b>@ref Examples "Examples"</b>
 * <span class="rtems-card-text">Build a minimal application in C or C++ and
 * record events with the trace example.</span>
 * </div>
 * @endif
 * <div class="rtems-card">
 * <b>@ref RTEMSApplConfig "Configure the application"</b>
 * <span class="rtems-card-text">Select the managers, the limits and the
 * drivers which the executable contains.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicTasks "Create and run tasks"</b>
 * <span class="rtems-card-text">Create tasks, set their priorities and modes,
 * and delete them.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicSem "Protect shared data"</b>
 * <span class="rtems-card-text">Use mutexes and semaphores with priority
 * inheritance, priority ceiling or MrsP.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicMessage "Pass messages"</b>
 * <span class="rtems-card-text">Send messages from one task to another and
 * wait for them.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicIntr "Handle interrupts"</b>
 * <span class="rtems-card-text">Install interrupt handlers and route
 * interrupts to processors.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicClock "Keep time"</b>
 * <span class="rtems-card-text">Read the clock, wait for a time interval and
 * run periodic jobs with timers and rate monotonic periods.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicScheduler "Use several processors"</b>
 * <span class="rtems-card-text">Assign processors to schedulers and set the
 * processor affinity of a task.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@ref RTEMSAPIClassicFatal "Handle fatal errors"</b>
 * <span class="rtems-card-text">Find out why the system terminated and how
 * the application can react to it.</span>
 * </div>
 * </div>
 *
 * To look up a function, use the search box at the top or the
 * @ref RTEMSAPI "API overview".  The @ref RTEMSGlossary "glossary" defines the
 * terms of this documentation.  The page @subpage RTEMSFeatures lists the
 * features of RTEMS and of its ecosystem.
 *
 * @section RTEMSSDDIntroduction @sddclause{1} Introduction
 *
 * This documentation is the software design document (SDD) of RTEMS.  An
 * application developer has to know how RTEMS works to use it correctly, and
 * a maintainer has to know the design to change it.  The SDD describes the
 * architecture, the behaviour and the components of RTEMS for both of them.
 * Its objective is a design description which matches the code, so that a
 * reviewer can check the design against the requirements.  Doxygen generates
 * the SDD from the sources, so the design description changes together with
 * the code.
 *
 * Each software component is a group of the
 * <a href="topics.html">topic list</a>.
 *
 * <div class="rtems-cards rtems-cards-5">
 * <div class="rtems-card">
 * <b>@subpage RTEMSSDDReferences</b>
 * <span class="rtems-card-text">The documents which this design applies and
 * refers to.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@subpage RTEMSGlossary</b>
 * <span class="rtems-card-text">The terms and abbreviations of this
 * documentation.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@subpage RTEMSSDDOverview</b>
 * <span class="rtems-card-text">The layers, the system states, the thread
 * states and the memory budget.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@subpage RTEMSSDDDesign</b>
 * <span class="rtems-card-text">The mechanisms for the computational model,
 * the error handling and the design of the components.</span>
 * </div>
 * <div class="rtems-card">
 * <b>@subpage RTEMSSDDTraceability</b>
 * <span class="rtems-card-text">The trace from the requirements to the
 * components which implement them.</span>
 * </div>
 * </div>
 */

/**
 * @page RTEMSFeatures Features
 *
 * @tableofcontents
 *
 * This page lists the features of RTEMS and of its ecosystem in every build.
 * The <a href="topics.html">topic list</a> shows the components which this
 * documentation covers.
 *
 * Most of RTEMS is under the BSD 2-Clause license.  Some code is under the
 * modified GPL 2.0 or later license with an exception for static linking.
 * Neither license reaches the application code.  The
 * [license file](https://gitlab.rtems.org/rtems/rtos/rtems/-/blob/main/LICENSE.md)
 * names the license of each file.
 *
 * @section RTEMSFeaturesAPI Application Programming Interfaces
 *
 * | Interface | Content |
 * | --------- | ------- |
 * | @ref RTEMSAPIClassic | The directives of the RTEMS managers, such as the task, semaphore and message managers. |
 * | [POSIX](@rtemsdocs/posix-users/index.html) | Threads, mutexes, condition variables, semaphores, message queues, timers and signals. |
 * | C11 and C++11 threads | The thread support of [C](https://en.cppreference.com/w/c/thread) and of [C++](https://en.cppreference.com/w/cpp/thread). |
 * | [Self-contained objects](@rtemsdocs/c-user/self_contained_objects.html) | Mutexes, condition variables, semaphores and futexes in the storage of the application, without a configuration limit. |
 * | Newlib | The C library. |
 *
 * @section RTEMSFeaturesSync Synchronization and Communication
 *
 * | Feature | Content |
 * | ------- | ------- |
 * | [Mutexes](@ref RTEMSScoreMutex) | Mutual exclusion with or without a locking protocol. |
 * | [Semaphores](@ref RTEMSAPIClassicSem) | Counting semaphores and binary semaphores. |
 * | [Events](@ref RTEMSAPIClassicEvent) | A set of event flags for each task. |
 * | [Message queues](@ref RTEMSAPIClassicMessage) | Messages of a bounded size in a queue of a bounded length. |
 * | [Barriers](@ref RTEMSAPIClassicBarrier) | A task waits until a number of tasks arrived at the barrier. |
 * | [Signals](@ref RTEMSAPIClassicSignal) | Asynchronous signals which a task processes in its signal routine. |
 * | [Futex](@ref RTEMSScoreFutex) | The fast user-space mutex of the OpenMP barriers. |
 *
 * The mutexes provide these locking protocols:
 *
 * | Locking protocol | Content |
 * | ---------------- | ------- |
 * | [Priority inheritance](@ref RTEMSGlossaryPriorityInheritance) | The owner inherits the priority of each waiting task, also through nested mutexes. |
 * | [Priority ceiling](@ref RTEMSScoreMutex) | The owner runs at the ceiling priority of the mutex. |
 * | [OMIP](@ref RTEMSGlossaryOMIP) | The O(m) independence-preserving protocol for clustered scheduling.  SMP only. |
 * | [MrsP](@ref RTEMSScoreMRSP) | The multiprocessor resource sharing protocol.  SMP only. |
 *
 * @section RTEMSFeaturesScheduling Scheduling and Time
 *
 * The application selects the schedulers at link time.
 *
 * | Feature | Content |
 * | ------- | ------- |
 * | [Fixed-priority scheduler](@ref RTEMSScoreSchedulerPriority) | The default scheduler of uniprocessor configurations. |
 * | EDF scheduler | Job-level fixed priorities.  The default scheduler of SMP configurations, with one-to-one and one-to-all processor affinities. |
 * | [Constant bandwidth server](@rtemsdocs/c-user/constant_bandwidth_server.html) | A budget of processor time for each server.  Experimental. |
 * | [Clustered scheduling](@rtemsdocs/c-user/symmetric_multiprocessing_services.html) | Each cluster of processors has a scheduler of its own.  SMP only. |
 * | Strong APA scheduler | A proof of concept of arbitrary processor affinities.  SMP only. |
 * | [Watchdogs](@ref RTEMSScoreWatchdog) | The timers and the timeouts of each processor. |
 * | [Timecounters](@ref RTEMSScoreTimecounter) | Lock-free timestamps from FreeBSD. |
 * | [Rate monotonic periods](@ref RTEMSAPIClassicRatemon) | Periodic jobs with the statistics of their deadlines. |
 *
 * @section RTEMSFeaturesSystem System Services
 *
 * | Feature | Content |
 * | ------- | ------- |
 * | [Application configuration](@ref RTEMSApplConfig) | The application selects the components and the limits at link time. |
 * | [System initialization](@ref RTEMSAPISystemInit) | Initialization handlers in a linker set, in the order of their keys. |
 * | [Interrupt management](@ref RTEMSAPIClassicIntr) | Interrupt handlers, interrupt vectors and the processor affinity of interrupts. |
 * | [Thread-local storage](@ref RTEMSScoreTLS) | The thread-local storage of C11 and C++11. |
 * | [Fine-grained locking](@ref RTEMSScoreSMPLock) | RTEMS protects each object with a lock of its own.  SMP only. |
 * | [First-fit heap](@ref RTEMSScoreHeapFirstFit) | The default allocator of the RTEMS Workspace. |
 * | [Red-black tree heap](@ref RTEMSScoreRBHeap) | The allocator of the C Program Heap.  The RTEMS Workspace may use it. |
 *
 * @section RTEMSFeaturesDrivers File Systems and Device Drivers
 *
 * | Feature | Content |
 * | ------- | ------- |
 * | [IMFS](@rtemsdocs/filesystem/in-memory.html) | The in-memory file system. |
 * | FAT, RFS | File systems on block devices. |
 * | JFFS2 | A file system on NOR flash. |
 * | NFSv2 | The client of the network file system. |
 * | Termios | The terminal interface of serial devices. |
 * | I2C, SPI, framebuffer | Drivers with the user-space API of Linux. |
 *
 * @section RTEMSFeaturesEcosystem In the RTEMS Ecosystem
 *
 * These projects build on RTEMS.  They are not part of this documentation.
 *
 * | Project | Content |
 * | ------- | ------- |
 * | [libbsd](https://gitlab.rtems.org/rtems/pkg/rtems-libbsd) | FreeBSD components for RTEMS: the network stack, USB, SD/MMC, the Universal Memory Allocator and Epoch Based Reclamation.  It follows FreeBSD. |
 * | lwIP, legacy network stack | Network stacks besides the one of libbsd. |
 * | [YAFFS2](https://gitlab.rtems.org/sebhub/rtems-yaffs2) | A file system on NAND flash.  GPL or a commercial license. |
 * | [RTEMS Source Builder](@rtemsdocs/user/rsb/index.html) | Builds the tools for C, C++, OpenMP, Ada and Fortran. |
 * | [OpenMP](https://www.openmp.org/) | A parallel programming model. |
 * | Erlang, Python, MicroPython | Further programming languages. |
 */
