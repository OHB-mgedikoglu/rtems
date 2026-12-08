lm3s69xx
========

The lm3s6965_qemu and lm4f120_qemu BSPs run on the Qemu machine lm3s6965evb.
They link the code and the data to the external RAM region at 0x60000000.  The
machine of Qemu 11.1 has no RAM in this region.  The BSPs need a Qemu which
maps the RAM of the -m option to this region.

The lm4f120_qemu BSP has the peripheral options and the memory map of the
lm3s6965_qemu BSP, because Qemu models the peripherals of the LM3S6965.  It
uses the Cortex-M4F processor with its floating-point unit and the hard-float
ABI.  No real chip combines these peripherals with this processor.

Command lines:

qemu-system-arm -no-reboot -nographic -net none -serial mon:stdio \
  -machine lm3s6965evb -m 256M -kernel hello.exe

qemu-system-arm -no-reboot -nographic -net none -serial mon:stdio \
  -machine lm3s6965evb -cpu cortex-m4 -m 256M -kernel hello.exe
