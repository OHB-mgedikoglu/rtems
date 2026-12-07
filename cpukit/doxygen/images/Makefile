# SPDX-License-Identifier: BSD-2-Clause
#
# Copyright (C) 2026 embedded brains GmbH & Co. KG
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.

# Each TikZ source renders to an SVG image for the HTML output of Doxygen.
# The SVG images are part of the repository, so a Doxygen run needs no LaTeX.

TEX_SOURCES = $(wildcard *.tex)

.PHONY: all clean

all: $(TEX_SOURCES:.tex=.svg)

# The SVG image carries the license and copyright lines of its TikZ source.
# An image which contains the glyph outlines of a font also carries the
# license and copyright lines of the font in SVG_NOTICE.
# REUSE-IgnoreStart
SVG_HEADER = -e 's/^% \(SPDX-License-Identifier: .*\)$$/<!-- \1 -->/p' \
             -e 's/^% \(Copyright .*\)$$/<!-- \1 -->/p'

OFL_LICENSE = <!-- SPDX-License-Identifier: OFL-1.1 -->\n
INTER_COPYRIGHT = <!-- SPDX-FileCopyrightText: 2016 The Inter Project Authors -->\n
AMS_COPYRIGHT = <!-- SPDX-FileCopyrightText: 1997, 2009 American Mathematical Society -->\n
INCONSOLATA_COPYRIGHT = <!-- SPDX-FileCopyrightText: 2006-2012 Raph Levien -->\n<!-- SPDX-FileCopyrightText: 2011-2012 Cyreal -->\n<!-- SPDX-FileCopyrightText: 2013-2016 Michael Sharpe -->\n
sdd-%.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(OFL_LICENSE)
example-%.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(OFL_LICENSE)
example-sequence.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(INCONSOLATA_COPYRIGHT)$(OFL_LICENSE)
rbheap-%.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(INCONSOLATA_COPYRIGHT)$(OFL_LICENSE)
rbheap-layout.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(OFL_LICENSE)
rbheap-classes.svg rbheap-pairs.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(INCONSOLATA_COPYRIGHT)$(AMS_COPYRIGHT)$(OFL_LICENSE)
rtems-logo.svg: SVG_NOTICE = $(INTER_COPYRIGHT)$(OFL_LICENSE)
# REUSE-IgnoreEnd

%.svg: %.tex rbheap.sty
	pdflatex -interaction=nonstopmode -halt-on-error $<
	dvisvgm --pdf --no-fonts --exact-bbox -o $@.tmp $*.pdf
	{ sed -n 1p $@.tmp; sed -n $(SVG_HEADER) $<; \
	  printf '%b' '$(SVG_NOTICE)'; sed 1d $@.tmp; } > $@
	rm -f $@.tmp $*.pdf $*.aux $*.log

clean:
	rm -f $(TEX_SOURCES:.tex=.svg)
