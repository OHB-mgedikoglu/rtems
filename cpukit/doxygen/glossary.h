/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSImplDoxygen
 *
 * @brief This header file provides the glossary page.
 */

/*
 * Copyright (C) 2026 OHB System AG
 * Copyright (C) 2022, 2023 Trinity College Dublin
 * Copyright (C) 2020 Richi Dubey (richidubey@gmail.com)
 * Copyright (C) 2015, 2026 embedded brains GmbH & Co. KG
 * Copyright (C) 1988, 1998 On-Line Applications Research Corporation (OAR)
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

/*
 * This file is part of the RTEMS quality process and was automatically
 * generated.  If you find something that needs to be fixed or
 * worded better please post a report or patch to an RTEMS mailing list
 * or raise a bug report:
 *
 * https://www.rtems.org/bugs.html
 *
 * For information on updating and regenerating please refer to the How-To
 * section in the Software Requirements Engineering chapter of the
 * RTEMS Software Engineering manual.  The manual is provided as a part of
 * a release.  For development sources please refer to the online
 * documentation at:
 *
 * https://docs.rtems.org
 */

/**
 * @page RTEMSGlossary @sddclause{3} Terms, definitions and abbreviated terms
 *
 * <dl>
 *
 * <dt>@anchor RTEMSGlossaryABI ABI</dt>
 * <dd>
 * This term is an acronym for Application Binary Interface.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryActive active</dt>
 * <dd>
 * A term used to describe an object which has been created by an application.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAlignmentOffset alignment offset</dt>
 * <dd>
 * The alignment offset of a memory area is the count of bytes from the
 * greatest address which is aligned to the size of type long and which is less
 * than or equal to the start address of the memory area, to this start
 * address.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAllocatedStackArea allocated stack area</dt>
 * <dd>
 * The allocated stack area of a @ref RTEMSGlossaryStack "stack" is the memory
 * area which holds the @ref RTEMSGlossaryStack "stack". It is partitioned into
 * the @ref RTEMSGlossaryUsedStackArea "used stack area", the @ref
 * RTEMSGlossaryFreeStackArea "free stack area" and optionally the @ref
 * RTEMSGlossaryStackCheckerPatternArea "stack checker pattern area".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAllocationBlock allocation block</dt>
 * <dd>
 * An allocation block is a set of objects of one @ref RTEMSGlossaryObjectClass
 * "object class" which the system allocates as one unit. The number of objects
 * of an allocation block is the value which the application passes to
 * rtems_resource_unlimited().
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAMP AMP</dt>
 * <dd>
 * This term is an acronym for Asymmetric Multiprocessing.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAPA APA</dt>
 * <dd>
 * This term is an acronym for Arbitrary Processor Affinity. APA schedulers
 * allow a thread to have an arbitrary affinity to a processor set, rather than
 * a restricted mapping to only one processor of the set or the ability to run
 * on all processors of the set.
 *
 * It has two variants, @ref RTEMSGlossaryWeakAPA "Weak APA" and @ref
 * RTEMSGlossaryStrongAPA "Strong APA".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAperiodicTask aperiodic task</dt>
 * <dd>
 * A task which must execute only at irregular intervals and has only a soft
 * deadline.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAPI API</dt>
 * <dd>
 * This term is an acronym for Application Programming Interface.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryApplication application</dt>
 * <dd>
 * In this document, software which makes use of RTEMS.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryArc4randomGenerator arc4random generator</dt>
 * <dd>
 * The pseudo-random number generator which arc4random() and arc4random_buf()
 * share. It produces its output from the key stream of the ChaCha20 cipher.
 * Its state consists of the ChaCha20 key of 32 bytes, the ChaCha20 nonce of 8
 * bytes, the position in the key stream, the @ref RTEMSGlossaryKeyStreamBuffer
 * "key stream buffer", the @ref RTEMSGlossaryAvailableBytes "available bytes"
 * and the @ref RTEMSGlossaryReseedCount "reseed count". Each change of the
 * ChaCha20 key and nonce restarts the key stream.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryArc4randomRequest arc4random request</dt>
 * <dd>
 * A request for a number of bytes which a call issues to the @ref
 * RTEMSGlossaryArc4randomGenerator "arc4random generator". The generator
 * handles a request in three steps: the seed check, the count down and the
 * output.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryArc4randomSeed arc4random seed</dt>
 * <dd>
 * The 40 bytes which the @ref RTEMSGlossaryArc4randomGenerator
 * "arc4random generator" obtains from one getentropy() call. A seed makes the
 * output unpredictable even to an observer who knows earlier output.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryASR ASR</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryAsynchronousSignalRoutine
 * "Asynchronous Signal Routine".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAssemblerLanguage assembler language</dt>
 * <dd>
 * The assembler language is a programming language which can be translated
 * very easily into machine code and data. For this project assembler languages
 * are restricted to languages accepted by the @ref RTEMSGlossaryGNU "GNU"
 * assembler program for the target architectures.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAsynchronous asynchronous</dt>
 * <dd>
 * Not related in order or timing to other occurrences in the system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAsynchronousSignalRoutine Asynchronous Signal Routine</dt>
 * <dd>
 * Similar to a hardware interrupt except that it is associated with a task and
 * is run in the context of a task. The directives provided by the signal
 * manager are used to service signals.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAtomicOperations atomic operations</dt>
 * <dd>
 * Atomic operations are defined in terms of @ref RTEMSGlossaryC11 "C11".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAvailableBytes available bytes</dt>
 * <dd>
 * The count of bytes at the end of the @ref RTEMSGlossaryKeyStreamBuffer
 * "key stream buffer" which the @ref RTEMSGlossaryArc4randomGenerator
 * "arc4random generator" did not output yet.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryAwakened awakened</dt>
 * <dd>
 * A term used to describe a task that has been unblocked and may be scheduled
 * to the CPU.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBCB BCB</dt>
 * <dd>
 * This term is an acronym for Barrier Control Block.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBigEndian big endian</dt>
 * <dd>
 * A data representation scheme in which the bytes composing a numeric value
 * are arranged such that the most significant byte is at the lowest address.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBinarySemaphore binary semaphore</dt>
 * <dd>
 * A semaphore with a count of zero or one. A surrender while no thread waits
 * for the semaphore sets the count to one.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBitMapped bit-mapped</dt>
 * <dd>
 * A data encoding scheme in which each bit in a variable is used to represent
 * something different. This makes for compact data representation.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBlock block</dt>
 * <dd>
 * A physically contiguous area of memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBlockedTask blocked task</dt>
 * <dd>
 * The task state entered by a task which has been previously started and
 * cannot continue execution until the reason for waiting has been satisfied.
 * Blocked tasks are not an element of the set of ready tasks of a scheduler
 * instance.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBoardSupportPackage Board Support Package</dt>
 * <dd>
 * A collection of device initialization and control routines specific to a
 * particular type of board or collection of boards.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBorder border</dt>
 * <dd>
 * A border of a string is a proper non-empty prefix of the string which is
 * also a suffix of the string.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBroadcast broadcast</dt>
 * <dd>
 * To simultaneously send a message to a logical set of destinations.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBSP BSP</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryBoardSupportPackage
 * "Board Support Package".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryBuffer buffer</dt>
 * <dd>
 * A fixed length block of memory allocated from a partition.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryByteRequest byte request</dt>
 * <dd>
 * The @ref RTEMSGlossaryArc4randomRequest "arc4random request" for the number
 * of bytes specified by the nbytes parameter which arc4random_buf() issues.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryC C</dt>
 * <dd>
 * The programming language C, see @ref RTEMSGlossaryC11 "C11", @ref
 * RTEMSGlossaryC17 "C17" and @ref RTEMSGlossaryC23 "C23".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCLanguage C language</dt>
 * <dd>
 * The C language for this project is defined in terms of @ref RTEMSGlossaryC11
 * "C11".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCProgramHeap C Program Heap</dt>
 * <dd>
 * The C Program Heap is the @ref RTEMSGlossaryHeap "heap" from which the
 * memory allocation functions of the C library allocate memory areas.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCXX11 C++11</dt>
 * <dd>
 * The standard ISO/IEC 14882:2011.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCXX14 C++14</dt>
 * <dd>
 * The standard ISO/IEC 14882:2014.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCXX17 C++17</dt>
 * <dd>
 * The standard ISO/IEC 14882:2017.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCXX20 C++20</dt>
 * <dd>
 * The standard ISO/IEC 14882:2020.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryC11 C11</dt>
 * <dd>
 * The standard @ref RTEMSGlossaryRefStdC11
 * "ISO/IEC 9899:2011 (C11), Information technology - Programming languages - C".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryC17 C17</dt>
 * <dd>
 * The standard @ref RTEMSGlossaryRefStdC17
 * "ISO/IEC 9899:2018 (C17), Information technology - Programming languages - C".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryC23 C23</dt>
 * <dd>
 * The standard @ref RTEMSGlossaryRefStdC23
 * "ISO/IEC 9899:2024 (C23), Information technology - Programming languages - C".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCallingConvention calling convention</dt>
 * <dd>
 * The processor and compiler dependent rules which define the mechanism used
 * to invoke subroutines in a high-level language. These rules define the
 * passing of arguments, the call and return mechanism, and the register set
 * which must be preserved.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCCB CCB</dt>
 * <dd>
 * This term is an acronym for Change Control Board.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCentralProcessingUnit Central Processing Unit</dt>
 * <dd>
 * This term is equivalent to the terms processor and microprocessor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryChain chain</dt>
 * <dd>
 * A data structure which allows for efficient dynamic addition and removal of
 * elements. It differs from an array in that it is not limited to a predefined
 * size.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryClockDriver Clock Driver</dt>
 * <dd>
 * The Clock Driver is a driver which provides the @ref RTEMSGlossaryClockTick
 * "clock tick" and a time counter. The time counter is used to drive the @ref
 * RTEMSGlossaryCLOCKREALTIME "CLOCK_REALTIME" and @ref
 * RTEMSGlossaryCLOCKMONOTONIC "CLOCK_MONOTONIC". The Clock Driver can be
 * initialized by the application with the @ref
 * CONFIGURE_APPLICATION_NEEDS_CLOCK_DRIVER and @ref
 * CONFIGURE_MICROSECONDS_PER_TICK application configuration options.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryClockTick clock tick</dt>
 * <dd>
 * The clock tick is a coarse time measure provided by RTEMS. The @ref
 * RTEMSGlossaryClockDriver "Clock Driver" emits clock ticks at rate specified
 * by the @ref CONFIGURE_MICROSECONDS_PER_TICK application configuration
 * option. In contrast to @ref RTEMSGlossaryCLOCKREALTIME "CLOCK_REALTIME" and
 * @ref RTEMSGlossaryCLOCKMONOTONIC "CLOCK_MONOTONIC", the clock tick rate is
 * not affected by incremental adjustments.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCLOCKMONOTONIC CLOCK_MONOTONIC</dt>
 * <dd>
 * The CLOCK_MONOTONIC is a clock provided by RTEMS which measures the time
 * since an unspecified starting point. In contrast to @ref
 * RTEMSGlossaryCLOCKREALTIME "CLOCK_REALTIME", this clock cannot be set. It
 * may be affected by incremental adjustments for example carried out by the
 * @ref RTEMSGlossaryNTP "NTP" or the use of a @ref RTEMSGlossaryPPS "PPS"
 * signal. See also @ref RTEMSGlossaryCLOCKREALTIME "CLOCK_REALTIME", @ref
 * RTEMSGlossaryClockTick "clock tick", and @ref RTEMSGlossaryClockDriver
 * "Clock Driver".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCLOCKREALTIME CLOCK_REALTIME</dt>
 * <dd>
 * The CLOCK_REALTIME is a clock provided by RTEMS which measures the real time
 * (also known as wall-clock time). It is defined by @ref RTEMSGlossaryPOSIX
 * "POSIX". In particular, every day is treated as if it contains exactly 86400
 * seconds and leap seconds are ignored. This clock can be set by the
 * application which may result in time jumps. It may be affected by
 * incremental adjustments for example carried out by the @ref RTEMSGlossaryNTP
 * "NTP" or the use of a @ref RTEMSGlossaryPPS "PPS" signal. RTEMS can
 * represent time points of this clock in nanoseconds ranging from
 * 1988-01-01T00:00:00.000000000Z to 2514-05-31T01:53:03.999999999Z. See also
 * @ref RTEMSGlossaryCLOCKMONOTONIC "CLOCK_MONOTONIC", @ref
 * RTEMSGlossaryClockTick "clock tick", and @ref RTEMSGlossaryClockDriver
 * "Clock Driver".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCluster cluster</dt>
 * <dd>
 * We have clustered scheduling in case the set of processors of a system is
 * partitioned into non-empty pairwise disjoint subsets. These subsets are
 * called clusters. Clusters with a cardinality of one are partitions. Each
 * cluster is owned by exactly one scheduler instance.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCoalesce coalesce</dt>
 * <dd>
 * The process of merging adjacent holes into a single larger hole. Sometimes
 * this process is referred to as garbage collection.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryComparedByte compared byte</dt>
 * <dd>
 * A compared byte of a call to memcmp() is one of the first n bytes of the
 * memory area referenced by the s1 parameter.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryConfigurationTable Configuration Table</dt>
 * <dd>
 * A table which contains information used to tailor RTEMS for a particular
 * application.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryContext context</dt>
 * <dd>
 * All of the processor registers and operating system data structures
 * associated with a task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryContextSwitch context switch</dt>
 * <dd>
 * Alternate term for task switch. Taking control of the processor from one
 * task and transferring it to another task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryControlBlock control block</dt>
 * <dd>
 * A data structure used by the executive to define and control an object.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryControlCharacter control character</dt>
 * <dd>
 * A control character is one of the 33 characters with a value from `0x00`
 * through `0x1F`, or the value `0x7F`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryConversionBase conversion base</dt>
 * <dd>
 * The conversion base of an integer conversion is the value of the base
 * argument if it is not zero. For a base argument of zero, the conversion base
 * is sixteen if the @ref RTEMSGlossarySubjectSequence "subject sequence" has
 * the prefix `0x` or `0X`, eight if it begins with the digit zero, and ten
 * otherwise.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryConverterFrequency converter frequency</dt>
 * <dd>
 * The frequency in Hz which the counter conversion directives assume for the
 * @ref RTEMSGlossaryCounterTick "counter ticks". The
 * rtems_counter_initialize_converter() directive sets it. It can differ from
 * the frequency of the @ref RTEMSGlossaryRTEMSCounter "RTEMS counter".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCore core</dt>
 * <dd>
 * When used in this manual, this term refers to the internal executive utility
 * functions. In the interest of application portability, the core of the
 * executive should not be used directly by applications.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCorrespondingByte corresponding byte</dt>
 * <dd>
 * The corresponding byte of a @ref RTEMSGlossaryComparedByte "compared byte"
 * is the byte at the same position of the memory area referenced by the s2
 * parameter.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCounterTick counter tick</dt>
 * <dd>
 * One period of the @ref RTEMSGlossaryRTEMSCounter "RTEMS counter". A counter
 * tick is not related to the @ref RTEMSGlossaryClockTick "clock tick".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCountingModuloSemaphore counting modulo semaphore</dt>
 * <dd>
 * A semaphore with a count which a surrender increments. A surrender at the
 * maximum value of the count sets the count to zero.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCountingSemaphore counting semaphore</dt>
 * <dd>
 * A semaphore with a count which a surrender increments up to a maximum count.
 * A surrender at the maximum count fails and leaves the count unchanged.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCPU CPU</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryCentralProcessingUnit
 * "Central Processing Unit".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCPUBudgetAlgorithm CPU budget algorithm</dt>
 * <dd>
 * The CPU budget algorithm of a @ref RTEMSGlossaryThread "thread" defines how
 * the thread consumes its processor time, for example in timeslices, and what
 * happens when the budget is exhausted. A thread may have no CPU budget
 * algorithm, then it runs until it blocks or a thread with a @ref
 * RTEMSGlossaryHigherPriority "higher priority" preempts it.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCPUUsageResetPoint CPU usage reset point</dt>
 * <dd>
 * A CPU usage reset point is the time point from which the CPU usage
 * statistics measure time. The system initialization and each call of
 * rtems_cpu_usage_reset() establish a CPU usage reset point.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCriticalSection critical section</dt>
 * <dd>
 * A section of code which must be executed indivisibly.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCRT CRT</dt>
 * <dd>
 * This term is an acronym for Cathode Ray Tube. Normally used in reference to
 * the man-machine interface.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryCurrentPriority current priority</dt>
 * <dd>
 * The current priority of a @ref RTEMSGlossaryTask "task" is the @ref
 * RTEMSGlossaryTaskPriority "task priority" with respect to the @ref
 * RTEMSGlossaryHomeScheduler "home scheduler" of the task. It is an
 * aggregation of the @ref RTEMSGlossaryRealPriority "real priority" and
 * temporary priority adjustments due to locking protocols, the rate-monotonic
 * period objects on some schedulers such as @ref RTEMSGlossaryEDF "EDF", and
 * the @ref RTEMSGlossaryPOSIX "POSIX" sporadic server. The current priority is
 * an @ref RTEMSGlossaryEligiblePriority "eligible priority".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDeadline deadline</dt>
 * <dd>
 * A fixed time limit by which a task must have completed a set of actions.
 * Beyond this point, the results are of reduced value and may even be
 * considered useless or harmful.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDevice device</dt>
 * <dd>
 * A peripheral used by the application that requires special operation
 * software. See also device driver.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDeviceDriver device driver</dt>
 * <dd>
 * Control software for special peripheral devices used by the application.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDeviceDriverTable Device Driver Table</dt>
 * <dd>
 * A table which contains the entry points for each of the configured device
 * drivers.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDigit digit</dt>
 * <dd>
 * A digit is one of the 10 characters from `0` through `9`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDirectives directives</dt>
 * <dd>
 * RTEMS' provided routines that provide support mechanisms for real-time
 * applications.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDispatch dispatch</dt>
 * <dd>
 * The act of loading a task's context onto the CPU and transferring control of
 * the CPU to that task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDoorstop Doorstop</dt>
 * <dd>
 * [Doorstop](https://github.com/doorstop-dev/doorstop) is a requirements
 * management tool.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDormant dormant</dt>
 * <dd>
 * The state entered by a task after it is created and before it has been
 * started.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDPCB DPCB</dt>
 * <dd>
 * This term is an acronym for Dual-Ported Memory Control Block.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDualPorted dual-ported</dt>
 * <dd>
 * A term used to describe memory which can be accessed at two different
 * addresses.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryDynamicExtensionSets dynamic extension sets</dt>
 * <dd>
 * The dynamic extension sets are a list of @ref RTEMSGlossaryUserExtensions
 * "user extensions". The list is defined by the system services used by the
 * application and directive calls such as rtems_extension_create(). See also
 * @ref RTEMSGlossaryInitialExtensionSets "initial extension sets".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEARS EARS</dt>
 * <dd>
 * This term is an acronym for Easy Approach to Requirements Syntax.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryECSS ECSS</dt>
 * <dd>
 * This term is an acronym for [European Cooperation for Space
 * Standardization](https://ecss.nl/).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEDF EDF</dt>
 * <dd>
 * This term is an acronym for Earliest Deadline First.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryELF ELF</dt>
 * <dd>
 * This term is an acronym for [Executable and Linkable
 * Format](https://en.wikipedia.org/wiki/Executable_and_Linkable_Format).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEligiblePriority eligible priority</dt>
 * <dd>
 * An eligible priority of a @ref RTEMSGlossaryTask "task" is the @ref
 * RTEMSGlossaryTaskPriority "task priority" with respect to the corresponding
 * @ref RTEMSGlossaryEligibleScheduler "eligible scheduler" of the task. An
 * eligible priority is either the @ref RTEMSGlossaryCurrentPriority
 * "current priority" or a @ref RTEMSGlossaryHelpingPriority "helping priority"
 * of a task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEligibleScheduler eligible scheduler</dt>
 * <dd>
 * An eligible scheduler of a @ref RTEMSGlossaryTask "task" is a @ref
 * RTEMSGlossaryScheduler "scheduler" which can be used by the task to allocate
 * a processor for the task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEmbedded embedded</dt>
 * <dd>
 * An application that is delivered as a hidden part of a larger system. For
 * example, the software in a fuel-injection control system is an embedded
 * application found in many late-model automobiles.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEntryName entry name</dt>
 * <dd>
 * The entry name of an entry of the array referenced by environ is the
 * sequence of the characters of the entry which precede its first equals sign.
 * An entry which contains no equals sign has no entry name.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEntryPoint entry point</dt>
 * <dd>
 * The address at which a function or task begins to execute. In C, the entry
 * point of a function is the function's name.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEnvelope envelope</dt>
 * <dd>
 * A buffer provided by the @ref RTEMSGlossaryMPCI "MPCI" layer to RTEMS which
 * is used to pass messages between nodes in a multiprocessor system. It
 * typically contains routing information needed by the MPCI. The contents of
 * an envelope are referred to as a packet.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryErrorCode error code</dt>
 * <dd>
 * This term has the same meaning as @ref RTEMSGlossaryStatusCode
 * "status code".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryErrorMessage error message</dt>
 * <dd>
 * The error message of an error number is the message which this list assigns
 * to the name of the error number, where the build defines the name:
 *
 * - `EPERM`: `Not owner`
 *
 * - `ENOENT`: `No such file or directory`
 *
 * - `ESRCH`: `No such process`
 *
 * - `EINTR`: `Interrupted system call`
 *
 * - `EIO`: `I/O error`
 *
 * - `ENXIO`: `No such device or address`
 *
 * - `E2BIG`: `Arg list too long`
 *
 * - `ENOEXEC`: `Exec format error`
 *
 * - `EALREADY`: `Socket already connected`
 *
 * - `EBADF`: `Bad file number`
 *
 * - `ECHILD`: `No children`
 *
 * - `EDESTADDRREQ`: `Destination address required`
 *
 * - `EAGAIN`: `No more processes`
 *
 * - `ENOMEM`: `Not enough space`
 *
 * - `EACCES`: `Permission denied`
 *
 * - `EFAULT`: `Bad address`
 *
 * - `ENOTBLK`: `Block device required`
 *
 * - `EBUSY`: `Device or resource busy`
 *
 * - `EEXIST`: `File exists`
 *
 * - `EXDEV`: `Cross-device link`
 *
 * - `ENODEV`: `No such device`
 *
 * - `ENOTDIR`: `Not a directory`
 *
 * - `EHOSTDOWN`: `Host is down`
 *
 * - `EINPROGRESS`: `Connection already in progress`
 *
 * - `EISDIR`: `Is a directory`
 *
 * - `EINVAL`: `Invalid argument`
 *
 * - `ENETDOWN`: `Network interface is not configured`
 *
 * - `ENETRESET`: `Connection aborted by network`
 *
 * - `ENFILE`: `Too many open files in system`
 *
 * - `EMFILE`: `File descriptor value too large`
 *
 * - `ENOTTY`: `Not a character device`
 *
 * - `ETXTBSY`: `Text file busy`
 *
 * - `EFBIG`: `File too large`
 *
 * - `EHOSTUNREACH`: `Host is unreachable`
 *
 * - `ENOSPC`: `No space left on device`
 *
 * - `ENOTSUP`: `Not supported`
 *
 * - `ESPIPE`: `Illegal seek`
 *
 * - `EROFS`: `Read-only file system`
 *
 * - `EMLINK`: `Too many links`
 *
 * - `EPIPE`: `Broken pipe`
 *
 * - `EDOM`: `Mathematics argument out of domain of function`
 *
 * - `ERANGE`: `Result too large`
 *
 * - `ENOMSG`: `No message of desired type`
 *
 * - `EIDRM`: `Identifier removed`
 *
 * - `EILSEQ`: `Illegal byte sequence`
 *
 * - `EDEADLK`: `Deadlock`
 *
 * - `ENETUNREACH`: `Network is unreachable`
 *
 * - `ENOLCK`: `No lock`
 *
 * - `ENOSTR`: `Not a stream`
 *
 * - `ETIME`: `Stream ioctl timeout`
 *
 * - `ENOSR`: `No stream resources`
 *
 * - `ENONET`: `Machine is not on the network`
 *
 * - `ENOPKG`: `No package`
 *
 * - `EREMOTE`: `Resource is remote`
 *
 * - `ENOLINK`: `Virtual circuit is gone`
 *
 * - `EADV`: `Advertise error`
 *
 * - `ESRMNT`: `Srmount error`
 *
 * - `ECOMM`: `Communication error`
 *
 * - `EPROTO`: `Protocol error`
 *
 * - `EPROTONOSUPPORT`: `Unknown protocol`
 *
 * - `EMULTIHOP`: `Multihop attempted`
 *
 * - `EBADMSG`: `Bad message`
 *
 * - `ELIBACC`: `Cannot access a needed shared library`
 *
 * - `ELIBBAD`: `Accessing a corrupted shared library`
 *
 * - `ELIBSCN`: `.lib section in a.out corrupted`
 *
 * - `ELIBMAX`: `Attempting to link in more shared libraries than system limit`
 *
 * - `ELIBEXEC`: `Cannot exec a shared library directly`
 *
 * - `ENOSYS`: `Function not implemented`
 *
 * - `ENMFILE`: `No more files`
 *
 * - `ENOTEMPTY`: `Directory not empty`
 *
 * - `ENAMETOOLONG`: `File or path name too long`
 *
 * - `ELOOP`: `Too many symbolic links`
 *
 * - `ENOBUFS`: `No buffer space available`
 *
 * - `ENODATA`: `No data`
 *
 * - `EAFNOSUPPORT`: `Address family not supported by protocol family`
 *
 * - `EPROTOTYPE`: `Protocol wrong type for socket`
 *
 * - `ENOTSOCK`: `Socket operation on non-socket`
 *
 * - `ENOPROTOOPT`: `Protocol not available`
 *
 * - `ESHUTDOWN`: `Can't send after socket shutdown`
 *
 * - `ECONNREFUSED`: `Connection refused`
 *
 * - `ECONNRESET`: `Connection reset by peer`
 *
 * - `EADDRINUSE`: `Address already in use`
 *
 * - `EADDRNOTAVAIL`: `Address not available`
 *
 * - `ECONNABORTED`: `Software caused connection abort`
 *
 * - `ENOTCONN`: `Socket is not connected`
 *
 * - `ESOCKTNOSUPPORT`: `Socket type not supported`
 *
 * - `EISCONN`: `Socket is already connected`
 *
 * - `ECANCELED`: `Operation canceled`
 *
 * - `ENOTRECOVERABLE`: `State not recoverable`
 *
 * - `EOWNERDEAD`: `Previous owner died`
 *
 * - `ESTRPIPE`: `Streams pipe error`
 *
 * - `EOPNOTSUPP`: `Operation not supported on socket`
 *
 * - `EOVERFLOW`: `Value too large for defined data type`
 *
 * - `EMSGSIZE`: `Message too long`
 *
 * - `ETIMEDOUT`: `Connection timed out`
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryESCB ESCB</dt>
 * <dd>
 * This term is an acronym for Extension Set Control Block.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryEvents events</dt>
 * <dd>
 * A method for task communication and synchronization. The directives provided
 * by the event manager are used to service events.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryException exception</dt>
 * <dd>
 * A synonym for interrupt.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExecutingTask executing task</dt>
 * <dd>
 * The task state entered by a task after it has been given control of the
 * processor. In @ref RTEMSGlossarySMP "SMP" configurations, a task may be
 * registered as executing on more than one processor for short time frames
 * during task migration. Blocked tasks can be executing until they issue a
 * thread dispatch.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExecutive executive</dt>
 * <dd>
 * In this document, this term is used to referred to RTEMS. Commonly, an
 * executive is a small real-time operating system used in embedded systems.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExported exported</dt>
 * <dd>
 * An object known by all nodes in a multiprocessor system. An object created
 * with the GLOBAL attribute will be exported.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExtensionForwardOrder extension forward order</dt>
 * <dd>
 * The @ref RTEMSGlossaryUserExtensions "user extensions" may be invoked in
 * extension forward order. In forward order, all user extensions of the @ref
 * RTEMSGlossaryInitialExtensionSets "initial extension sets" are invoked
 * before all user extensions of the @ref RTEMSGlossaryDynamicExtensionSets
 * "dynamic extension sets". In the initial extension sets the order is defined
 * by the table index. The user extension with the lowest table index is
 * invoked first. In the dynamic extension sets the order is defined by the
 * registration order. The first registered user extension is invoked first.
 * See also @ref RTEMSGlossaryExtensionReverseOrder "extension reverse order".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExtensionReverseOrder extension reverse order</dt>
 * <dd>
 * The @ref RTEMSGlossaryUserExtensions "user extensions" may be invoked in
 * extension reverse order. In reverse order, all user extensions of the @ref
 * RTEMSGlossaryDynamicExtensionSets "dynamic extension sets" are invoked
 * before all user extensions of the @ref RTEMSGlossaryInitialExtensionSets
 * "initial extension sets". In the dynamic extension sets the order is defined
 * by the registration order. The last registered user extension is invoked
 * first. In the initial extension sets the order is defined by the table
 * index. The user extension with the highest table index is invoked first. See
 * also @ref RTEMSGlossaryExtensionForwardOrder "extension forward order".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryExternalAddress external address</dt>
 * <dd>
 * The address used to access dual-ported memory by all the nodes in a system
 * which do not own the memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFIFO FIFO</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryFirstInFirstOut
 * "First In First Out".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFirstDifferingByte first differing byte</dt>
 * <dd>
 * The first differing byte of a call to memcmp() is the first @ref
 * RTEMSGlossaryComparedByte "compared byte" which differs from its @ref
 * RTEMSGlossaryCorrespondingByte "corresponding byte".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFirstInFirstOut First In First Out</dt>
 * <dd>
 * A discipline for manipulating entries in a data structure. See also @ref
 * RTEMSGlossaryLastInFirstOut "Last In First Out".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFloatingPointCoprocessor floating point coprocessor</dt>
 * <dd>
 * A component used in computer systems to enhance performance in
 * mathematically intensive situations. It is typically viewed as a logical
 * extension of the primary processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFormalModel formal model</dt>
 * <dd>
 * A model of a computing component (hardware or software) that has a
 * mathematically based @ref RTEMSGlossarySemantics "semantics".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFreeBlock free block</dt>
 * <dd>
 * A free block is a memory area of a @ref RTEMSGlossaryHeap "heap" which an
 * allocation can return.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFreeStackArea free stack area</dt>
 * <dd>
 * The free stack area of a @ref RTEMSGlossaryStack "stack" is the part of the
 * @ref RTEMSGlossaryAllocatedStackArea "allocated stack area" from the current
 * @ref RTEMSGlossaryStackPointer "stack pointer" to the end of the @ref
 * RTEMSGlossaryAllocatedStackArea "allocated stack area" in the direction of
 * stack growth. It excludes the @ref RTEMSGlossaryStackCheckerPatternArea
 * "stack checker pattern area".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFreed freed</dt>
 * <dd>
 * A resource that has been released by the application to RTEMS.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryFutex Futex</dt>
 * <dd>
 * This term is an abbreviation for [Fast User-Space
 * Locking](https://man7.org/linux/man-pages/man2/futex.2.html). The futex
 * support in RTEMS is provided for the barriers of the @ref
 * RTEMSGlossaryOpenMP "OpenMP" library provided by @ref RTEMSGlossaryGCC
 * "GCC". It could be used to implement high performance @ref RTEMSGlossarySMP
 * "SMP" synchronization primitives which offer random-fairness.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGCC GCC</dt>
 * <dd>
 * This term is an acronym for [GNU Compiler Collection](https://gcc.gnu.org/),
 * the compiler collection of the @ref RTEMSGlossaryGNU "GNU" project.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGiB GiB</dt>
 * <dd>
 * This term is an abbreviation for gibibyte. One GiB is 1073741824 bytes.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGlobal global</dt>
 * <dd>
 * An object that has been created with the GLOBAL attribute and exported to
 * all nodes in a multiprocessor system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGlobalConstruction global construction</dt>
 * <dd>
 * In the global construction, the C++ global constructors and constructor
 * functions are invoked. See <a
 * href="@rtemsdocs/c-user/initialization/operations.html#global-construction">Global
 * Construction</a>.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGNAT GNAT</dt>
 * <dd>
 * *GNAT* is the @ref RTEMSGlossaryGNU "GNU" compiler for Ada, integrated into
 * the @ref RTEMSGlossaryGCC "GCC".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGNU GNU</dt>
 * <dd>
 * This term is an acronym for [GNU's Not Unix](https://www.gnu.org/).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGPL GPL</dt>
 * <dd>
 * This term is an acronym for [GNU General Public
 * License](https://www.gnu.org/licenses), the general public license of the
 * @ref RTEMSGlossaryGNU "GNU" project.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGPLv2 GPLv2</dt>
 * <dd>
 * This term is an acronym for [GNU General Public License Version
 * 2](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html), version 2 of the
 * @ref RTEMSGlossaryGPL "GPL".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGPLv3 GPLv3</dt>
 * <dd>
 * This term is an acronym for [GNU General Public License Version
 * 3](https://www.gnu.org/licenses/gpl-3.0.html), version 3 of the @ref
 * RTEMSGlossaryGPL "GPL".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGR712RC GR712RC</dt>
 * <dd>
 * The [GR712RC](https://www.gaisler.com/index.php/products/components/gr712rc)
 * is a @ref RTEMSGlossarySystemOnChip "system-on-chip" containing two
 * processors of the @ref RTEMSGlossarySPARC "SPARC" @ref
 * RTEMSGlossaryTargetArchitecture "target architecture".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryGR740 GR740</dt>
 * <dd>
 * The [GR740](https://www.gaisler.com/index.php/products/components/gr740) is
 * a @ref RTEMSGlossarySystemOnChip "system-on-chip" containing four processors
 * of the @ref RTEMSGlossarySPARC "SPARC" @ref RTEMSGlossaryTargetArchitecture
 * "target architecture".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHandler handler</dt>
 * <dd>
 * The equivalent of a manager, except that it is internal to RTEMS and forms
 * part of the core. A handler is a collection of routines which provide a
 * related set of functions. For example, there is a handler used by RTEMS to
 * manage all objects.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHardRealTimeSystem hard real-time system</dt>
 * <dd>
 * A real-time system in which a missed deadline causes the worked performed to
 * have no value or to result in a catastrophic effect on the integrity of the
 * system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHeap heap</dt>
 * <dd>
 * A data structure used to dynamically allocate and deallocate variable sized
 * blocks of memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHeirTask heir task</dt>
 * <dd>
 * A task is an heir if it is registered as an heir in a processor of the
 * system. A task can be the heir on at most one processor in the system. In
 * case the executing and heir tasks differ on a processor and a thread
 * dispatch is marked as necessary, then the next thread dispatch will make the
 * heir task the executing task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHelpingPriority helping priority</dt>
 * <dd>
 * A helping priority of a @ref RTEMSGlossaryTask "task" is the @ref
 * RTEMSGlossaryTaskPriority "task priority" with respect to the corresponding
 * @ref RTEMSGlossaryHelpingScheduler "helping scheduler" of the task. A
 * helping priority is an @ref RTEMSGlossaryEligiblePriority
 * "eligible priority".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHelpingScheduler helping scheduler</dt>
 * <dd>
 * A helping scheduler of a @ref RTEMSGlossaryTask "task" is a @ref
 * RTEMSGlossaryScheduler "scheduler" which is a @ref
 * RTEMSGlossaryEligibleScheduler "eligible scheduler" and which is not the
 * @ref RTEMSGlossaryHomeScheduler "home scheduler" of the task. The helping
 * schedulers of a task are numbered in the order in which they became helping
 * schedulers of the task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHeterogeneous heterogeneous</dt>
 * <dd>
 * A multiprocessor computer system composed of dissimilar processors.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHexadecimalLetter hexadecimal letter</dt>
 * <dd>
 * A hexadecimal letter is one of the 12 characters from `a` through `f` and
 * `A` through `F`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHigherPriority higher priority</dt>
 * <dd>
 * A @ref RTEMSGlossaryTask "task" `H` has a higher @ref RTEMSGlossaryPriority
 * "priority" than a task `L`, if task `H` is more important than task `L`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHomeScheduler home scheduler</dt>
 * <dd>
 * The home scheduler of a @ref RTEMSGlossaryTask "task" is a @ref
 * RTEMSGlossaryScheduler "scheduler" which is an @ref
 * RTEMSGlossaryEligibleScheduler "eligible scheduler" and which is assigned to
 * the task during its initialization or explicitly via a directive call such
 * as rtems_task_set_scheduler().
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryHomogeneous homogeneous</dt>
 * <dd>
 * A multiprocessor computer system composed of a single type of processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryIO I/O</dt>
 * <dd>
 * This term is an acronym for Input/Output.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryID ID</dt>
 * <dd>
 * An RTEMS assigned identification tag used to access an active object.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryIDLETask IDLE task</dt>
 * <dd>
 * A special low priority task which assumes control of the CPU when no other
 * task is able to execute.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInactiveObject inactive object</dt>
 * <dd>
 * An inactive object is an object of an @ref RTEMSGlossaryObjectClass
 * "object class" which is not in use. The system takes the object of a create
 * directive from the inactive objects of the object class.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryIneligibleScheduler ineligible scheduler</dt>
 * <dd>
 * An ineligible scheduler of a @ref RTEMSGlossaryTask "task" is a @ref
 * RTEMSGlossaryScheduler "scheduler" which is not an @ref
 * RTEMSGlossaryEligibleScheduler "eligible scheduler".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInitialExtensionSets initial extension sets</dt>
 * <dd>
 * The initial extension sets are a table of @ref RTEMSGlossaryUserExtensions
 * "user extensions". The table is defined by the application configuration for
 * example through the @ref CONFIGURE_INITIAL_EXTENSIONS application
 * configuration option. The initial extension sets cannot be altered during
 * runtime through directive calls. See also @ref
 * RTEMSGlossaryDynamicExtensionSets "dynamic extension sets".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterface interface</dt>
 * <dd>
 * A specification of the methodology used to connect multiple independent
 * subsystems.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInternalAddress internal address</dt>
 * <dd>
 * The address used to access dual-ported memory by the node which owns the
 * memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterrupt interrupt</dt>
 * <dd>
 * A hardware facility that causes the CPU to suspend execution, save its
 * status, and transfer control to a specific location.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterruptLevel interrupt level</dt>
 * <dd>
 * A mask used to by the CPU to determine which pending interrupts should be
 * serviced. If a pending interrupt is below the current interrupt level, then
 * the CPU does not recognize that interrupt.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterruptService interrupt service</dt>
 * <dd>
 * An *interrupt service* consists of an @ref
 * RTEMSGlossaryInterruptServiceRoutine "Interrupt Service Routine" which is
 * called with a user provided argument upon reception of an interrupt service
 * request. The routine is invoked in interrupt context. Interrupt service
 * requests may have a priority and an affinity to a set of processors. An
 * *interrupt service* is a @ref RTEMSGlossarySoftwareComponent
 * "software component".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterruptServiceRoutine Interrupt Service Routine</dt>
 * <dd>
 * An ISR is invoked by the CPU to process a pending interrupt.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryInterruptStack interrupt stack</dt>
 * <dd>
 * The interrupt stack of a processor is the @ref RTEMSGlossaryStack "stack"
 * which the processor uses for interrupt processing.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryISR ISR</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryInterruptServiceRoutine
 * "Interrupt Service Routine".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryISVV ISVV</dt>
 * <dd>
 * This term is an acronym for Independent Software Verification and
 * Validation.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryKernel kernel</dt>
 * <dd>
 * In this document, this term is used as a synonym for executive.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryKeyStreamBuffer key stream buffer</dt>
 * <dd>
 * The buffer of 1024 bytes in which the @ref RTEMSGlossaryArc4randomGenerator
 * "arc4random generator" keeps key stream bytes for its output.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryKiB KiB</dt>
 * <dd>
 * This term is an abbreviation for kibibyte. One KiB is 1024 bytes.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLastInFirstOut Last In First Out</dt>
 * <dd>
 * A discipline for manipulating entries in a data structure. See also @ref
 * RTEMSGlossaryFirstInFirstOut "First In First Out".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLeadingNearMatch leading near match</dt>
 * <dd>
 * A leading near match of a string in another string is a @ref
 * RTEMSGlossaryNearMatch "near match" of the string in the other string whose
 * first character has an index less than the index of the first character of
 * each occurrence of the string in the other string. Where the string does not
 * occur in the other string, each near match is a leading near match.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLeadingPartialMatch leading partial match</dt>
 * <dd>
 * A leading partial match of a string in another string is a @ref
 * RTEMSGlossaryPartialMatch "partial match" of the string in the other string
 * whose first character has an index less than the index of the first
 * character of each occurrence of the string in the other string. Where the
 * string does not occur in the other string, each partial match is a leading
 * partial match.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLIFO LIFO</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryLastInFirstOut
 * "Last In First Out".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLinearTemporalLogic Linear Temporal Logic</dt>
 * <dd>
 * This is a logic that states properties about (possibly infinite) sequences
 * of states.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryList list</dt>
 * <dd>
 * A data structure which allows for dynamic addition and removal of entries.
 * It is not statically limited to a particular size.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLittleEndian little endian</dt>
 * <dd>
 * A data representation scheme in which the bytes composing a numeric value
 * are arranged such that the least significant byte is at the lowest address.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLLVM LLVM</dt>
 * <dd>
 * This term is an acronym for [Low Level Virtual
 * Machine](https://www.llvm.org). The LLVM Project is a collection of modular
 * and reusable compiler and toolchain technologies.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLocal local</dt>
 * <dd>
 * An object which was created with the LOCAL attribute and is accessible only
 * on the node it was created and resides upon. In a single processor
 * configuration, all objects are local.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLocalOperation local operation</dt>
 * <dd>
 * The manipulation of an object which resides on the same node as the calling
 * task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLogicalAddress logical address</dt>
 * <dd>
 * An address used by an application. In a system without memory management,
 * logical addresses will equal physical addresses.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLooselyCoupled loosely-coupled</dt>
 * <dd>
 * A multiprocessor configuration where shared memory is not used for
 * communication.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLowerPriority lower priority</dt>
 * <dd>
 * A @ref RTEMSGlossaryTask "task" `L` has a lower @ref RTEMSGlossaryPriority
 * "priority" than a task `H`, if task `L` is less important than task `H`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLowercaseLetter lowercase letter</dt>
 * <dd>
 * A lowercase letter is one of the 26 characters from `a` through `z`. A
 * lowercase letter corresponds to the @ref RTEMSGlossaryUppercaseLetter
 * "uppercase letter" at the same position of the alphabet.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLowercaseValue lowercase value</dt>
 * <dd>
 * The lowercase value of a byte is the value of the byte as type `unsigned
 * char`, where an @ref RTEMSGlossaryUppercaseLetter "uppercase letter" is
 * first converted to the corresponding @ref RTEMSGlossaryLowercaseLetter
 * "lowercase letter".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryLTL LTL</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryLinearTemporalLogic
 * "Linear Temporal Logic".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMajorNumber major number</dt>
 * <dd>
 * The index of a device driver in the @ref RTEMSGlossaryDeviceDriverTable
 * "Device Driver Table".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryManager manager</dt>
 * <dd>
 * A group of related RTEMS' directives which provide access and control over
 * resources.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMCS MCS</dt>
 * <dd>
 * This term is an acronym for Mellor-Crummey Scott.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMemoryManagementUnit Memory Management Unit</dt>
 * <dd>
 * This term defines a hardware unit which translates virtual addresses to
 * physical addresses and which controls the access rights and the memory
 * attributes of address ranges.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMemoryPool memory pool</dt>
 * <dd>
 * Used interchangeably with heap.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMessage message</dt>
 * <dd>
 * A sixteen byte entity used to communicate between tasks. Messages are sent
 * to message queues and stored in message buffers.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMessageBuffer message buffer</dt>
 * <dd>
 * A block of memory used to store messages.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMessageQueue message queue</dt>
 * <dd>
 * An RTEMS object used to synchronize and communicate between tasks by
 * transporting messages between sending and receiving tasks.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMessageQueueControlBlock Message Queue Control Block</dt>
 * <dd>
 * A data structure associated with each message queue used by RTEMS to manage
 * that message queue.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMiB MiB</dt>
 * <dd>
 * This term is an abbreviation for mebibyte. One MiB is 1048576 bytes.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMinorNumber minor number</dt>
 * <dd>
 * A numeric value passed to a device driver, the exact usage of which is
 * driver dependent.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMMU MMU</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryMemoryManagementUnit
 * "Memory Management Unit".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMode mode</dt>
 * <dd>
 * An entry in a task's control block that is used to determine if the task
 * allows preemption, timeslicing, processing of signals, and the interrupt
 * disable level used by the task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMPCI MPCI</dt>
 * <dd>
 * This term is an acronym for @ref
 * RTEMSGlossaryMultiprocessorCommunicationsInterfaceLayer
 * "Multiprocessor Communications Interface Layer".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMrsP MrsP</dt>
 * <dd>
 * This term is an acronym for Multiprocessor Resource-Sharing Protocol.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMultiprocessing multiprocessing</dt>
 * <dd>
 * The simultaneous execution of two or more processes by a multiple processor
 * computer system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMultiprocessor multiprocessor</dt>
 * <dd>
 * A computer with multiple CPUs available for executing applications.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMultiprocessorCommunicationsInterfaceLayer Multiprocessor Communications Interface Layer</dt>
 * <dd>
 * A set of user-provided routines which enable the nodes in a multiprocessor
 * system to communicate with one another.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMultiprocessorConfigurationTable Multiprocessor Configuration Table</dt>
 * <dd>
 * The data structure defining the characteristics of the multiprocessor target
 * system with which RTEMS will communicate.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMultitasking multitasking</dt>
 * <dd>
 * The alternation of execution amongst a group of processes on a single CPU. A
 * scheduling algorithm is used to determine which process executes at which
 * time.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryMutualExclusion mutual exclusion</dt>
 * <dd>
 * A term used to describe the act of preventing other tasks from accessing a
 * resource simultaneously.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNearMatch near match</dt>
 * <dd>
 * A near match of a string in another string is a sequence of characters in
 * the other string which has the length of the string and which differs from
 * the string in exactly one character.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNested nested</dt>
 * <dd>
 * A term used to describe an @ref RTEMSGlossaryASR "ASR" that occurs during
 * another ASR or an @ref RTEMSGlossaryISR "ISR" that occurs during another
 * ISR.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNoOperationFunction no-operation function</dt>
 * <dd>
 * A *no-operation function* is a function which has no side-effects and just
 * returns to the caller with no return value or a default return value.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNode node</dt>
 * <dd>
 * A term used to reference a processor running RTEMS in a multiprocessor
 * system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNonExistent non-existent</dt>
 * <dd>
 * The state occupied by an uncreated or deleted task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNTP NTP</dt>
 * <dd>
 * This term is an acronym for [Network Time
 * Protocol](https://en.wikipedia.org/wiki/Network_Time_Protocol).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNUMA NUMA</dt>
 * <dd>
 * This term is an acronym for Non-Uniform Memory Access.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryNumericCoprocessor numeric coprocessor</dt>
 * <dd>
 * A component used in computer systems to enhance performance in
 * mathematically intensive situations. It is typically viewed as a logical
 * extension of the primary processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryOBC OBC</dt>
 * <dd>
 * This term is an acronym for On-Board Computer.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObject object</dt>
 * <dd>
 * In this document, this term is used to refer collectively to tasks, timers,
 * message queues, partitions, regions, semaphores, ports, and rate monotonic
 * periods. All RTEMS objects have IDs and user-assigned names.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObjectAllocationCount object allocation count</dt>
 * <dd>
 * The object allocation count is the number of @ref RTEMSGlossaryObject
 * "objects" of one kind which the application configuration specifies. In an
 * unlimited objects configuration, the system allocates the objects of this
 * kind in units of this number. Otherwise, it is the maximum number of objects
 * of this kind. In an unlimited objects configuration, a valid object
 * allocation count is greater than zero. Otherwise, it is greater than or
 * equal to zero. In both cases, it is less than or equal to 65535.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObjectClass object class</dt>
 * <dd>
 * An object class is the set of all @ref RTEMSGlossaryObject "objects" of one
 * kind, such as the tasks or the timers. The application configuration defines
 * the maximum number of objects of each object class.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObjectIndex object index</dt>
 * <dd>
 * The object index is the part of an @ref RTEMSGlossaryID "ID" which selects
 * an object of its @ref RTEMSGlossaryObjectClass "object class". It ranges
 * from 1 to 65535, so an object class contains at most 65535 objects.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObjectLookup object lookup</dt>
 * <dd>
 * An object lookup is the search of an object of an @ref
 * RTEMSGlossaryObjectClass "object class" by its @ref RTEMSGlossaryID "ID". A
 * successful object lookup returns the object with interrupts disabled on the
 * processor which performs the lookup.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryObjectOriented object-oriented</dt>
 * <dd>
 * A term used to describe systems with common mechanisms for utilizing a
 * variety of entities. Object-oriented systems shield the application from
 * implementation details.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryOMIP OMIP</dt>
 * <dd>
 * This term is an acronym for O(m) Independence-Preserving Protocol. OMIP is a
 * generalization of the @ref RTEMSGlossaryPriorityInheritance
 * "priority inheritance" locking protocol to clustered scheduling. The `m`
 * denotes the number of processors in the system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryOpenMP OpenMP</dt>
 * <dd>
 * This term is an acronym for [Open
 * Multi-Processing](https://www.openmp.org/).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryOperatingSystem operating system</dt>
 * <dd>
 * The software which controls all the computer's resources and provides the
 * base upon which application programs can be written.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryOverhead overhead</dt>
 * <dd>
 * The portion of the CPUs processing power consumed by the operating system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPacket packet</dt>
 * <dd>
 * A buffer which contains the messages passed between nodes in a
 * multiprocessor system. A packet is the contents of an envelope.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPartialMatch partial match</dt>
 * <dd>
 * A partial match of a string in another string is an occurrence of a proper
 * non-empty prefix of the string in the other string which shares no character
 * with an occurrence of the string in the other string.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPartition partition</dt>
 * <dd>
 * This term has two definitions:
 *
 * 1. A partition is an RTEMS object which is used to allocate and deallocate
 *    fixed size blocks of memory from an dynamically specified area of memory.
 *
 * 2. A @ref RTEMSGlossaryCluster "cluster" with a cardinality of one is a
 *    partition.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPartitionControlBlock Partition Control Block</dt>
 * <dd>
 * A data structure associated with each partition used by RTEMS to manage that
 * partition.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPCB PCB</dt>
 * <dd>
 * This term is an acronym for Period Control Block.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPending pending</dt>
 * <dd>
 * A term used to describe a task blocked waiting for an event, message,
 * semaphore, or signal.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPeriodicTask periodic task</dt>
 * <dd>
 * A task which must execute at regular intervals and comply with a hard
 * deadline.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPhysicalAddress physical address</dt>
 * <dd>
 * The actual hardware address of a resource.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPoll poll</dt>
 * <dd>
 * A mechanism used to determine if an event has occurred by periodically
 * checking for a particular status. Typical events include arrival of data,
 * completion of an action, and errors.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPool pool</dt>
 * <dd>
 * A collection from which resources are allocated.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPortability portability</dt>
 * <dd>
 * A term used to describe the ease with which software can be rehosted on
 * another computer.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPOSIX POSIX</dt>
 * <dd>
 * This term is an acronym for [Portable Operating System
 * Interface](https://en.wikipedia.org/wiki/POSIX).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPosting posting</dt>
 * <dd>
 * The act of sending an event, message, semaphore, or signal to a task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPPS PPS</dt>
 * <dd>
 * This term is an acronym for
 * [Pulse-Per-Second](https://en.wikipedia.org/wiki/Pulse-per-second_signal).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPreempt preempt</dt>
 * <dd>
 * The act of forcing a task to relinquish the processor and dispatching to
 * another task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPriority priority</dt>
 * <dd>
 * The priority is a mechanism used to represent the relative importance of an
 * element in a set of items.
 *
 * For example, @ref RTEMSGlossaryRTEMS "RTEMS" uses @ref
 * RTEMSGlossaryTaskPriority "task priorities" to determine which @ref
 * RTEMSGlossaryTask "task" should execute on a processor. In RTEMS, priorities
 * are represented by non-negative integers.
 *
 * For the Classic @ref RTEMSGlossaryAPI "API", if a numerical priority value
 * `A` is greater than a numerical priority value `B`, then `A` expresses a
 * @ref RTEMSGlossaryLowerPriority "lower priority" than `B`. If a numerical
 * priority value `C` is less than a numerical priority value `D`, then `C`
 * expresses a @ref RTEMSGlossaryHigherPriority "higher priority" than `D`.
 *
 * For the @ref RTEMSGlossaryPOSIX "POSIX" API, if a numerical priority value
 * `R` is less than a numerical priority value `S`, then `R` expresses a lower
 * priority than `S`. If a numerical priority value `T` is greater than a
 * numerical priority value `U`, then `T` expresses a higher priority than `U`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPriorityBoosting priority boosting</dt>
 * <dd>
 * A simple approach to extend the priority inheritance protocol for clustered
 * scheduling is priority boosting. In case a mutex is owned by a task of
 * another cluster, then the priority of the owner task is raised to an
 * artificially high priority. This approach is not used in RTEMS, see also
 * @ref RTEMSGlossaryOMIP "OMIP".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPriorityInheritance priority inheritance</dt>
 * <dd>
 * An algorithm that calls for the lower priority task holding a resource to
 * have its priority increased to that of the highest priority task blocked
 * waiting for that resource. This avoids the problem of priority inversion.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPriorityInversion priority inversion</dt>
 * <dd>
 * A form of indefinite postponement which occurs when a high priority tasks
 * requests access to shared resource currently allocated to low priority task.
 * The high priority task must block until the low priority task releases the
 * resource.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryProcessingUnit Processing Unit</dt>
 * <dd>
 * This term denotes a function which executes software [@ref
 * RTEMSGlossaryRefStdEcssESt40cRev1
 * "ECSS-E-ST-40C Rev.1, Space engineering - Software"]. A processing unit is
 * for example a core of a @ref RTEMSGlossaryCentralProcessingUnit
 * "Central Processing Unit", a digital signal processor or an emulator.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryProcessorUtilization processor utilization</dt>
 * <dd>
 * The percentage of processor time used by a task or a set of tasks.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryProlepticGregorianCalendar proleptic Gregorian calendar</dt>
 * <dd>
 * The proleptic Gregorian calendar extends the Gregorian calendar to the dates
 * before its introduction in 1582. A year divisible by four is a leap year,
 * except a year divisible by 100 and not divisible by 400.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryProxy proxy</dt>
 * <dd>
 * An RTEMS control structure used to represent, on a remote node, a task which
 * must block as part of a remote operation.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryProxyControlBlock Proxy Control Block</dt>
 * <dd>
 * A data structure associated with each proxy used by RTEMS to manage that
 * proxy.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPTCB PTCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryPartitionControlBlock
 * "Partition Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPU PU</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryProcessingUnit
 * "Processing Unit".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPunctuationCharacter punctuation character</dt>
 * <dd>
 * A punctuation character is one of the 32 characters with a value from `0x21`
 * through `0x2F`, from `0x3A` through `0x40`, from `0x5B` through `0x60`, or
 * from `0x7B` through `0x7E`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryPXCB PXCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryProxyControlBlock
 * "Proxy Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryQCB QCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryMessageQueueControlBlock
 * "Message Queue Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryQuantum quantum</dt>
 * <dd>
 * The application defined unit of time in which the processor is allocated.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryQueue queue</dt>
 * <dd>
 * Alternate term for message queue.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReadyTask ready task</dt>
 * <dd>
 * A task occupies this state when it is available to be given control of a
 * processor. A ready task has no processor assigned. The scheduler decided
 * that other tasks are currently more important. A task that is ready to
 * execute and has a processor assigned is called scheduled.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRealPriority real priority</dt>
 * <dd>
 * Each @ref RTEMSGlossaryTask "task" has exactly one real priority. The real
 * priority is always with respect to the @ref RTEMSGlossaryHomeScheduler
 * "home scheduler" of a task. It is defined during task initialization. It may
 * be changed by directives such as rtems_task_set_priority() and
 * rtems_task_set_scheduler(). The real priority is the foundation of the @ref
 * RTEMSGlossaryCurrentPriority "current priority".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRealTime real-time</dt>
 * <dd>
 * A term used to describe systems which are characterized by requiring
 * deterministic response times to external stimuli. The external stimuli
 * require that the response occur at a precise time or the response is
 * incorrect.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReentrant reentrant</dt>
 * <dd>
 * A term used to describe routines which do not modify themselves or global
 * variables.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefinement refinement</dt>
 * <dd>
 * A *refinement* is a relationship between a specification and its
 * implementation as code.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRegion region</dt>
 * <dd>
 * An RTEMS object which is used to allocate and deallocate variable size
 * blocks of memory from a dynamically specified area of memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRegionControlBlock Region Control Block</dt>
 * <dd>
 * A data structure associated with each region used by RTEMS to manage that
 * region.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRegisters registers</dt>
 * <dd>
 * Registers are locations physically located within a component, typically
 * used for device control or general purpose storage.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReification reification</dt>
 * <dd>
 * Another term used to denote @ref RTEMSGlossaryRefinement "refinement".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReleaseLabel release label</dt>
 * <dd>
 * This term refers to a string which identifies a build of the RTEMS sources
 * together with the version numbers. The text after the first `-` character of
 * the `revision` option of a `VERSION` file sets it. Where this text is absent
 * or is `not-released`, the build sets the release label to the hash of the
 * Git commit of the sources. The build appends `-modified` where a tracked
 * file of the work tree has a change. Where the sources reside in no Git work
 * tree, the build sets it to `not-released`.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRemote remote</dt>
 * <dd>
 * Any object that does not reside on the local node.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRemoteOperation remote operation</dt>
 * <dd>
 * The manipulation of an object which does not reside on the same node as the
 * calling task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReqIF ReqIF</dt>
 * <dd>
 * This term is an acronym for [Requirements Interchange
 * Format](https://www.omg.org/spec/ReqIF/About-ReqIF/).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReseedCount reseed count</dt>
 * <dd>
 * The count of bytes which the @ref RTEMSGlossaryArc4randomGenerator
 * "arc4random generator" may produce before it takes the next @ref
 * RTEMSGlossaryArc4randomSeed "arc4random seed". The generator sets it to a
 * random value at each seed, so that the reseed interval is not predictable.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryResource resource</dt>
 * <dd>
 * A hardware or software entity to which access must be controlled.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryResume resume</dt>
 * <dd>
 * Removing a task from the suspend state. If the task's state is ready
 * following a call to the `rtems_task_resume` directive, then the task is
 * available for scheduling.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReturnCode return code</dt>
 * <dd>
 * This term has the same meaning as @ref RTEMSGlossaryStatusCode
 * "status code".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryReturnValue return value</dt>
 * <dd>
 * The value returned by a function. A return value may be a @ref
 * RTEMSGlossaryStatusCode "status code".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRNCB RNCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryRegionControlBlock
 * "Region Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRoundRobin round-robin</dt>
 * <dd>
 * A task scheduling discipline in which tasks of equal priority are executed
 * in the order in which they are made ready.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRS232 RS-232</dt>
 * <dd>
 * A standard for serial communications.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRTEMS RTEMS</dt>
 * <dd>
 * This term is an acronym for Real-Time Executive for Multiprocessor Systems.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRTEMSCounter RTEMS counter</dt>
 * <dd>
 * The free-running counter which the CPU port provides. The
 * rtems_counter_read() directive returns its value. The
 * rtems_counter_frequency() directive returns its frequency in Hz.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRTEMSEpoch RTEMS epoch</dt>
 * <dd>
 * The RTEMS epoch is a point in time. It is 1988-01-01T00:00:00Z in [ISO
 * 8601](https://en.wikipedia.org/wiki/ISO_8601) time format.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRTEMSWorkspace RTEMS Workspace</dt>
 * <dd>
 * The RTEMS Workspace is the @ref RTEMSGlossaryHeap "heap" from which the
 * system allocates the memory of its objects, task stacks and message buffers.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRunning running</dt>
 * <dd>
 * The state of a rate monotonic timer while it is being used to delineate a
 * period. The timer exits this state by either expiring or being canceled.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryScenario scenario</dt>
 * <dd>
 * In the context of formal verification, in a setting that involves many
 * concurrent tasks that interleave in arbitrary ways, a scenario describes a
 * single specific possible interleaving. One interpretation of the behaviour
 * of a concurrent system is the set of all its scenarios.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySchedulable schedulable</dt>
 * <dd>
 * A set of tasks which can be guaranteed to meet their deadlines based upon a
 * specific scheduling algorithm.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySchedule schedule</dt>
 * <dd>
 * The process of choosing which task should next enter the executing state.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryScheduledTask scheduled task</dt>
 * <dd>
 * A task is scheduled if it is allowed to execute and has a processor
 * assigned. Such a task executes currently on a processor or is about to start
 * execution. A task about to start execution it is an heir task on exactly one
 * processor in the system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryScheduler scheduler</dt>
 * <dd>
 * A scheduler or scheduling algorithm allocates processors to a subset of its
 * set of ready tasks. So it manages access to the processor resource. Various
 * algorithms exist to choose the tasks allowed to use a processor out of the
 * set of ready tasks. One method is to assign each task a priority number and
 * assign the tasks with the lowest priority number to one processor of the set
 * of processors owned by a scheduler instance.
 *
 * A scheduler is either an @ref RTEMSGlossaryEligibleScheduler
 * "eligible scheduler" or a @ref RTEMSGlossaryIneligibleScheduler
 * "ineligible scheduler" for a task. An @ref RTEMSGlossaryEligibleScheduler
 * "eligible scheduler" is either the @ref RTEMSGlossaryHomeScheduler
 * "home scheduler" or a @ref RTEMSGlossaryHelpingScheduler "helping scheduler"
 * for a task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySchedulerInstance scheduler instance</dt>
 * <dd>
 * A scheduler instance is a scheduling algorithm with a corresponding context
 * to store its internal state. Each processor in the system is owned by at
 * most one scheduler instance. The processor to scheduler instance assignment
 * is determined at application configuration time. See <a
 * href="@rtemsdocs/c-user/config/scheduler-clustered.html#clustered-scheduler-configuration">Clustered
 * Scheduler Configuration</a>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySchedulerNameStringRepresentation scheduler name string representation</dt>
 * <dd>
 * A scheduler name string representation of the name of a @ref
 * RTEMSGlossarySchedulerInstance "scheduler instance" is a sequence of at most
 * four characters. The character at position i of the sequence, counted from
 * zero and converted to an unsigned 8-bit value, is the byte i of the name.
 * The byte zero is the most significant byte of the name. A byte of the name
 * without a character in the sequence is zero.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySearchArea search area</dt>
 * <dd>
 * The search area of a call to memchr() is the sequence of bytes which lie in
 * the first n bytes of the memory area referenced by the s parameter and in
 * the object which contains this memory area.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySearchName search name</dt>
 * <dd>
 * The search name of a call to getenv() is the sequence of the characters of
 * the string referenced by the name parameter which precede its first equals
 * sign. Where the string contains no equals sign, the search name is the
 * sequence of all characters of the string.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySegments segments</dt>
 * <dd>
 * Variable sized memory blocks allocated from a region.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySemantics semantics</dt>
 * <dd>
 * This term refers to the meaning of text or utterances in some language. In a
 * software engineering context these will be programming, modelling or
 * specification languages.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySemaphore semaphore</dt>
 * <dd>
 * An RTEMS object which is used to synchronize tasks and provide mutually
 * exclusive access to resources.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySemaphoreControlBlock Semaphore Control Block</dt>
 * <dd>
 * A data structure associated with each semaphore used by RTEMS to manage that
 * semaphore.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySharedMemory shared memory</dt>
 * <dd>
 * Memory which is accessible by multiple nodes in a multiprocessor system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySignal signal</dt>
 * <dd>
 * An RTEMS provided mechanism to communicate asynchronously with a task. Upon
 * reception of a signal, the @ref RTEMSGlossaryASR "ASR" of the receiving task
 * will be invoked.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySignalSet signal set</dt>
 * <dd>
 * A thirty-two bit entity which is used to represent a task's collection of
 * pending signals and the signals sent to a task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySignedBinaryTime signed binary time</dt>
 * <dd>
 * A time in seconds as a signed 64-bit fixed-point number with 32 fractional
 * bits.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySIS SIS</dt>
 * <dd>
 * This term is an acronym for Simple Instruction Simulator. The SIS is a @ref
 * RTEMSGlossarySPARC "SPARC" V7/V8 and RISC-V RV32IMACFD @ref
 * RTEMSGlossaryTargetArchitecture "target architecture" simulator.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySMCB SMCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossarySemaphoreControlBlock
 * "Semaphore Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySMP SMP</dt>
 * <dd>
 * This term is an acronym for Symmetric Multiprocessing.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySMPBarriers SMP barriers</dt>
 * <dd>
 * The @ref RTEMSGlossarySMP "SMP" barriers ensure that a defined set of
 * independent threads of execution on a set of processors reaches a common
 * synchronization point in time. They are implemented using atomic operations.
 * Currently a sense barrier is used in RTEMS.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySMPLocks SMP locks</dt>
 * <dd>
 * The @ref RTEMSGlossarySMP "SMP" locks ensure mutual exclusion on the lowest
 * level and are a replacement for the sections of disabled interrupts.
 * Interrupts are usually disabled while holding an SMP lock. They are
 * implemented using atomic operations. Currently a ticket lock is used in
 * RTEMS.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySoftRealTimeSystem soft real-time system</dt>
 * <dd>
 * A real-time system in which a missed deadline does not compromise the
 * integrity of the system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySoftwareComponent software component</dt>
 * <dd>
 * This term is defined by the @ref RTEMSGlossaryECSS "ECSS" standard
 * ECSS-E-ST-40C in clause 3.2.28 as a "part of a software system". For this
 * project a *software component* shall be any of the following items and
 * nothing else:
 *
 * - @ref RTEMSGlossarySoftwareUnit "software unit"
 *
 * - explicitly defined @ref RTEMSGlossaryELF "ELF" symbol in a @ref
 *   RTEMSGlossarySourceCode "source code" file
 *
 * - @ref RTEMSGlossaryAssemblerLanguage "assembler language" data in a source
 *   code file
 *
 * - @ref RTEMSGlossaryCLanguage "C language" object with static storage
 *   duration
 *
 * - C language object with thread-local storage duration
 *
 * - @ref RTEMSGlossaryThread "thread"
 *
 * - @ref RTEMSGlossaryInterruptService "interrupt service"
 *
 * - collection of *software components* (this is a software architecture
 *   element)
 *
 * Please note that explicitly defined ELF symbols and assembler language data
 * are considered a software component only if they are defined in a @ref
 * RTEMSGlossarySourceCode "source code" file. For example, this rules out
 * symbols and data generated as side-effects by the toolchain (compiler,
 * assembler, linker) such as jump tables, linker trampolines, exception frame
 * information, etc.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySoftwareItem software item</dt>
 * <dd>
 * This term has the same meaning as @ref RTEMSGlossarySoftwareProduct
 * "software product".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySoftwareProduct software product</dt>
 * <dd>
 * The *software product* is the @ref RTEMSGlossaryRTEMS "RTEMS" real-time
 * operating system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySoftwareUnit software unit</dt>
 * <dd>
 * This term is defined by the @ref RTEMSGlossaryECSS "ECSS" standard
 * ECSS-E-ST-40C in clause 3.2.24 as a "separately compilable piece of source
 * code". For this project a *software unit* shall be any of the following
 * items and nothing else:
 *
 * - @ref RTEMSGlossaryAssemblerLanguage "assembler language" function in a
 *   @ref RTEMSGlossarySourceCode "source code" file
 *
 * - @ref RTEMSGlossaryCLanguage "C language" function (external and internal
 *   linkage)
 *
 * A *software unit* is a @ref RTEMSGlossarySoftwareComponent
 * "software component".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySourceCode source code</dt>
 * <dd>
 * This project uses the *source code* definition of the [Linux Information
 * Project](http://www.linfo.org/source_code.html): "Source code (also referred
 * to as source or code) is the version of software as it is originally written
 * (i.e., typed into a computer) by a human in plain text (i.e., human readable
 * alphanumeric characters)."
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySPARC SPARC</dt>
 * <dd>
 * This term is an acronym for [Scalable Processor
 * ARChitecture](https://en.wikipedia.org/wiki/SPARC). See also @ref
 * RTEMSGlossaryTargetArchitecture "target architecture".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySporadicTask sporadic task</dt>
 * <dd>
 * A task which executes at irregular intervals and must comply with a hard
 * deadline. A minimum period of time between successive iterations of the task
 * can be guaranteed.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStack stack</dt>
 * <dd>
 * A data structure that is managed using a @ref RTEMSGlossaryLastInFirstOut
 * "Last In First Out" (@ref RTEMSGlossaryLIFO "LIFO") discipline. Each task
 * has a stack associated with it which is used to store return information and
 * local variables.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStackCheckerPatternArea stack checker pattern area</dt>
 * <dd>
 * The stack checker pattern area of a @ref RTEMSGlossaryStack "stack" is the
 * end of the @ref RTEMSGlossaryAllocatedStackArea "allocated stack area" in
 * the direction of stack growth. The stack checker writes a pattern to it. A
 * stack checker pattern area which no longer holds the pattern indicates a
 * stack overflow. The area exists only where the application configuration
 * option @ref CONFIGURE_STACK_CHECKER_ENABLED is defined.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStackPointer stack pointer</dt>
 * <dd>
 * The stack pointer of a @ref RTEMSGlossaryTask "task" is the address of the
 * top of the @ref RTEMSGlossaryStack "stack" of the task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStatusCode status code</dt>
 * <dd>
 * A status code indicates the completion status of an operation. For example
 * most RTEMS directives return a status code through the @ref
 * RTEMSGlossaryReturnValue "return value" to indicate a successful operation
 * or error conditions.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStopIndex stop index</dt>
 * <dd>
 * The stop index of two arrays is the first index at which the bytes of the
 * arrays differ in their @ref RTEMSGlossaryLowercaseValue "lowercase value",
 * or at which both arrays hold a null byte.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStringPrefix string prefix</dt>
 * <dd>
 * The string prefix of at most n characters of a sequence of characters
 * consists of the first n characters of the sequence. Where the sequence has
 * fewer than n characters, the string prefix is the whole sequence. The
 * characters of a string precede its null character, so the string prefix of a
 * string contains neither the null character nor a character which follows it.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryStrongAPA Strong APA</dt>
 * <dd>
 * Strong APA is a specialization of @ref RTEMSGlossaryAPA "APA". Schedulers
 * which implement strong APA recursively searches for a processor in the @ref
 * RTEMSGlossaryThread "thread"'s affinity set, whenever a thread becomes ready
 * for execution, followed by the processors in the affinity set of threads
 * that are assigned the processor present in the ready thread's affinity set.
 * This is done to find a thread to processor mapping that does not violate the
 * priority ordering and to provide a thread to processor mapping with a higher
 * total priority of the threads allocated a processor. Similar analysis is
 * done when a thread blocks. See also [@ref
 * RTEMSGlossaryRefResearchCerqueira2014Lpa
 * "Linux’s Processor Affinity API, Refined: Shifting Real-Time Tasks towards Higher Schedulability"].
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySubjectSequence subject sequence</dt>
 * <dd>
 * The subject sequence of a string which a conversion function converts to an
 * integer is the longest initial subsequence of the string after its leading
 * white-space characters which has the expected form. It consists of an
 * optional plus or minus sign, an optional prefix, and a nonempty sequence of
 * digits of the base.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySuspend suspend</dt>
 * <dd>
 * A term used to describe a task that is not competing for the CPU because it
 * has had a `rtems_task_suspend` directive.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySynchronous synchronous</dt>
 * <dd>
 * Related in order or timing to other occurrences in the system.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySystemCall system call</dt>
 * <dd>
 * In this document, this is used as an alternate term for directive.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySystemTerminationProcedure system termination procedure</dt>
 * <dd>
 * This term refers to the actions of the system which terminate the system.
 * The procedure disables the maskable interrupts of the executing processor,
 * invokes the fatal extensions, and does not return.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossarySystemOnChip system-on-chip</dt>
 * <dd>
 * This project uses the [system on a chip definition of
 * Wikipedia](https://en.wikipedia.org/wiki/System_on_a_chip): "A system on a
 * chip or system-on-chip is an integrated circuit that integrates most or all
 * components of a computer or other electronic system."
 *
 * Systems on a chip are @ref RTEMSGlossaryTarget "target" systems for
 * applications using @ref RTEMSGlossaryRTEMS "RTEMS".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTarget target</dt>
 * <dd>
 * The system on which the application will ultimately execute.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTargetArchitecture target architecture</dt>
 * <dd>
 * The target architecture is the instruction set architecture (ISA) of the
 * @ref RTEMSGlossaryTarget "target". Some RTEMS features depend on the target
 * architecture. For the details consult the *RTEMS CPU Architecture
 * Supplement*.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTAS TAS</dt>
 * <dd>
 * This term is an acronym for Test-And-Set.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTask task</dt>
 * <dd>
 * This project uses the [thread definition of
 * Wikipedia](<https://en.wikipedia.org/wiki/Thread_(computing)>): "a thread of
 * execution is the smallest sequence of programmed instructions that can be
 * managed independently by a scheduler, which is typically a part of the
 * operating system."
 *
 * It consists normally of a set of registers and a stack. The scheduler
 * assigns processors to a subset of the ready tasks. The terms task and @ref
 * RTEMSGlossaryThread "thread" are synonym in RTEMS. The term task is used
 * throughout the Classic @ref RTEMSGlossaryAPI "API", however, internally in
 * the operating system implementation and the @ref RTEMSGlossaryPOSIX "POSIX"
 * API the term thread is used.
 *
 * A *task* is a @ref RTEMSGlossarySoftwareComponent "software component".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskControlBlock Task Control Block</dt>
 * <dd>
 * A data structure associated with each task used by RTEMS to manage that
 * task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskEntry task entry</dt>
 * <dd>
 * The task entry is invoked to execute the task's job. Before the task entry
 * is invoked, the thread begin @ref RTEMSGlossaryUserExtensions
 * "user extensions" run in the context of the task. After the return of the
 * task entry, the thread exitted user extensions run in the context of the
 * task. The first user initialization task performs the @ref
 * RTEMSGlossaryGlobalConstruction "global construction" after running the
 * thread begin extensions and before the task entry is invoked. See also
 * rtems_task_start().
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskMigration task migration</dt>
 * <dd>
 * Task migration happens in case a task stops execution on one processor and
 * resumes execution on another processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskPriority task priority</dt>
 * <dd>
 * A task @ref RTEMSGlossaryPriority "priority" of a @ref RTEMSGlossaryTask
 * "task" determines its importance relative to other tasks.
 *
 * The scheduler use task priorities to determine which @ref
 * RTEMSGlossaryReadyTask "ready task" gets a processor allocated, see @ref
 * RTEMSGlossaryScheduledTask "scheduled task". The @ref
 * RTEMSGlossaryEligiblePriority "eligible priorities" of a task define the
 * position of the task in a @ref RTEMSGlossaryWaitQueue "wait queue" which
 * uses the priority discipline. Each task has at least the @ref
 * RTEMSGlossaryRealPriority "real priority".
 *
 * Task priorities are used in @ref RTEMSGlossaryWaitQueue "wait queues" which
 * use the priority discipline to determine the dequeueing order of tasks.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskProcessorAffinity task processor affinity</dt>
 * <dd>
 * The set of processors on which a task is allowed to execute.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTaskSwitch task switch</dt>
 * <dd>
 * Alternate terminology for context switch. Taking control of the processor
 * from one task and given to another.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTCB TCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryTaskControlBlock
 * "Task Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryThread thread</dt>
 * <dd>
 * This term has the same meaning as @ref RTEMSGlossaryTask "task".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryThreadDispatch thread dispatch</dt>
 * <dd>
 * The thread dispatch transfers control of the processor from the currently
 * executing thread to the heir thread of the processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryThreadSwitchIn thread switch in</dt>
 * <dd>
 * This term refers to the actions of the system for a thread which starts
 * executing on a processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryThreadSwitchOut thread switch out</dt>
 * <dd>
 * This term refers to the actions of the system for a thread which is about to
 * stop executing on a processor.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTick tick</dt>
 * <dd>
 * The basic unit of time used by RTEMS. It is a user-configurable number of
 * microseconds. The current tick expires when a clock tick directive is
 * invoked.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTightlyCoupled tightly-coupled</dt>
 * <dd>
 * A multiprocessor configuration system which communicates via shared memory.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTimeout timeout</dt>
 * <dd>
 * An argument provided to a number of directives which determines the maximum
 * length of time an application task is willing to wait to acquire the
 * resource if it is not immediately available.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTimer timer</dt>
 * <dd>
 * An RTEMS object used to invoke subprograms at a later time.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTimerControlBlock Timer Control Block</dt>
 * <dd>
 * A data structure associated with each timer used by RTEMS to manage that
 * timer.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTimeslice timeslice</dt>
 * <dd>
 * The application defined unit of time in which the processor is allocated.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTimeslicing timeslicing</dt>
 * <dd>
 * A task scheduling discipline in which tasks of equal priority are executed
 * for a specific period of time before being preempted by another task.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTLS TLS</dt>
 * <dd>
 * This term is an acronym for Thread-Local Storage [@ref
 * RTEMSGlossaryRefResearchDrepper2013Tls
 * "ELF Handling For Thread-Local Storage"]. TLS is available in @ref
 * RTEMSGlossaryC11 "C11" and @ref RTEMSGlossaryCXX11 "C++11". The support for
 * TLS depends on the CPU port [@ref RTEMSGlossaryRefRtemsCpu
 * "RTEMS CPU Architecture Supplement"].
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTMCB TMCB</dt>
 * <dd>
 * This term is an acronym for @ref RTEMSGlossaryTimerControlBlock
 * "Timer Control Block".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTransientOverload transient overload</dt>
 * <dd>
 * A temporary rise in system activity which may cause deadlines to be missed.
 * Rate Monotonic Scheduling can be used to determine if all deadlines will be
 * met under transient overload.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryTTAS TTAS</dt>
 * <dd>
 * This term is an acronym for Test and Test-And-Set.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUnixEpoch Unix epoch</dt>
 * <dd>
 * The Unix epoch is a point in time. It is 1970-01-01T00:00:00Z in [ISO
 * 8601](https://en.wikipedia.org/wiki/ISO_8601) time format.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUnlimitedMode unlimited mode</dt>
 * <dd>
 * An @ref RTEMSGlossaryObjectClass "object class" is in unlimited mode, if the
 * application defines its maximum number of objects through
 * rtems_resource_unlimited(). In unlimited mode, the system extends the object
 * class by an @ref RTEMSGlossaryAllocationBlock "allocation block" when it has
 * no @ref RTEMSGlossaryInactiveObject "inactive object".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUppercaseLetter uppercase letter</dt>
 * <dd>
 * An uppercase letter is one of the 26 characters from `A` through `Z`. An
 * uppercase letter corresponds to the @ref RTEMSGlossaryLowercaseLetter
 * "lowercase letter" at the same position of the alphabet.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUsedBlock used block</dt>
 * <dd>
 * A used block is a memory area of a @ref RTEMSGlossaryHeap "heap" which an
 * allocation returned and which no free released.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUsedStackArea used stack area</dt>
 * <dd>
 * The used stack area of a @ref RTEMSGlossaryStack "stack" is the part of the
 * @ref RTEMSGlossaryAllocatedStackArea "allocated stack area" from its begin
 * to the current @ref RTEMSGlossaryStackPointer "stack pointer". The begin is
 * the end of the @ref RTEMSGlossaryAllocatedStackArea "allocated stack area"
 * opposite to the direction of stack growth.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUserExtensionTable User Extension Table</dt>
 * <dd>
 * A table which contains the entry points for each user extensions.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUserExtensions user extensions</dt>
 * <dd>
 * User extensions are software routines provided by the application to enhance
 * the functionality of RTEMS. An active user extension is either in the @ref
 * RTEMSGlossaryInitialExtensionSets "initial extension sets" or the @ref
 * RTEMSGlossaryDynamicExtensionSets "dynamic extension sets". User extensions
 * are invoked in @ref RTEMSGlossaryExtensionForwardOrder
 * "extension forward order" or @ref RTEMSGlossaryExtensionReverseOrder
 * "extension reverse order".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUserInitializationTasksTable User Initialization Tasks Table</dt>
 * <dd>
 * A table which contains the information needed to create and start each of
 * the user initialization tasks.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUserProvided user-provided</dt>
 * <dd>
 * These terms are used to designate any software routines which must be
 * written by the application designer.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUserSupplied user-supplied</dt>
 * <dd>
 * This term has the same meaning as @ref RTEMSGlossaryUserProvided
 * "user-provided".
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryUTC UTC</dt>
 * <dd>
 * Coordinated Universal Time (UTC) is the primary time standard by which the
 * world regulates clocks and time, as described in the <a
 * href="https://en.wikipedia.org/wiki/Coordinated_Universal_Time">Wikipedia
 * article on UTC</a>.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryVector vector</dt>
 * <dd>
 * Memory pointers used by the processor to fetch the address of routines which
 * will handle various exceptions and interrupts.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryWaitQueue wait queue</dt>
 * <dd>
 * The list of tasks blocked pending the release of a particular resource.
 * Message queues, regions, and semaphores have a wait queue associated with
 * them.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryWeakAPA Weak APA</dt>
 * <dd>
 * Weak APA is a specialization of @ref RTEMSGlossaryAPA "APA". This refers to
 * Linux's push and pull implementation of APA model. When a @ref
 * RTEMSGlossaryThread "thread" becomes ready for execution, it is allocated a
 * processor if there is an idle processor, or a processor executing a lower
 * priority thread in its affinity set. Unlike @ref RTEMSGlossaryStrongAPA
 * "Strong APA", no thread is migrated from its processor to find a thread to
 * processor mapping. See also [@ref RTEMSGlossaryRefResearchCerqueira2014Lpa
 * "Linux’s Processor Affinity API, Refined: Shifting Real-Time Tasks towards Higher Schedulability"].
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryWhiteSpaceCharacter white-space character</dt>
 * <dd>
 * A white-space character is one of the 6 characters: space (`' '`), form feed
 * (`'\f'`), new-line (`'\n'`), carriage return (`'\r'`), horizontal tab
 * (`'\t'`), or vertical tab (`'\v'`).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryWordRequest word request</dt>
 * <dd>
 * The @ref RTEMSGlossaryArc4randomRequest "arc4random request" for four bytes
 * which arc4random() issues.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryYAML YAML</dt>
 * <dd>
 * This term is an acronym for [YAML Ain't Markup Language](https://yaml.org/).
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryYield yield</dt>
 * <dd>
 * When a task voluntarily releases control of the processor.
 * </dd>
 *
 * </dl>
 *
 * @section RTEMSGlossaryReferences References
 *
 * <dl>
 *
 * <dt>@anchor RTEMSGlossaryRefStdEcssESt40cRev1 ECSS-E-ST-40C Rev.1, Space engineering - Software</dt>
 * <dd>
 * European Cooperation for Space Standardization, 2025.
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefResearchDrepper2013Tls ELF Handling For Thread-Local Storage</dt>
 * <dd>
 * Drepper, Ulrich, 2013.  <http://www.akkadia.org/drepper/tls.pdf>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefStdC11 ISO/IEC 9899:2011 (C11), Information technology - Programming languages - C</dt>
 * <dd>
 * International Organization for Standardization, 2011.
 * <https://www.iso.org/standard/57853.html>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefStdC17 ISO/IEC 9899:2018 (C17), Information technology - Programming languages - C</dt>
 * <dd>
 * International Organization for Standardization, 2018.
 * <https://www.iso.org/standard/74528.html>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefStdC23 ISO/IEC 9899:2024 (C23), Information technology - Programming languages - C</dt>
 * <dd>
 * International Organization for Standardization, 2024.
 * <https://www.iso.org/standard/82075.html>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefResearchCerqueira2014Lpa Linux’s Processor Affinity API, Refined: Shifting Real-Time Tasks towards Higher Schedulability</dt>
 * <dd>
 * Cerqueira, Felipe; Gujarati, Arpan; Brandenburg, Björn B., 2014.
 * <http://www.mpi-sws.org/~bbb/papers/pdf/rtss14f.pdf>
 * </dd>
 *
 * <dt>@anchor RTEMSGlossaryRefRtemsCpu RTEMS CPU Architecture Supplement</dt>
 * <dd>
 * The RTEMS Project contributors, 2026.
 * </dd>
 *
 * </dl>
 */
