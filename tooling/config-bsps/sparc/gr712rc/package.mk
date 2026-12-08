# SPDX-License-Identifier: BSD-2-Clause

# Copyright (C) 2026 embedded brains GmbH & Co. KG

# The link hub needs the specification of a branch with a specitems.yml.  The
# package build and the link hub check load the same items.
LINKHUB_SPEC = $(if $(wildcard specitems.yml),tooling/config-bsps/linkhub)

pkg:
	. $(VENV)/bin/activate && specbuild $(GIT_OPTIONS) spec tooling/config-bsps/spec \
	  $(LINKHUB_SPEC) tooling/config-bsps/$(PKG_ARCH)/$(PKG_BSP)

pkg-update:
	. $(VENV)/bin/activate && specupdatetimeouts --spec-directory tooling/config-bsps/spec \
	  workspace/doc/sparc/gr712rc/test-logs/*-simulator.json
	. $(VENV)/bin/activate && specupdateperf --spec-directory tooling/config-bsps/spec \
	  --spec-directory spec --lazy /target/sparc/gr712rc/sis/perf-smp \
	  workspace/doc/sparc/gr712rc/test-logs/*-simulator.json

specview:
	. $(VENV)/bin/activate && specwareview --validated=no \
	  --enabled=sparc/gr712rc,sparc,bsps/sparc/leon3,target/simulator,RTEMS_QUAL,RTEMS_SMP

linkhub:
	. $(VENV)/bin/activate && specbuild $(GIT_OPTIONS) \
	  --only '/pkg/sparc/gr712rc/*/link-hub' \
	  spec tooling/config-bsps/spec tooling/config-bsps/linkhub tooling/config-bsps/$(PKG_ARCH)/$(PKG_BSP)
