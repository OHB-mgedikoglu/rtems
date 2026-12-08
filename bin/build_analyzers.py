#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause
""" Provide a command line interface to build the static analysis tools. """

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

import logging
from pathlib import Path
import shutil
import subprocess
import sys

from specitems import get_arguments

from build_tools import _distribute, _head_commit, _rmdir

# The files which control the build of the static analysis tools, besides the
# specification items of the RTEMS repository.
_RECIPE = ("Makefile", "bin/build_analyzers.py", "bin/build_tools.py",
           "pyproject.toml", "spec-pkg-analyzers", "tooling/Dockerfile",
           "uv.lock")

_KEEP = ("/pkg/deployment/cppcheck", "/pkg/deployment/llvm",
         "/pkg/deployment/nopinion")


def main(argv: list[str]) -> None:
    """ Build the static analysis tools. """

    def _add_arguments(parser):
        parser.add_argument(
            "--analyzers-directory",
            help="the path to the analyzers directory (default: analyzers)",
            default="analyzers")
        parser.add_argument(
            "--analyzers-configuration-directory",
            help="the path to the analyzers configuration directory "
            "(default: config-analyzers)",
            default="config-analyzers")
        parser.add_argument("--do-not-decimate",
                            action="store_true",
                            help="do not decimate the deployment directory "
                            "after building the tools")
        parser.add_argument(
            "--distribution-directory",
            help="write the corresponding source and the license summary of "
            "the tools to this directory")
        parser.add_argument(
            "--commit",
            help="the commit of the RTEMS repository which the distribution "
            "names (default: HEAD of the git repository)")
        parser.add_argument("--use-git",
                            help="use git to track changes in the workspace",
                            action="store_true")

    args = get_arguments(argv[1:],
                         description=sys.modules[__name__].__doc__,
                         add_arguments=(_add_arguments, ))
    deployment_directory = _rmdir(args.analyzers_directory)
    config_directory = _rmdir(args.analyzers_configuration_directory)
    spec_pkg = config_directory / "pkg"
    component = spec_pkg / "component.yml"
    logging.info("create package component: %s", component)
    component.parent.mkdir(parents=True)
    component.write_text(
        f"""SPDX-License-Identifier: CC-BY-SA-4.0 OR BSD-2-Clause
accepted-licenses:
- BSD-2-Clause
ident: workspace
name: analyzers
prefix-directory: {deployment_directory.parent}
package-directory: {deployment_directory.name}
package-version: ''
pkgversion: ${{.:/name}}
deployment-directory: ${{.:/prefix-directory}}/${{.:/package-directory}}
build-directory: ${{.:/deployment-directory}}/build
copyrights:
- Copyright (C) 2026 embedded brains GmbH & Co. KG
component-type: generic
enabled-by: true
enabled-set: []
enabled-set-actions: []
enabled-set-feedback-mapping: {{}}
license: CC-BY-SA-4.0
links: []
pkg-type: workspace
type: pkg
workspace-type: component
""",
        encoding="utf-8")
    for name in ["bsd-2-clause.yml", "cc-by-sa-4.0.yml"]:
        if not (Path("spec") / "license" / name).exists():
            license_item = config_directory / "license" / name
            logging.info("copy license item: %s", license_item)
            license_item.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(
                Path("tooling/config-bsps") / "spec" / "license" / name,
                license_item)
    archive = spec_pkg / "deployment" / "archive.yml"
    logging.info("create disabled archive: %s", archive)
    archive.parent.mkdir(parents=True)
    archive.write_text("""SPDX-License-Identifier: CC-BY-SA-4.0 OR BSD-2-Clause
archive-file: ${.:/component/package-directory:basename}.tar.xz
archive-strip-prefix: ${.:/component/prefix-directory}/
copyrights:
- Copyright (C) 2026 embedded brains GmbH & Co. KG
directory: ${.:/component/deployment-directory}
directory-state-type: archive
enabled-by: false
files: []
hash: null
license-info: []
links:
- hash: null
  name: component
  role: input
  uid: ../component
pkg-type: directory-state
type: pkg
verification-script: verify_package.py
""",
                       encoding="utf-8")
    cmd = ["specbuild"]
    if not args.use_git:
        cmd.append("--do-not-use-git")
    cmd.extend(filter(lambda x: x.startswith("--log-"), argv))
    cmd.extend(["spec", "spec-pkg-analyzers", str(config_directory)])
    logging.info("run: %s", " ".join(cmd))
    subprocess.run(cmd, check=True)
    spec_directory = deployment_directory / "build" / "spec"
    if args.distribution_directory:
        distribution_directory = _rmdir(args.distribution_directory)
        _distribute(spec_directory, list(_KEEP), distribution_directory,
                    _RECIPE, args.commit or _head_commit())
    if not args.do_not_decimate:
        cmd = [
            "specmakedecimate",
            "--spec-directory",
            str(spec_directory),
        ] + list(_KEEP)
        logging.info("run: %s", " ".join(cmd))
        subprocess.run(cmd, check=True)
    if args.distribution_directory:
        shutil.copyfile(distribution_directory / "LICENSES.txt",
                        deployment_directory / "LICENSES.txt")


if __name__ == "__main__":
    main(sys.argv)
