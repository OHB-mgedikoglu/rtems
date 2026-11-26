/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSImplDoxygen
 *
 * @brief This header file provides the page of the software design overview
 *   of the software design document.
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
 * @page RTEMSSDDOverview @sddclause{4} Software design overview
 *
 * RTEMS is a real-time operating system for applications in a single address
 * space.  The application and RTEMS link into one executable.  No memory
 * protection separates the application from RTEMS, and the application calls
 * RTEMS functions directly.  The build option `RTEMS_SMP` enables the support
 * for symmetric multiprocessing (SMP).  The section
 * [RTEMS Internal Architecture](@rtemsdocs/c-user/overview.html#rtems-internal-architecture)
 * of the RTEMS Classic API Guide introduces the concepts of this page.
 *
 * @section RTEMSSDDStaticArchitecture @sddclause{4.1} Software static architecture
 *
 * The software components of RTEMS form layers.  A component uses the
 * components of its own layer and of the layers below it.
 *
 * @image html sdd-static-architecture.svg "Layers of RTEMS"
 *
 * | Layer | Content | Groups |
 * | ----- | ------- | ------ |
 * | Application | The tasks of the application, the application configuration and the fatal extension which ends the system. | outside of RTEMS |
 * | API Layer | The Classic API, the POSIX API and the C library support provide the directives to the application.  The application configuration information provides the configured values to RTEMS and to the application. | @ref RTEMSAPI, @ref RTEMSImplClassic, @ref RTEMSImplPOSIX, @ref RTEMSImplApplConfig |
 * | Super Core | The handlers implement the services which every API uses. | @ref RTEMSScore |
 * | CPU Port and BSP | The CPU port implements the context switch, the interrupt entry and exit and the atomic operations of one processor architecture.  The board support package (BSP) starts the system and provides the interrupt controller support, the clock driver and the console driver of one board.  The CPU port and the BSP use each other. | @ref RTEMSScoreCPU, @ref RTEMSBSPs |
 * | Hardware | The processors, the memory, the interrupt controller, the timer and the UART. | outside of RTEMS |
 *
 * The application configuration options select the components which the
 * executable contains.  The linker adds a component to the executable only
 * if the application configuration information or an application function
 * refers to it.
 *
 * @subsection RTEMSSDDSystemStates System states
 *
 * The system state handler (@ref RTEMSScoreSysState) holds the state of the
 * system.  The termination of the system does not change the state.
 *
 * | System state | Entered when |
 * | ------------ | ------------ |
 * | ::SYSTEM_STATE_BEFORE_INITIALIZATION | The BSP calls boot_card() with interrupts disabled. |
 * | ::SYSTEM_STATE_BEFORE_MULTITASKING | The system initialization creates the idle threads. |
 * | ::SYSTEM_STATE_UP | rtems_initialize_executive() completed the system initialization and starts the multitasking. |
 *
 * In SMP configurations, each processor has a state of its own in its
 * per-CPU control (@ref RTEMSScorePerCPU).  Each task has a
 * [task mode](@rtemsdocs/c-user/task/background.html#task-mode).  RTEMS has
 * no other operating mode.
 *
 * @subsection RTEMSSDDConfigurationData Configuration data
 *
 * RTEMS holds no mission data.  The configuration data has two parts, and
 * both are fixed when the executable is linked.
 *
 * | Part | Definition | Evaluation |
 * | ---- | ---------- | ---------- |
 * | Build Configuration | The [build options](@rtemsdocs/user/bld/index.html) of the BSP, for example `RTEMS_SMP`, select the sources and set the constants of the RTEMS libraries. | The build system evaluates them when it builds the libraries. |
 * | Application Configuration | The application configuration options (@ref RTEMSApplConfig) set the limits of the objects, the stack sizes, the scheduler instances and the initial tasks. | `<rtems/confdefs.h>` evaluates them when the application compiles its configuration.  The result is the read-only application configuration information and statically allocated object control blocks. |
 *
 * @section RTEMSSDDDynamicArchitecture @sddclause{4.2} Software dynamic architecture
 *
 * RTEMS selects no computational model.  The application selects its
 * computational model, maps it onto the mechanisms of RTEMS and performs the
 * schedulability analysis.  RTEMS provides threads, scheduler instances,
 * interrupts and locking protocols.  @ref RTEMSSDDComputationalModel lists
 * these mechanisms.  The chapters
 * [Key Concepts](@rtemsdocs/c-user/key_concepts.html),
 * [Scheduling Concepts](@rtemsdocs/c-user/scheduling-concepts/index.html) and
 * [Symmetric Multiprocessing (SMP)](@rtemsdocs/c-user/symmetric_multiprocessing_services.html)
 * of the RTEMS Classic API Guide describe them.
 *
 * A Classic API task and a POSIX thread are both a thread of the thread
 * handler (@ref RTEMSScoreThread).  A scheduler instance allocates the
 * processors of its
 * [cluster](@rtemsdocs/c-user/symmetric_multiprocessing_services.html#clusteredscheduling)
 * to the threads (@ref RTEMSScoreScheduler).  The application configuration
 * defines the scheduler instances.  An application which configures no
 * scheduler gets one instance of the default scheduler:
 *
 * @if RTEMS_SMP
 * | Configuration | Default scheduler | Group |
 * | ------------- | ----------------- | ----- |
 * | Uniprocessor | [deterministic priority scheduler](@rtemsdocs/c-user/scheduling-concepts/uniprocessor-schedulers.html#deterministic-priority-scheduler) | @ref RTEMSScoreSchedulerPriority |
 * | SMP | [earliest deadline first SMP scheduler](@rtemsdocs/c-user/scheduling-concepts/smp-schedulers.html#earliest-deadline-first-smp-scheduler) | @ref RTEMSScoreSchedulerSMPEDF |
 * @else
 * | Configuration | Default scheduler | Group |
 * | ------------- | ----------------- | ----- |
 * | Uniprocessor | [deterministic priority scheduler](@rtemsdocs/c-user/scheduling-concepts/uniprocessor-schedulers.html#deterministic-priority-scheduler) | @ref RTEMSScoreSchedulerPriority |
 * @endif
 *
 * The interrupt service routines execute on the interrupt stack of the
 * processor (@ref RTEMSScoreISR).  A thread waits for a resource in a
 * [thread queue](@rtemsdocs/c-user/key_concepts.html#thread-queues)
 * (@ref RTEMSScoreThreadQueue).  The thread queue implements the
 * [locking protocols](@rtemsdocs/c-user/key_concepts.html#locking-protocols)
 * of the mutexes:
 *
 * | Protocol | Configuration | Group |
 * | -------- | ------------- | ----- |
 * | [Priority Inheritance](@rtemsdocs/c-user/key_concepts.html#priorityinheritance) | uniprocessor | @ref RTEMSScoreThreadQueue |
 * | [OMIP](@rtemsdocs/c-user/key_concepts.html#omip) | SMP | @ref RTEMSScoreThreadQueue |
 * | [Priority Ceiling](@rtemsdocs/c-user/key_concepts.html#priorityceiling) | uniprocessor and SMP | @ref RTEMSScoreMutex |
 * | [MrsP](@rtemsdocs/c-user/key_concepts.html#mrsp) | SMP | @ref RTEMSScoreMRSP |
 *
 * In SMP configurations,
 * [fine-grained locks](@rtemsdocs/c-user/symmetric_multiprocessing_services.html#internal-locking)
 * protect the data structures of RTEMS (@ref RTEMSScoreSMPLock, @ref
 * RTEMSScoreISRLocks).  A processor requests a thread dispatch or a job on
 * another processor with an inter-processor interrupt (@ref RTEMSScoreSMP).
 *
 * @section RTEMSSDDBehaviour @sddclause{4.3} Software behaviour
 *
 * The BSP starts the system on the boot processor with boot_card().  This
 * function calls rtems_initialize_executive().  The function invokes the
 * system initialization handlers in the order of their `RTEMS_SYSINIT_*`
 * keys (@ref RTEMSAPISystemInit).  Then the function starts the multitasking
 * and does not return.  The chapter
 * [Initialization Manager](@rtemsdocs/c-user/initialization/index.html)
 * of the RTEMS Classic API Guide describes the initialization tasks.
 *
 * A thread moves through the states of the following figure.  The section
 * [Task State Transitions](@rtemsdocs/c-user/scheduling-concepts/background.html#task-state-transitions)
 * of the RTEMS Classic API Guide describes them.  The thread states of @ref RTEMSScoreStates record the
 * reasons why a thread blocks.
 *
 * @image html sdd-thread-states.svg "Thread states"
 *
 * In SMP configurations, a scheduler instance may select a thread for a
 * processor other than the executing one.  The following figure shows the
 * [thread dispatch](@rtemsdocs/c-user/symmetric_multiprocessing_services.html#smpthreaddispatchdetails)
 * on the other processor.
 *
 * @image html sdd-smp-dispatch.svg "Thread dispatch on another processor"
 *
 * @section RTEMSSDDInterfacesContext @sddclause{4.4} Interfaces context
 *
 * The figure of @ref RTEMSSDDStaticArchitecture shows RTEMS between the
 * application and the hardware.  RTEMS has the following external interfaces:
 *
 * | Interface | Partner | Groups |
 * | --------- | ------- | ------ |
 * | Application Programming Interfaces | application | @ref RTEMSAPI |
 * | Application Configuration Options | application | @ref RTEMSApplConfig |
 * | Fatal Extensions and Other User Extensions | application | @ref RTEMSAPIClassicUserExt |
 * | Processor Architecture | processor | @ref RTEMSScoreCPU |
 * | Devices of the Board | interrupt controller, timer and console device | @ref RTEMSBSPs |
 *
 * @section RTEMSSDDLongLifetime @sddclause{4.5} Long lifetime software
 *
 * RTEMS depends on no other operating system.  The CPU port and the BSP hold
 * the code which depends on the processor and the board, see
 * [Portability](@rtemsdocs/c-user/overview.html#portability).  The sources
 * are C code in the C23 dialect of GCC.  Assembler code exists only in the
 * CPU port and the BSP.  The tool chain and the sources of RTEMS are
 * [open source](@rtemsdocs/user/overview/index.html#open-source).  So the
 * user of RTEMS can maintain them for the lifetime of the product.
 *
 * @section RTEMSSDDMemoryAndPUBudget @sddclause{4.6} Memory and PU budget
 *
 * The application configuration determines the memory of RTEMS.  RTEMS
 * allocates the memory in these places:
 *
 * | Memory | Allocation | Size |
 * | ------ | ---------- | ---- |
 * | Object Control Blocks | statically by `<rtems/confdefs.h>` | maximum number of objects of each class |
 * | Interrupt Stacks | statically, one per processor | `CONFIGURE_INTERRUPT_STACK_SIZE` |
 * | Per-CPU Data | statically, one area per processor | the per-CPU data items of the linked components |
 * | @ref RTEMSGlossaryRTEMSWorkspace "RTEMS Workspace" | statically by `<rtems/confdefs.h>` (@ref RTEMSScoreWorkspace) | the estimate of `<rtems/confdefs.h>` for the configured objects |
 * | Block Descriptors | statically by `<rtems/confdefs.h>` | @ref CONFIGURE_WORKSPACE_DESCRIPTOR_COUNT and @ref CONFIGURE_MALLOC_DESCRIPTOR_COUNT |
 * | Task Stacks | from the RTEMS Workspace, from the configured stack allocator or from storage which the application provides to rtems_task_construct() | the stack size of each task |
 * | @ref RTEMSGlossaryCProgramHeap "C Program Heap" | from the memory areas of the BSP at system initialization (@ref RTEMSScoreMemory, @ref RTEMSAPIMalloc) | the memory areas of the BSP |
 * | Cache-Coherent Heap | from the cache-coherent areas of the BSP and of rtems_cache_coherent_add_area() | the cache-coherent areas |
 *
 * @subsection RTEMSSDDHeaps Heaps
 *
 * Three @ref RTEMSGlossaryHeap "heaps" serve the dynamic allocations.  Each
 * heap has its own clients and its own storage.
 *
 * @image html sdd-heaps.svg "Clients and storage of the heaps"
 *
 * | Heap | Clients | Algorithm | Block descriptors |
 * | ---- | ------- | --------- | ----------------- |
 * | RTEMS Workspace | the task stacks, the message buffers, the names of POSIX named objects and the data of POSIX shared memory objects | first-fit (@ref RTEMSScoreHeapFirstFit) or red-black tree (@ref RTEMSScoreRBHeap), selected by @ref CONFIGURE_WORKSPACE_ALLOCATOR | red-black tree heap only: @ref CONFIGURE_WORKSPACE_DESCRIPTOR_COUNT statically allocated, further slabs from the storage area |
 * | C Program Heap | malloc() and the other memory allocation functions of the C library, rtems_malloc() and rtems_calloc() | red-black tree | @ref CONFIGURE_MALLOC_DESCRIPTOR_COUNT statically allocated, further slabs from the memory areas |
 * | Cache-Coherent Heap | rtems_cache_coherent_allocate() | red-black tree | the first slab statically allocated in cached memory, further slabs from the C Program Heap |
 *
 * The RTEMS Workspace allocates from the C Program Heap if its storage area
 * is exhausted, under the conditions of @ref CONFIGURE_UNIFIED_WORK_AREAS.
 * The cache-coherent heap starts with the first cache-coherent area.  Before
 * this start, rtems_cache_coherent_allocate() allocates from the C Program
 * Heap.  The descriptors of the cache-coherent heap lie in cached memory,
 * since a BSP may map the cache-coherent areas as device memory.
 *
 * With `RTEMS_SMP` and a positive @ref CONFIGURE_MALLOC_CPU_DESCRIPTORS, the C
 * Program Heap keeps the blocks which a processor frees in bins of that
 * processor.  @ref CONFIGURE_MALLOC_CPU_MAX_SIZE limits the size of these
 * blocks.
 *
 * The figures of the memory and the processing time depend on the
 * application configuration and on the target.  The memory benchmark test
 * suites (@ref RTEMSTestSuitesMembench) measure the memory of typical
 * configurations.  The runtime measurement tests of the validation test
 * suites measure the processing time of directives.  The test reports of a
 * package give these figures for its targets.
 *
 * @section RTEMSSDDDesignStandards @sddclause{4.7} Design standards, conventions and procedures
 *
 * The [Software Development Handbook](@sdh/index.html) and the
 * [RTEMS Software Engineering](@rtemsdocs/eng/index.html) manual hold the
 * rules of this section.
 *
 * | Aspect | Design | Rules |
 * | ------ | ------ | ----- |
 * | Architectural Design Method | Layered decomposition into handlers.  Each handler owns a control block type and the functions on it.  @ref RTEMSSDDStaticArchitecture shows the layers. | |
 * | Detailed Design Method | Specification items describe the requirements, the interfaces and the validation tests.  Tools generate the interface header files and the validation tests from the items. | [Specification items](@sdh/spec-items.html), [Action requirements](@sdh/action-requirements.html) |
 * | Code Documentation Standards | Each header file, function, type and group carries a Doxygen comment. | [Doxygen Guidelines](@rtemsdocs/eng/coding-doxygen.html) |
 * | Naming Conventions | For example, the thread handler provides _Thread_Dispatch() and ::Thread_Control. | [Naming Rules](@rtemsdocs/eng/coding-naming.html) |
 * | Programming Standards | The file `_clang-format` defines the format of the C code. | [Coding guidelines](@sdh/coding.html#c-and-c), [Coding Conventions](@rtemsdocs/eng/coding-conventions.html), [C Code Formatting](@rtemsdocs/eng/coding-formatting.html) |
 * | Reused Components | The C library Newlib, the timecounters of FreeBSD and the red-black trees of BSD. | @ref RTEMSScoreTimecounter, @ref RTEMSScoreRBTree |
 * | Main Design Trade-Offs | Static configuration of objects and stacks.  Fine-grained locking in SMP configurations.  Clustered scheduling to bound the cost of a scheduler instance. | |
 */
