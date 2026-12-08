lm3s69xx
========

The lm3s6965_qemu BSP runs on the Qemu machine lm3s6965evb.  It links the
code and the data to the external RAM region at 0x60000000.  The machine of
Qemu 11.1 has no RAM in this region.  The BSP needs a Qemu which maps the RAM
of the -m option to this region.

Command line:

qemu-system-arm -no-reboot -nographic -net none -serial mon:stdio \
  -machine lm3s6965evb -m 256M -kernel hello.exe
