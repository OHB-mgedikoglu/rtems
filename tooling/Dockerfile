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

# The images of the CI and of the package build for Ubuntu 24.04 and 26.04.
# The build context is the top directory of the RTEMS repository.  The
# analyzers stage builds the static analysis tools from public source
# archives.  The ci stage holds the host packages of the CI builds and the
# stripped tools with their license summary in /opt/analyzers.  The package
# stage adds the host packages of the documents.  The images keep no build
# tree, source archive or package cache.
#
# UBUNTU selects the Ubuntu version.  RTEMS_COMMIT names the commit of the
# RTEMS repository in the README of the source stage.

ARG UBUNTU=24.04

FROM docker.io/library/ubuntu:${UBUNTU} AS base
ARG UV_VERSION=0.11.9
ARG UV_SHA256=5c43f82077ff0cd5aec588286cbabd89913e4d045bd4e8aa60b20b3ecffc36e3
ARG DEBIAN_FRONTEND=noninteractive
RUN <<EOF
set -eu
apt-get -y update
apt-get -qq install -y --no-install-recommends ca-certificates curl
rm -rf /var/lib/apt/lists/*
archive=uv-x86_64-unknown-linux-gnu.tar.gz
curl -sSfLo "/tmp/${archive}" \
  "https://github.com/astral-sh/uv/releases/download/${UV_VERSION}/${archive}"
echo "${UV_SHA256}  /tmp/${archive}" | sha256sum -c -
tar -xzf "/tmp/${archive}" -C /usr/local/bin --strip-components=1
rm "/tmp/${archive}"
EOF

FROM base AS analyzers
ARG DEBIAN_FRONTEND=noninteractive
RUN <<EOF
set -eu
apt-get -y update
apt-get -qq install -y --no-install-recommends build-essential cmake git \
  make ninja-build python3 xz-utils
rm -rf /var/lib/apt/lists/*
EOF
WORKDIR /work
COPY Makefile pyproject.toml uv.lock ./
COPY bin bin
COPY tooling/config-bsps/spec/license tooling/config-bsps/spec/license
COPY spec spec
COPY spec-pkg-analyzers spec-pkg-analyzers
COPY tooling/Dockerfile tooling/Dockerfile
# The package build of specmake records the commit of its workspace.
RUN git init -q && git add -A && \
  git -c user.name=build -c user.email=build@localhost commit -qm build && \
  make analyzers ANALYZERS_OPTIONS="--analyzers-directory=/opt/analyzers \
  --distribution-directory=/work/dist --commit=@RTEMS_COMMIT@"
# The commit enters after the build of the analyzers, so that a new commit
# with the same recipe reuses the layer of the build.
ARG RTEMS_COMMIT=unknown
RUN sed -i "s/@RTEMS_COMMIT@/${RTEMS_COMMIT}/" /work/dist/README.txt

# The corresponding source of the analyzers and their license summary, for
# an export with --target source.
FROM scratch AS source
COPY --from=analyzers /work/dist /

# The image of the CI.  It holds the host packages which the CI builds
# need, without TeX, the PDF tools and MinGW.
FROM base AS ci
ARG DEBIAN_FRONTEND=noninteractive
ARG UBUNTU
# The CI names the system of the tools which it builds after the system
# of the GitHub runner image.  The image declares itself in the same way.
ENV ImageOS=ubuntu${UBUNTU%%.*}
RUN <<EOF
set -eu
apt-get -y update
# Recommended packages are left out, so that the image stays small.
apt-get -qq install -y --no-install-recommends \
    7zip \
    babeltrace \
    babeltrace2 \
    binutils-multiarch \
    bison \
    build-essential \
    bzip2 \
    cmake \
    device-tree-compiler \
    expect \
    flex \
    g++ \
    gawk \
    gcc \
    gcovr \
    gh \
    git \
    git-lfs \
    gnat \
    gnutls-dev \
    graphviz \
    libgcrypt20-dev \
    libglib2.0-dev \
    libpixman-1-dev \
    libpython3-dev \
    libssl-dev \
    lzop \
    make \
    meson \
    ninja-build \
    patch \
    pkg-config \
    python-dev-is-python3 \
    python-is-python3 \
    python3 \
    python3-dateutil \
    python3-dev \
    python3-pip \
    python3-pykwalify \
    python3-setuptools \
    python3-venv \
    python3-yaml \
    texinfo \
    unifdef \
    unzip \
    xz-utils \
    zstd
rm -rf /var/lib/apt/lists/* /var/cache/apt/archives/*.deb
# The package build commits to the git repositories of its workspace.
git config --system user.email "you@example.com"
git config --system user.name "Your Name"
EOF
COPY --from=analyzers /opt/analyzers /opt/analyzers
ENV PATH=/opt/analyzers/bin:${PATH}
RUN <<EOF
set -eu
test "${ImageOS}" = "ubuntu${UBUNTU%%.*}"
cppcheck --version | grep -qx 'Cppcheck 2.22.0+eb.1'
clang --version | grep -q '^EB clang version 23\.1\.7'
EOF

# The image of the package build.  It adds TeX for the documents, the PDF
# tools and MinGW to the image of the CI.
FROM ci AS package
ARG DEBIAN_FRONTEND=noninteractive
RUN <<EOF
set -eu
apt-get -y update
# The list names the TeX fonts which documents need, because recommended
# packages are left out.
apt-get -qq install -y --no-install-recommends \
    cm-super \
    fonts-texgyre \
    g++-mingw-w64-x86-64 \
    ghostscript \
    latexmk \
    lmodern \
    pdftk \
    tex-gyre \
    texlive \
    texlive-fonts-extra \
    texlive-latex-extra \
    texlive-plain-generic
rm -rf /var/lib/apt/lists/* /var/cache/apt/archives/*.deb
cat >/etc/texmf/texmf.d/99local.cnf <<EOF_TEXMF
main_memory = 12000000
extra_mem_bot = 12000000
font_mem_size = 12000000
pool_size = 12000000
buf_size = 12000000
EOF_TEXMF
update-texmf
texhash
EOF
