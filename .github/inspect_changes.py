#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause
""" Provide a command line interface to inspect change sets. """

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

import json
import logging
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from typing import Any

import yaml

from check_sources import find_references
from specitems import CommonMarkContent, get_arguments

_OK = ":white_check_mark:"

_WARNING = ":warning:"

_ERROR = ":x:"

_SKIP = ":heavy_minus_sign:"

# The export of a source commit inside a run of source commits after a
# specification commit does not have to reproduce the tree.
_PENDING = ":hourglass_flowing_sand:"

# The options of the export check.  All generated code is committed in the
# clang-format style of the repository.
_EXPORT_OPTIONS = ("--format-code", "--no-documentation")

_NO_EXPORT_TOOL = ("The specwareexport or the clang-format tool is not "
                   "available.")

# The export results of whole trees, one file per commit.  The CI restores a
# result which Themis saved with the same name.  The format version is part of
# the name, so a result of another format is a miss.
_TREE_EXPORT_DIRECTORY = Path("tmp/inspect-changes")

_TREE_EXPORT_FORMAT = "v1"

# The change set categories.  Only CATEGORY_SOURCE is upstreamable to the
# rtems.org repository.
CATEGORY_SOURCE = "source"

CATEGORY_SPEC = "spec"

CATEGORY_PKG = "pkg"

CATEGORY_CI = "ci"

CATEGORY_BUILD_QUAL = "build-qual"

CATEGORY_UNKNOWN = "unknown"

# A merge commit has no category.  The table shows this name instead.
_MERGE = "merge"

# A source commit which registers the files it adds or deletes in a build item
# of the builds without RTEMS_QUAL has these categories.
_MIXED = [CATEGORY_SOURCE, CATEGORY_BUILD_QUAL]

# The build items of the builds without RTEMS_QUAL.
_EXTRA_LIST = re.compile(r"spec/build/.*extra\.yml")

# An entry of a list of a build item, for example of its source list.
_LIST_ENTRY = re.compile(r"\s*- (\S+)")

# Maps a path prefix to a category.  A prefix ending with a slash matches a
# directory and everything below it, otherwise it matches a file exactly.  The
# longest matching prefix wins, so 'spec/build/' overrides 'spec/'.
_CATEGORIES: dict[str, str] = {
    # The RTEMS source tree.  These paths exist in the rtems.org repository and
    # changes to them are upstreamable.
    "CODEOWNERS": CATEGORY_SOURCE,
    "Doxyfile": CATEGORY_SOURCE,
    "LICENSE.md": CATEGORY_SOURCE,
    "README.md": CATEGORY_SOURCE,
    "_clang-format": CATEGORY_SOURCE,
    "bsps/": CATEGORY_SOURCE,
    "contrib/": CATEGORY_SOURCE,
    "cpukit/": CATEGORY_SOURCE,
    "gccdeps.py": CATEGORY_SOURCE,
    "make/": CATEGORY_SOURCE,
    "rtems-bsps": CATEGORY_SOURCE,
    "rtemslogo.png": CATEGORY_SOURCE,
    "spec/build/": CATEGORY_SOURCE,
    "testsuites/": CATEGORY_SOURCE,
    "waf": CATEGORY_SOURCE,
    "wscript": CATEGORY_SOURCE,
    "yaml/": CATEGORY_SOURCE,
    ".gitlab/": CATEGORY_SOURCE,
    # The specification items.  They are not upstreamed.
    "spec/": CATEGORY_SPEC,
    # The packaging and qualification machinery.  These paths are local to the
    # eb repository.
    ".eb/": CATEGORY_PKG,
    ".gitattributes": CATEGORY_PKG,
    ".gitignore": CATEGORY_PKG,
    ".mdformat.toml": CATEGORY_PKG,
    "AGENTS.md": CATEGORY_PKG,
    "CONTRIBUTING.md": CATEGORY_PKG,
    "DCO.txt": CATEGORY_PKG,
    "LICENSE.LLVM": CATEGORY_PKG,
    "LICENSES/": CATEGORY_PKG,
    "Makefile": CATEGORY_PKG,
    "bin/": CATEGORY_PKG,
    # The paths of the package tooling before its move to bin/ and tooling/.
    # A change set which contains the move needs them.
    "build_analyzers.py": CATEGORY_PKG,
    "build_tools.py": CATEGORY_PKG,
    "config-bsps/": CATEGORY_PKG,
    "run_tests.py": CATEGORY_PKG,
    "config-analyzers/": CATEGORY_PKG,
    "config-tools/": CATEGORY_PKG,
    "pyproject.toml": CATEGORY_PKG,
    "spec-pkg-analyzers/": CATEGORY_PKG,
    "spec-pkg-bsps/": CATEGORY_PKG,
    "spec-pkg-tools/": CATEGORY_PKG,
    "specitems.yml": CATEGORY_PKG,
    "src/": CATEGORY_PKG,
    "test-logs/": CATEGORY_PKG,
    "testsuites/isvv/": CATEGORY_PKG,
    "testsuites/membench/": CATEGORY_PKG,
    "tooling/": CATEGORY_PKG,
    # The build items which register the two eb-only test suites.  Without
    # these the build specification of the rtems.org repository would reference
    # test programs whose sources are not upstreamed.
    "spec/build/testsuites/isvv/": CATEGORY_PKG,
    "spec/build/testsuites/membench/": CATEGORY_PKG,
    "spec/build/testsuites/optisvv.yml": CATEGORY_PKG,
    "spec/build/testsuites/optmembench.yml": CATEGORY_PKG,
    "uv.lock": CATEGORY_PKG,
    # The continuous integration.  All scripts live below .github so that the
    # category of a change to them is unambiguous.
    ".github/": CATEGORY_CI,
}

# The build items of the pre-qualified build.  They do not exist in the
# rtems.org repository, so the pattern takes precedence over 'spec/build/'.
_BUILD_QUAL = re.compile(r"spec/build/.*(?:extra|qual)\.yml")

# A commit of one of these categories has the subject '<category>: ...'.  No
# commit of another category uses one of these subject prefixes.
_SUBJECT_CATEGORIES = (CATEGORY_SPEC, CATEGORY_PKG, CATEGORY_CI,
                       CATEGORY_BUILD_QUAL)

# Checked from the longest prefix to the shortest one.
_CATEGORY_PREFIXES: tuple[tuple[str, str], ...] = tuple(
    sorted(_CATEGORIES.items(), key=lambda item: len(item[0]), reverse=True))

_C_SUFFIXES = (".c", ".h")

# A change to one of these files changes the formatting of all items.  The
# uv.lock file pins the formatter and the specification types.
_FORMATTER_INPUTS = ("_clang-format", "uv.lock")

# The package whose enabled set evaluates the transition maps of the report.
_ACTION_MAP_PACKAGE = ("PKG_ARCH=riscv", "PKG_BSP=gr765")

# GitHub accepts a comment of at most 65536 characters.  The comment of a pull
# request holds this report and the package summaries.
_ACTION_MAP_BUDGET = 30000

_ACTION = re.compile(r"^functional-type: action$", re.MULTILINE)


def get_category(path: str) -> str:
    """ Returns the category of the path. """
    if _BUILD_QUAL.fullmatch(path):
        return CATEGORY_BUILD_QUAL
    for prefix, category in _CATEGORY_PREFIXES:
        if prefix.endswith("/"):
            if path.startswith(prefix):
                return category
        elif path == prefix:
            return category
    return CATEGORY_UNKNOWN


def get_source_prefixes() -> list[str]:
    """ Returns the path prefixes of the upstreamable category. """
    return sorted(prefix for prefix, category in _CATEGORIES.items()
                  if category == CATEGORY_SOURCE)


def _git(*args: str, cwd: Path | str | None = None) -> str:
    return subprocess.check_output(["git", *args],
                                   cwd=cwd,
                                   encoding="utf-8",
                                   stderr=subprocess.DEVNULL)


def _git_ok(*args: str, cwd: Path | str | None = None) -> bool:
    return subprocess.run(["git", *args],
                          cwd=cwd,
                          check=False,
                          capture_output=True).returncode == 0


def _lines(text: str) -> list[str]:
    return [line for line in text.splitlines() if line.strip()]


def _restore(worktree: Path) -> None:
    """ Undoes what a check did to the worktree.  The export and the formatter
    write files in place, and the untracked ones would otherwise pile up from
    one commit to the next. """
    _git("checkout", "--", ".", cwd=worktree)
    subprocess.run(["git", "clean", "-fdq"],
                   cwd=worktree,
                   check=False,
                   capture_output=True)


class _Findings:
    """ Collects the errors and warnings of the inspection. """

    def __init__(self) -> None:
        self.content = CommonMarkContent(context="CC-BY-SA-4.0")
        self.error_count = 0

    def error(self, message: str, detail: str = "") -> None:
        """ Adds an error. """
        self.error_count += 1
        self._add(_ERROR, message, detail)

    def warning(self, message: str, detail: str = "") -> None:
        """ Adds a warning. """
        self._add(_WARNING, message, detail)

    def _add(self, mark: str, message: str, detail: str) -> None:
        self.content.add(f"{mark} {message}")
        if detail:
            self.content.add_code_block(_lines(detail), language="none")


def _get_rows(base_ref: str, head_ref: str,
              exclude_ref: str | None) -> list[tuple[str, bool, str]]:
    """ Returns the commits of the first-parent chain and whether each one is
    a merge.  The commits which a merge brings in were inspected on their
    own branch. """
    exclude = [f"^{exclude_ref}"] if exclude_ref else []
    log = _git("log", "--first-parent", "--reverse",
               "--format=format:%H %P%x00%s", f"{base_ref}..{head_ref}",
               *exclude)
    rows = []
    for line in _lines(log):
        hashes, _, subject = line.partition("\0")
        commit, *parents = hashes.split()
        rows.append((commit, len(parents) > 1, subject))
    return rows


def _get_commits(base_ref: str, head_ref: str,
                 exclude_ref: str | None) -> list[tuple[str, str]]:
    # Commits which are already in the rtems.org repository are not the
    # responsibility of this repository.  Excluding them keeps the merge pull
    # requests of Harmonia from being judged by the rules of the eb repository.
    exclude = [f"^{exclude_ref}"] if exclude_ref else []
    log = _git("log", "--no-merges", "--reverse", "--format=format:%H %s",
               f"{base_ref}..{head_ref}", *exclude)
    commits = []
    for line in _lines(log):
        commit, _, subject = line.partition(" ")
        commits.append((commit, subject))
    return commits


def _get_files(commit: str) -> list[str]:
    return sorted(
        _lines(
            _git("diff-tree", "--no-commit-id", "--name-only", "-r", commit)))


def _get_existing_files(commit: str, files: list[str]) -> list[str]:
    return [f for f in files if _git_ok("cat-file", "-e", f"{commit}:{f}")]


def _check_invariant(upstream_ref: str, findings: _Findings) -> None:
    """ Checks that the category table matches the two trees. """
    for prefix in get_source_prefixes():
        path = prefix.rstrip("/")
        if not _git_ok("cat-file", "-e", f"{upstream_ref}:{path}"):
            findings.error(
                f"The path prefix `{prefix}` has the category "
                f"`{CATEGORY_SOURCE}`, but it does not exist in "
                f"`{upstream_ref}`.  Upstreaming it would push content to the "
                "rtems.org repository which does not belong there.")
    for line in _lines(_git("ls-tree", "HEAD")):
        info, _, name = line.partition("\t")
        kind = info.split()[1]
        path = f"{name}/" if kind == "tree" else name
        if get_category(path) == CATEGORY_UNKNOWN:
            findings.error(
                f"The top-level path `{name}` has no category.  Add it to "
                "`_CATEGORIES` in `inspect_changes.py`.")


def _get_status(worktree: Path) -> list[str]:
    """ Returns the changed and the untracked files which are not ignored. """
    return _lines(
        _git("status", "--porcelain", "--untracked-files=all", cwd=worktree))


def _format_items(worktree: Path, items: list[str]) -> list[str] | None:
    """ Returns the items which are not formatted, or None if the
    clang-format tool is not available. """
    clang_format = shutil.which("clang-format")
    if clang_format is None:
        return None
    subprocess.run([
        "specverify", "--format-items", f"--clang-format-path={clang_format}",
        "--clang-format-style=default:file:_clang-format",
        "--do-not-indent-lists", *items
    ],
                   cwd=worktree,
                   check=False,
                   capture_output=True)
    unformatted = _lines(_git("diff", "--name-only", "--", *items,
                              cwd=worktree))
    _restore(worktree)
    return unformatted


def _check_spec_format(worktree: Path, items: list[str],
                       findings: _Findings, where: str) -> str:
    if not items:
        return _SKIP
    unformatted = _format_items(worktree, items)
    if unformatted is None:
        findings.error("The clang-format tool is not available.")
        return _ERROR
    if unformatted:
        findings.error(
            f"{where}, these specification items are not formatted:",
            "\n".join(unformatted))
        return _ERROR
    return _OK


class _ExportResult:
    """ Holds the result of an export of the items of a change set. """

    def __init__(self,
                 ok: bool,
                 stale: list[str],
                 message: str,
                 exported: bool = True):
        self.ok = ok
        self.stale = stale
        self.message = message
        self.exported = exported

    @property
    def clean(self) -> bool:
        """ Is true, if the export succeeded and left the tree clean. """
        return self.ok and not self.stale

    def describe(self) -> str:
        """ Returns the error message or the list of changed files. """
        return self.message if not self.ok else "\n".join(self.stale)

    def to_json(self) -> str:
        """ Returns the result in JSON format. """
        return json.dumps(
            {
                "ok": self.ok,
                "stale": self.stale,
                "message": self.message
            },
            indent=2)

    @classmethod
    def from_json(cls, text: str) -> "_ExportResult":
        """ Returns the result of the JSON format. """
        data = json.loads(text)
        return cls(data["ok"], data["stale"], data["message"])


class _ExportError(Exception):
    """ Indicates that the export of a tree could not run. """


def _get_export_items(worktree: Path, paths: list[str]) -> list[str]:
    """ Returns the specification item files of the paths which exist in the
    worktree.  The exporter adds the files which these items affect. """
    return sorted(
        path for path in paths
        if path.startswith("spec/") and path.endswith(".yml")
        and not path.startswith("spec/build/") and (worktree / path).is_file())


def _export(worktree: Path, paths: list[str]) -> _ExportResult | None:
    """ Exports the specification items of the paths and returns the result,
    or None if the export tool or the clang-format tool is not available. """
    items = _get_export_items(worktree, paths)
    if not items:
        return _ExportResult(True, [], "", exported=False)
    return _run_export(worktree, items)


def _run_export(worktree: Path, items: list[str]) -> _ExportResult | None:
    """ Exports the items, or all items if there are none, and returns the
    result, or None if the export tool or the clang-format tool is not
    available.  The documentation lives in another repository and is not
    exported. """
    clang_format = shutil.which("clang-format")
    if clang_format is None:
        return None
    try:
        result = subprocess.run([
            "specwareexport", *_EXPORT_OPTIONS,
            f"--clang-format-path={clang_format}",
            "--clang-format-style=file:_clang-format", *items
        ],
                                cwd=worktree,
                                check=False,
                                capture_output=True,
                                encoding="utf-8")
    except FileNotFoundError:
        return None
    # A file which the export writes and which nobody commits belongs in
    # .gitignore.
    stale = _get_status(worktree)
    _restore(worktree)
    return _ExportResult(result.returncode == 0, stale,
                         (result.stderr or result.stdout).strip())


def _has_export_configuration(worktree: Path) -> bool:
    """ A tree without the export configuration, such as eb/main, generates
    no files. """
    return (worktree / "specitems.yml").exists()


def _export_with_own_tools(repository: Path, commit: str) -> _ExportResult:
    """ Exports all items of the commit with the tools which its lock file
    pins. """
    with tempfile.TemporaryDirectory() as tmp_dir:
        tmp = Path(tmp_dir)
        project = tmp / "project"
        project.mkdir()
        for name in ("pyproject.toml", "uv.lock", "README.md"):
            (project / name).write_text(_git("show",
                                             f"{commit}:{name}",
                                             cwd=repository),
                                        encoding="utf-8")
        worktree = tmp / "tree"
        _git("worktree",
             "add",
             "--detach",
             str(worktree),
             commit,
             cwd=repository)
        env = dict(os.environ, UV_PROJECT_ENVIRONMENT=str(tmp / "venv"))
        env.pop("VIRTUAL_ENV", None)
        try:
            result = subprocess.run([
                "uv", "run", "--frozen", f"--project={project}",
                f"--python={sys.executable}", "python3",
                str(Path(__file__).resolve()), f"--export-worktree={worktree}"
            ],
                                    cwd=repository,
                                    env=env,
                                    check=False,
                                    capture_output=True,
                                    encoding="utf-8")
        except FileNotFoundError as err:
            raise _ExportError("The uv tool is not available.") from err
        finally:
            subprocess.run(
                ["git", "worktree", "remove", "--force",
                 str(worktree)],
                cwd=repository,
                check=False,
                capture_output=True)
    if result.returncode != 0:
        raise _ExportError(
            f"The export of all items of `{commit}` with its own tools "
            f"failed:\n{(result.stderr or result.stdout).strip()}")
    return _ExportResult.from_json(result.stdout)


def _get_tree_export(repository: Path, commit: str) -> _ExportResult | None:
    """ Returns the export result of all items of the commit, or None if the
    commit has no export configuration.  A commit determines its result, so
    a stored result is never stale. """
    commit = _git("rev-parse",
                  "--verify",
                  f"{commit}^{{commit}}",
                  cwd=repository).strip()
    if not _git_ok("cat-file", "-e", f"{commit}:specitems.yml",
                   cwd=repository):
        return None
    path = (repository / _TREE_EXPORT_DIRECTORY /
            f"export-{_TREE_EXPORT_FORMAT}-{commit}.json")
    if path.is_file():
        logging.info("use the export result %s", path)
        return _ExportResult.from_json(path.read_text(encoding="utf-8"))
    logging.info("export all items of %s", commit)
    result = _export_with_own_tools(repository, commit)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(result.to_json(), encoding="utf-8")
    return result


class _PendingExport:
    """ Holds a commit whose tree the export does not reproduce.  The next
    commit has to provide the generated files of a specification commit.  It
    has to provide the items of a merge. """

    def __init__(self,
                 url: str,
                 result: _ExportResult,
                 paths: list[str],
                 merge: bool = False):
        self.url = url
        self.result = result
        self.paths = paths
        self.merge = merge


class _TreeResult:
    """ Holds the result of the checks of a whole tree. """

    def __init__(self, fmt: str, export: str, details: list[str]):
        self.fmt = fmt
        self.export = export
        self.details = details

    @property
    def clean(self) -> bool:
        """ Is true, if no check of the tree failed. """
        return not self.details


def _get_head_items(base_ref: str, head_ref: str) -> list[str]:
    """ Returns the items which the head has to format.  These are all items
    if the change set changes the formatter.  Otherwise, these are the items
    which the change set adds or modifies.  Each commit formats the items it
    touches, so an item which the change set leaves alone stays formatted. """
    changed = _lines(
        _git("diff", "--name-only", "--diff-filter=d", base_ref, head_ref))
    if any(path in _FORMATTER_INPUTS for path in changed):
        return ["spec"]
    return [
        path for path in changed
        if path.startswith("spec/") and path.endswith(".yml")
    ]


def _check_tree(worktree: Path, items: list[str], verify: bool,
                paths: list[str]) -> _TreeResult:
    """ Checks the tree.  The items are formatted, all items pass the
    verification, the export of the paths reproduces the tree, and the tree
    is clean. """
    details: list[str] = []
    fmt = _SKIP
    unformatted = _format_items(worktree, items) if items else []
    if unformatted is None:
        details.append("The clang-format tool is not available.")
        fmt = _ERROR
    elif items and not unformatted:
        fmt = _OK
    elif unformatted:
        details.append("These specification items are not formatted:\n" +
                       "\n".join(unformatted))
        fmt = _ERROR
    if verify:
        result = subprocess.run(["specverify", "spec"],
                                cwd=worktree,
                                check=False,
                                capture_output=True,
                                encoding="utf-8")
        if result.returncode != 0:
            details.append("The specification items fail the verification:\n"
                           f"{(result.stderr or result.stdout).strip()}")
    export = _SKIP
    if _has_export_configuration(worktree):
        exported = _export(worktree, paths)
        if exported is None:
            details.append(_NO_EXPORT_TOOL)
            export = _ERROR
        elif not exported.exported:
            export = _SKIP
        elif exported.clean:
            export = _OK
        else:
            details.append("The export does not reproduce the tree:\n"
                           f"{exported.describe()}")
            export = _ERROR
    else:
        status = _get_status(worktree)
        _restore(worktree)
        if status:
            details.append("The tree is not clean:\n" + "\n".join(status))
    return _TreeResult(fmt, export, details)


def _check_base(worktree: Path, repository: Path, base_ref: str,
                findings: _Findings) -> _TreeResult:
    """ Checks that the change set starts from a clean state.  The export of
    all items has to reproduce the tree of the base.  A dirty base is a
    warning.  The first commit of the change set has to make the tree clean
    in the scope of the change set. """
    _git("checkout", "--detach", base_ref, cwd=worktree)
    try:
        exported = _get_tree_export(repository, base_ref)
    except _ExportError as err:
        findings.error(str(err))
        return _TreeResult(_SKIP, _ERROR, [str(err)])
    if exported is None:
        result = _check_tree(worktree, [], False, [])
    elif exported.clean:
        result = _TreeResult(_SKIP, _OK, [])
    else:
        result = _TreeResult(_SKIP, _ERROR, [
            "The export of all items does not reproduce the tree:\n"
            f"{exported.describe()}"
        ])
    if not result.clean:
        findings.warning(
            f"The base `{base_ref}` of the change set is not clean:",
            "\n".join(result.details))
    return result


def _check_head(worktree: Path, base_ref: str, head_ref: str, paths: list[str],
                findings: _Findings, name: str) -> _TreeResult:
    """ Checks the tree after the last commit of the change set.  The name
    denotes the head in the report. """
    _git("checkout", "--detach", head_ref, cwd=worktree)
    result = _check_tree(worktree, _get_head_items(base_ref, head_ref), True,
                         paths)
    if not result.clean:
        findings.error(
            f"After the last commit `{name}` of the change set, the tree "
            "is not clean:", "\n".join(result.details))
    return result


def _check_export(worktree: Path, category: list[str], files: list[str],
                  pending: _PendingExport | None, continues: bool,
                  findings: _Findings,
                  url: str) -> tuple[str, _PendingExport | None]:
    """ Checks that the export reproduces the tree of the commit.  A
    specification commit may leave the generated files to the next commit
    which is no build-qual commit, and that commit has to be a source commit.
    A run of source commits may provide the generated files.  The last source
    commit of the run has to provide them.  A merge may leave the items to the
    next commit, which has to be a specification commit. """
    # pylint: disable=too-many-arguments
    # pylint: disable=too-many-positional-arguments
    paths = sorted(set(files) | set(pending.paths if pending else []))
    result = _export(worktree, paths)
    if result is None:
        findings.error(_NO_EXPORT_TOOL)
        return _ERROR, None
    status = _OK if result.exported else _SKIP
    if pending is not None:
        if pending.merge:
            expected = CATEGORY_SPEC
            missing = "the items"
            accepted = category == [CATEGORY_SPEC]
        else:
            expected = CATEGORY_SOURCE
            missing = "the generated files"
            accepted = _is_source(category)
        if not accepted:
            findings.error(
                f"In {pending.url}, the export does not reproduce the tree, "
                f"and the next commit {url} is no `{expected}` commit "
                f"which provides {missing}:", pending.result.describe())
            status = _ERROR
        elif not result.clean:
            if not pending.merge and continues:
                return _PENDING, _PendingExport(pending.url, result, paths)
            findings.error(
                f"In {url}, the export does not reproduce the tree, so the "
                f"commit does not provide {missing} of the commit "
                f"{pending.url}:", result.describe())
            return _ERROR, None
    if result.clean:
        return status, None
    if category == [CATEGORY_SPEC] and (pending is None or not pending.merge):
        return status, _PendingExport(url, result, paths)
    findings.error(f"In {url}, the export does not reproduce the tree:",
                   result.describe())
    return _ERROR, None


def _check_merge(worktree: Path, commit: str, pending: _PendingExport | None,
                 findings: _Findings,
                 url: str) -> tuple[str, _PendingExport | None]:
    """ Checks that the export reproduces the tree of the merge.  If it does
    not, the next commit has to provide the items. """
    if pending is not None:
        findings.error(
            f"In {pending.url}, the export does not reproduce the tree, and "
            f"the next commit {url} is a merge:", pending.result.describe())
    if not _has_export_configuration(worktree):
        return (_SKIP if pending is None else _ERROR), None
    paths = _lines(_git("diff", "--name-only", f"{commit}^1", commit))
    result = _export(worktree, paths)
    if result is None:
        findings.error(_NO_EXPORT_TOOL)
        return _ERROR, None
    status = (_OK if result.exported else _SKIP) if pending is None else _ERROR
    if result.clean:
        return status, None
    return status, _PendingExport(url, result, paths, merge=True)


def _check_deleted(worktree: Path, commit: str, findings: _Findings,
                   url: str) -> str:
    """ Checks that no build item still lists a file the commit deleted. """
    deleted = _lines(
        _git("diff-tree", "--no-commit-id", "--name-only", "--no-renames",
             "--diff-filter=D", "-r", commit))
    if not deleted:
        return _SKIP
    found = find_references(deleted, cwd=worktree)
    if not found:
        return _OK
    detail = [
        f"{item} still lists {path}" for path in sorted(found)
        for item in sorted(found[path])
    ]
    findings.error(
        f"In {url}, the commit deletes files which a build item still lists, "
        "so the build specification refers to files which do not exist:",
        "\n".join(detail))
    return _ERROR


def _check_unlisted(worktree: Path, commit: str, findings: _Findings,
                    url: str) -> str:
    """ Checks that a file which the commit removes from a build item of the
    builds without RTEMS_QUAL stays in a build item, unless the commit deletes
    it.  Otherwise, no build contains the file at this commit. """
    removed: set[str] = set()
    for path in _get_files(commit):
        if _EXTRA_LIST.fullmatch(path):
            old = set(_get_sources(_load_build_item(f"{commit}^", path)))
            new = set(_get_sources(_load_build_item(commit, path)))
            removed.update(old - new)
    existing = sorted(name for name in removed
                      if (worktree / name).is_file())
    if not existing:
        return _SKIP
    found = find_references(existing, cwd=worktree)
    unlisted = [name for name in existing if name not in found]
    if not unlisted:
        return _OK
    findings.error(
        f"In {url}, the commit removes files from a build item of the builds "
        "without RTEMS_QUAL, and no build item lists them, so no build "
        "contains them.  Move each file in one commit into the build item "
        "which takes it over:", "\n".join(unlisted))
    return _ERROR


def _combine(first: str, second: str) -> str:
    """ Returns the status of two checks which share a column. """
    if _ERROR in (first, second):
        return _ERROR
    if first == _SKIP:
        return second
    return first if second == _SKIP else _OK


def _check_extractable(repository: Path, upstream_ref: str,
                       commits: list[tuple[str,
                                           str]], categories: dict[str,
                                                                   list[str]],
                       originals: dict[str, str], findings: _Findings) -> None:
    """ Checks that the upstreamable commits apply to the upstream branch. """
    source = [
        commit for commit, _ in commits
        if categories[commit] == [CATEGORY_SOURCE]
    ]
    if not source:
        return
    logging.info("check that %d upstreamable commits apply to %s", len(source),
                 upstream_ref)
    with tempfile.TemporaryDirectory() as tmp_dir:
        worktree = Path(tmp_dir) / "extract"
        _git("worktree", "add", "--detach", str(worktree), upstream_ref,
             cwd=repository)
        try:
            for commit in source:
                if not _git_ok("cherry-pick", "--no-commit", commit,
                               cwd=worktree):
                    conflicts = _lines(
                        _git("diff", "--name-only", "--diff-filter=U",
                             cwd=worktree))
                    subprocess.run(["git", "cherry-pick", "--quit"],
                                   cwd=worktree,
                                   check=False,
                                   capture_output=True)
                    # The rtems.org baseline is frozen, so the result is a
                    # note for a later upstream submission.
                    findings.warning(
                        f"The commit `{originals.get(commit, commit)[:10]}` "
                        "does not apply to "
                        f"`{upstream_ref}`.  A submission to the rtems.org "
                        "repository would conflict in:", "\n".join(conflicts))
                    return
                # A runner of the CI has no committer identity.  The commit
                # exists only in the temporary worktree.
                _git("-c",
                     "user.name=inspect_changes",
                     "-c",
                     "user.email=inspect_changes@invalid",
                     "commit",
                     "--no-edit",
                     "--no-verify",
                     "--allow-empty",
                     "-C",
                     commit,
                     cwd=worktree)
        finally:
            subprocess.run(
                ["git", "worktree", "remove", "--force",
                 str(worktree)],
                cwd=repository,
                check=False,
                capture_output=True)


def _get_list_changes(commit: str, path: str) -> dict[str, int] | None:
    """ Returns the net number of list entries per file name which the commit
    adds to the build item.  Returns None, if the commit changes another line
    of the build item. """
    counts: dict[str, int] = {}
    diff = _git("diff-tree", "-p", "-U0", "--no-commit-id", "--no-renames",
                commit, "--", path)
    for line in diff.splitlines():
        if line.startswith(("+++", "---")) or line[:1] not in ("+", "-"):
            continue
        match = _LIST_ENTRY.fullmatch(line[1:])
        if match is None:
            return None
        name = match.group(1)
        counts[name] = counts.get(name, 0) + (1 if line[0] == "+" else -1)
    return {name: count for name, count in counts.items() if count != 0}


def _add_list_changes(total: dict[str, int], changes: dict[str, int]) -> None:
    for name, count in changes.items():
        total[name] = total.get(name, 0) + count


def _is_build_move(commit: str, files: list[str]) -> bool:
    """ Returns true, if the commit only moves list entries between build items
    of the category source and build items of the category build-qual. """
    source: dict[str, int] = {}
    qual: dict[str, int] = {}
    for path in files:
        if not path.startswith("spec/build/") or not path.endswith(".yml"):
            return False
        changes = _get_list_changes(commit, path)
        if changes is None:
            return False
        if get_category(path) == CATEGORY_BUILD_QUAL:
            _add_list_changes(qual, changes)
        else:
            _add_list_changes(source, changes)
    source = {name: count for name, count in source.items() if count != 0}
    qual = {name: -count for name, count in qual.items() if count != 0}
    return bool(source) and source == qual


def _load_build_item(revision: str, path: str) -> Any:
    if not _git_ok("cat-file", "-e", f"{revision}:{path}"):
        return None
    return yaml.safe_load(_git("show", f"{revision}:{path}"))


def _get_identity(data: dict) -> tuple:
    """ Returns the scalar members of the dictionary which identify it as an
    element of a list.  A reason is free text and identifies nothing. """
    return tuple(
        sorted((key, value) for key, value in data.items()
               if not isinstance(value, (dict, list)) and key != "reason"))


def _add_records(data: Any, context: tuple, records: dict[tuple, int],
                 sign: int) -> None:
    """ Adds a record with the sign for each scalar list element and for each
    list element without nested lists or dictionaries.  The context of a
    record names the keys and the identities of the enclosing elements.  The
    copyrights belong to no build. """
    if isinstance(data, dict):
        for key, value in data.items():
            if key == "copyrights":
                continue
            if isinstance(value, dict):
                _add_records(value, context + ((key, _get_identity(value)), ),
                             records, sign)
            elif isinstance(value, list):
                _add_records(value, context + (key, ), records, sign)
        return
    for value in data:
        if isinstance(value, dict):
            identity = _get_identity(value)
            if any(isinstance(item, (dict, list)) for item in value.values()):
                _add_records(value, context + (identity, ), records, sign)
            else:
                record = (context, identity)
                records[record] = records.get(record, 0) + sign
        elif isinstance(value, list):
            _add_records(value, context + ((), ), records, sign)
        else:
            record = (context, str(value))
            records[record] = records.get(record, 0) + sign


def _get_attributes(data: dict) -> dict:
    return {
        key: value
        for key, value in data.items() if not isinstance(value, list)
    }


def _get_uid(path: str) -> str:
    return path[len("spec"):-len(".yml")]


def _resolve_uid(base: str, uid: str) -> str:
    if uid.startswith("/"):
        return uid
    return os.path.normpath(os.path.join(os.path.dirname(base), uid))


def _is_build_split(commit: str, files: list[str]) -> bool:
    """ Returns true, if the commit adds build items of the category
    build-qual and moves list entries of build items of the category source
    into the build items of the builds without RTEMS_QUAL.  The source build
    items may gain links to the new build items.  The builds without
    RTEMS_QUAL then build the same files as before. """
    # pylint: disable=too-many-return-statements
    status = _lines(
        _git("diff-tree", "--no-commit-id", "--name-status", "--no-renames",
             "-r", commit))
    added = {line.split()[1] for line in status if line.startswith("A")}
    new_uids = {
        _get_uid(path)
        for path in added if get_category(path) == CATEGORY_BUILD_QUAL
    }
    if not new_uids:
        return False
    moved: dict[tuple, int] = {}
    extra: dict[tuple, int] = {}
    for path in files:
        if not path.startswith("spec/build/") or not path.endswith(".yml"):
            return False
        old = _load_build_item(f"{commit}^", path)
        new = _load_build_item(commit, path)
        if new is None:
            return False
        if get_category(path) == CATEGORY_SOURCE:
            if old is None or _get_attributes(old) != _get_attributes(new):
                return False
            if "links" in new:
                uid = _get_uid(path)
                old_links = old.get("links", [])
                new["links"] = [
                    link for link in new["links"]
                    if link in old_links or _resolve_uid(
                        uid, link.get("uid", "")) not in new_uids
                ]
            _add_records(old, (), moved, 1)
            _add_records(new, (), moved, -1)
        elif _EXTRA_LIST.fullmatch(path):
            if old is None:
                if new.get("enabled-by") != {"not": "RTEMS_QUAL"}:
                    return False
            else:
                if _get_attributes(old) != _get_attributes(new):
                    return False
                _add_records(old, (), extra, -1)
            _add_records(new, (), extra, 1)
    moved = {record: count for record, count in moved.items() if count != 0}
    extra = {record: count for record, count in extra.items() if count != 0}
    return bool(moved) and all(count > 0
                               for count in moved.values()) and moved == extra


def _is_mixed(commit: str, files: list[str]) -> bool:
    """ Returns true, if the build items of the category build-qual which the
    commit changes are build items of the builds without RTEMS_QUAL, and if the
    commit registers in them only the files which it adds or deletes. """
    status = _lines(
        _git("diff-tree", "--no-commit-id", "--name-status", "--no-renames",
             "-r", commit))
    added = {line.split()[1] for line in status if line.startswith("A")}
    deleted = {line.split()[1] for line in status if line.startswith("D")}
    entries: dict[str, int] = {}
    for path in files:
        if get_category(path) != CATEGORY_BUILD_QUAL:
            continue
        if not _EXTRA_LIST.fullmatch(path):
            return False
        changes = _get_list_changes(commit, path)
        if changes is None:
            return False
        _add_list_changes(entries, changes)
    for name, count in entries.items():
        if count > 0 and name not in added:
            return False
        if count < 0 and name not in deleted:
            return False
    return True


def _get_sources(data: Any) -> list[str]:
    if not isinstance(data, dict):
        return []
    return data.get("source") or []


def _strip_sources(data: Any) -> Any:
    if not isinstance(data, dict):
        return data
    return {
        key: value
        for key, value in data.items()
        if key not in ("copyrights", "source")
    }


def _lists_in_directory(revision: str, directory: str, name: str,
                        category: str | None) -> bool:
    """ Returns true, if a build item of the directory and of the category
    lists the file.  A category of None stands for every category. """
    for path in _lines(_git("ls-tree", "--name-only", revision,
                            f"{directory}/")):
        if not path.endswith(".yml"):
            continue
        if category is not None and get_category(path) != category:
            continue
        if name in _get_sources(_load_build_item(revision, path)):
            return True
    return False


def _follows_source(commit: str, files: list[str]) -> bool:
    """ Returns true, if the build items of the category build-qual which the
    commit changes only follow the source change of the commit.  An entry may
    leave such a build item, if the commit deletes its file or if no build
    item of the directory lists the file any more.  An entry may join such a
    build item, if the commit adds its file or if a source build item of the
    directory listed the file before.  A build item which the commit moves
    keeps its other attributes. """
    # pylint: disable=too-many-locals
    status = _lines(
        _git("diff-tree", "--no-commit-id", "--name-status", "--no-renames",
             "-r", commit))
    added = {line.split()[1] for line in status if line.startswith("A")}
    deleted = {line.split()[1] for line in status if line.startswith("D")}
    qual = [path for path in files if get_category(path) == CATEGORY_BUILD_QUAL]
    old_dirs: dict[str, str] = {}
    new_dirs: dict[str, str] = {}
    counts: dict[str, int] = {}
    moved: dict[str, list[Any]] = {}
    for path in qual:
        if not path.startswith("spec/build/") or not path.endswith(".yml"):
            return False
        old = _load_build_item(f"{commit}^", path)
        new = _load_build_item(commit, path)
        if old is not None and new is not None:
            if _strip_sources(old) != _strip_sources(new):
                return False
        else:
            moved.setdefault(os.path.basename(path), []).append(
                _strip_sources(old if new is None else new))
        for name in _get_sources(old):
            counts[name] = counts.get(name, 0) - 1
            old_dirs[name] = os.path.dirname(path)
        for name in _get_sources(new):
            counts[name] = counts.get(name, 0) + 1
            new_dirs[name] = os.path.dirname(path)
    for items in moved.values():
        if len(items) != 2 or items[0] != items[1]:
            return False
    for name, count in counts.items():
        if count < 0 and name not in deleted and _lists_in_directory(
                commit, old_dirs[name], name, None):
            return False
        if count > 0 and name not in added and not _lists_in_directory(
                f"{commit}^", new_dirs[name], name, CATEGORY_SOURCE):
            return False
    return True


def _get_categories(commit: str) -> list[str]:
    files = _get_files(commit)
    found = sorted({get_category(f) for f in files})
    if found == sorted(_MIXED):
        if _is_build_move(commit, files) or _is_build_split(commit, files):
            return [CATEGORY_BUILD_QUAL]
        if _is_mixed(commit, files) or _follows_source(commit, files):
            return list(_MIXED)
    return found


def _is_source(found: list[str]) -> bool:
    return found in ([CATEGORY_SOURCE], _MIXED)


def _continues_run(commit_rows: list[tuple[str, bool, str]],
                   categories: dict[str, list[str]], index: int) -> bool:
    """ Returns true, if a source commit follows the commit of the index.  A
    commit of the category build-qual in between does not end the run. """
    for commit, is_merge, _ in commit_rows[index + 1:]:
        if is_merge:
            return False
        found = categories[commit]
        if found != [CATEGORY_BUILD_QUAL]:
            return _is_source(found)
    return False


def _check_subject(subject: str, found: list[str], findings: _Findings,
                   url: str) -> None:
    for category in _SUBJECT_CATEGORIES:
        prefix = f"{category}: "
        if found == [category] and not subject.startswith(prefix):
            findings.error(f"In {url}, the subject of a `{category}` commit "
                           f"does not start with `{prefix}`.")
        elif found != [category] and subject.startswith(prefix):
            findings.error(
                f"In {url}, the subject starts with `{prefix}`, but the "
                f"change set belongs to: {', '.join(found)}.")


def _check_commit(
        worktree: Path, commit: str, subject: str, found: list[str],
        pending: _PendingExport | None, continues: bool, findings: _Findings,
        url: str) -> tuple[str, str, str, _PendingExport | None]:
    """ Checks a commit which is no merge.  The commit is checked out. """
    # pylint: disable=too-many-arguments
    # pylint: disable=too-many-positional-arguments
    files = _get_files(commit)
    if found != _MIXED and (len(found) != 1 or CATEGORY_UNKNOWN in found):
        hint = ""
        if found == sorted(_MIXED):
            hint = ("  A commit of both categories may only register the "
                    "files which it adds or deletes in a build item which "
                    "ends in `extra.yml`, or only move list entries between "
                    "build items, or add build items of the pre-qualified "
                    "build which take over list entries for the builds "
                    "without RTEMS_QUAL, or only follow the files which the "
                    "commit adds, deletes or stops to list.")
        findings.error(
            f"In {url}, the change set belongs to more than one category: "
            f"{', '.join(found)}.  Split it into one commit per category."
            f"{hint}")
    _check_subject(subject, found, findings, url)
    existing = _get_existing_files(commit, files)
    items = [
        f for f in existing if f.startswith("spec/") and f.endswith(".yml")
    ]
    fmt = _check_spec_format(worktree, items, findings, f"In {url}")
    export = _SKIP
    # A change of the build items of the pre-qualified build changes no
    # generated file, so a pending export passes such a commit unchanged.
    exports = found != [CATEGORY_BUILD_QUAL] and (pending is not None or any(
        f.startswith("spec/") or f.endswith(_C_SUFFIXES) for f in files))
    if exports and _has_export_configuration(worktree):
        export, pending = _check_export(worktree, found, files, pending,
                                        continues, findings, url)
    deleted = _combine(_check_deleted(worktree, commit, findings, url),
                       _check_unlisted(worktree, commit, findings, url))
    return fmt, export, deleted, pending


def _get_repository_path() -> Path:
    repository = Path(".").absolute()
    while not (repository / ".git").exists():
        if repository.parent == repository:
            raise RuntimeError("no Git repository found")
        repository = repository.parent
    return repository


def _is_update_merge(merge: str, base_ref: str) -> bool:
    """ Is true, if the merge brings in nothing but commits of the base, as the
    branch update of a pull request does. """
    parents = _git("rev-list", "--parents", "-n", "1", merge).split()[2:]
    return all(
        _git_ok("merge-base", "--is-ancestor", parent, base_ref)
        for parent in parents)


def _rebase_change_set(repository: Path, base_ref: str, head_ref: str,
                       findings: _Findings) -> tuple[str, dict[str, str]]:
    """ Rebases the commits of a change set onto the base if each of its merges
    only updates the branch.  Returns the head to inspect and the original
    commit of each rebased commit.  Another merge, such as a merge of
    Harmonia, keeps the change set as it is. """
    merges = _lines(_git("rev-list", "--merges", f"{base_ref}..{head_ref}"))
    if not merges or not all(_is_update_merge(m, base_ref) for m in merges):
        return head_ref, {}
    commits = _lines(
        _git("rev-list", "--reverse", "--topo-order", "--no-merges",
             f"{base_ref}..{head_ref}"))
    originals: dict[str, str] = {}
    skipped: list[str] = []
    with tempfile.TemporaryDirectory() as tmp_dir:
        worktree = Path(tmp_dir) / "rebase"
        _git("worktree",
             "add",
             "--detach",
             str(worktree),
             base_ref,
             cwd=repository)
        try:
            for commit in commits:
                if not _git_ok(
                        "cherry-pick", "--no-commit", commit, cwd=worktree):
                    conflicts = _lines(
                        _git("diff",
                             "--name-only",
                             "--diff-filter=U",
                             cwd=worktree))
                    findings.error(
                        f"The commit `{commit[:10]}` does not apply to the "
                        f"base `{base_ref}`.  Rebase the change set onto the "
                        "base.  It conflicts in:", "\n".join(conflicts))
                    return head_ref, {}
                if _git_ok("diff", "--cached", "--quiet", cwd=worktree):
                    skipped.append(commit)
                    continue
                # A runner of the CI has no committer identity.  The commit
                # exists only in the object store of the repository.
                _git("-c",
                     "user.name=inspect_changes",
                     "-c",
                     "user.email=inspect_changes@invalid",
                     "commit",
                     "--no-edit",
                     "--no-verify",
                     "-C",
                     commit,
                     cwd=worktree)
                rebased = _git("rev-parse", "HEAD", cwd=worktree).strip()
                originals[rebased] = commit
            head = _git("rev-parse", "HEAD", cwd=worktree).strip()
        finally:
            subprocess.run(["git", "cherry-pick", "--quit"],
                           cwd=worktree,
                           check=False,
                           capture_output=True)
            subprocess.run(
                ["git", "worktree", "remove", "--force",
                 str(worktree)],
                cwd=repository,
                check=False,
                capture_output=True)
    findings.warning(
        "The merges of the change set only bring in the base.  The inspection "
        f"checks the commits of the change set rebased onto `{base_ref}`.")
    if skipped:
        findings.warning(
            "These commits change nothing on top of the base:",
            "\n".join(f"{c[:10]} {_git('log', '-1', '--format=%s', c).strip()}"
                      for c in skipped))
    return head, originals


def _export_worktree(worktree: Path) -> int:
    """ Exports all items of the worktree and writes the result in JSON format
    to the standard output. """
    result = _run_export(worktree, [])
    if result is None:
        sys.stderr.write(f"{_NO_EXPORT_TOOL}\n")
        return 1
    sys.stdout.write(result.to_json())
    return 0


def _export_only(commit: str) -> int:
    """ Exports all items of the commit with its own tools and stores the
    result.  Returns 1 if the export does not reproduce the tree. """
    try:
        result = _get_tree_export(_get_repository_path(), commit)
    except _ExportError as err:
        sys.stderr.write(f"{err}\n")
        return 1
    if result is None:
        sys.stdout.write(f"The commit {commit} has no export configuration.\n")
        return 0
    if result.clean:
        sys.stdout.write(f"The export of all items reproduces {commit}.\n")
        return 0
    sys.stdout.write(f"The export of all items does not reproduce {commit}:\n"
                     f"{result.describe()}\n")
    return 1


def _get_action_uids(base_ref: str, head_ref: str) -> list[str]:
    """ Returns the UIDs of the action requirements which the change set adds
    or modifies. """
    uids: list[str] = []
    for path in _lines(
            _git("diff", "--name-only", "--diff-filter=d", base_ref,
                 head_ref)):
        if path.startswith("spec/") and path.endswith(".yml") and \
                _ACTION.search(_git("show", f"{head_ref}:{path}")):
            uids.append(path[len("spec"):-len(".yml")])
    return uids


def _get_action_maps(repository: Path, base_ref: str, head_ref: str,
                     findings: _Findings) -> CommonMarkContent:
    """ Returns the compact transition maps of the action requirements which
    the change set adds or modifies.  The view renders the tree of the
    repository, so it has to be at the head. """
    content = CommonMarkContent(context="CC-BY-SA-4.0")
    uids = _get_action_uids(base_ref, head_ref)
    if not uids:
        return content
    if _git("rev-parse", "HEAD") != _git("rev-parse", head_ref):
        findings.warning(
            f"The repository is not at the head `{head_ref}`.  The "
            "transition maps are skipped.")
        return content
    blocks: list[str] = []
    size = 0
    rest: list[str] = []
    for uid in uids:
        if rest:
            rest.append(uid)
            continue
        result = subprocess.run([
            "make", "-s", "--no-print-directory", "action-maps",
            *_ACTION_MAP_PACKAGE, f"UIDS={uid}"
        ],
                                cwd=repository,
                                check=False,
                                capture_output=True,
                                encoding="utf-8")
        if result.returncode != 0:
            findings.warning(f"The transition map of `{uid}` failed:",
                             result.stderr)
            continue
        block = (f"<details>\n<summary><code>{uid}</code></summary>\n\n"
                 f"{result.stdout.strip()}\n\n</details>")
        if blocks and size + len(block) > _ACTION_MAP_BUDGET:
            rest.append(uid)
            continue
        blocks.append(block)
        size += len(block)
    if not blocks and not rest:
        return content
    content.add("### Transition maps")
    for block in blocks:
        content.add(block)
    if rest:
        content.add("The comment has no room for the transition maps of "
                    "these items.  Run `make action-maps "
                    f"{' '.join(_ACTION_MAP_PACKAGE)} UIDS=...` to view them:")
        content.add_list([f"`{uid}`" for uid in rest])
    return content


def main(argv: list[str]) -> int:
    """ Inspects the change set of a pull request. """

    def _add_arguments(parser):
        parser.add_argument("--export-only",
                            metavar="COMMIT",
                            help="export all items of the commit with its "
                            "own tools, store the result, and inspect "
                            "nothing else")
        parser.add_argument("--export-worktree",
                            metavar="DIRECTORY",
                            help="export all items of the worktree with the "
                            "tools of this environment and write the result "
                            "in JSON format to the standard output")
        parser.add_argument("--upstream-ref",
                            help="the reference of the rtems.org repository "
                            "mirror.  Without it, the category invariant, the "
                            "exclusion of upstream commits and the "
                            "extractability check do not run.")
        parser.add_argument("--output",
                            help="write the report to this file instead of "
                            "the standard output")
        parser.add_argument("url",
                            metavar="URL",
                            nargs="?",
                            help="the repository URL")
        parser.add_argument("base_ref",
                            metavar="BASE_REF",
                            nargs="?",
                            help="the base Git reference")
        parser.add_argument("head_ref",
                            metavar="HEAD_REF",
                            nargs="?",
                            help="the head Git reference")

    args = get_arguments(argv[1:],
                         description=sys.modules[__name__].__doc__,
                         add_arguments=(_add_arguments, ))
    if args.export_worktree:
        return _export_worktree(Path(args.export_worktree))
    if args.export_only:
        return _export_only(args.export_only)
    if args.head_ref is None:
        sys.stderr.write("URL, BASE_REF and HEAD_REF are required\n")
        return 2
    if args.output:
        # A run which stops before the end writes no report.  A report of a
        # previous run then reads as the result of this run.
        Path(args.output).unlink(missing_ok=True)
    repository = _get_repository_path()
    base_ref = args.base_ref
    head_ref = args.head_ref
    url = args.url
    findings = _Findings()
    has_upstream = args.upstream_ref is not None and _git_ok(
        "rev-parse", "--verify", f"{args.upstream_ref}^{{commit}}")
    if has_upstream:
        _check_invariant(args.upstream_ref, findings)
    elif args.upstream_ref is not None:
        findings.warning(
            f"The upstream reference `{args.upstream_ref}` does not exist.  "
            "The category invariant and the extractability check are skipped.")
    exclude_ref = args.upstream_ref if has_upstream else None
    inspect_ref, originals = _rebase_change_set(repository, base_ref, head_ref,
                                                findings)
    commits = _get_commits(base_ref, inspect_ref, exclude_ref)
    commit_rows = _get_rows(base_ref, inspect_ref, exclude_ref)
    logging.info("inspect %d commits in %s..%s", len(commit_rows), base_ref,
                 inspect_ref)
    rows = [["Subject", "Category", "Format", "Export", "Sources", "Status"]]
    categories = {commit: _get_categories(commit) for commit, _ in commits}
    # The export covers the items which the change set touches and the files
    # which they affect.
    changed = _lines(_git("diff", "--name-only", base_ref, inspect_ref))
    with tempfile.TemporaryDirectory() as tmp_dir:
        worktree = Path(tmp_dir) / "inspect"
        _git("worktree",
             "add",
             "--detach",
             str(worktree),
             inspect_ref,
             cwd=repository)
        pending: _PendingExport | None = None
        pending_row: list[str] = []
        try:
            errors_before = findings.error_count
            base = _check_base(worktree, repository, base_ref, findings)
            if findings.error_count != errors_before:
                base_status = _ERROR
            else:
                base_status = _OK if base.clean else _WARNING
            rows.append([
                f"Base `{base_ref}`", "", base.fmt, base.export, _SKIP,
                base_status
            ])
            base_row = rows[-1]
            dirty_base = not base.clean
            for index, (commit, is_merge, subject) in enumerate(commit_rows):
                commit_url = f"{url}/commit/{originals.get(commit, commit)}"
                errors_before = findings.error_count
                _git("checkout", "--detach", commit, cwd=worktree)
                if is_merge:
                    export, pending = _check_merge(worktree, commit, pending,
                                                   findings, commit_url)
                    fmt = _SKIP
                    deleted = _SKIP
                    found = [_MERGE]
                else:
                    found = categories[commit]
                    fmt, export, deleted, pending = _check_commit(
                        worktree, commit, subject, found, pending,
                        _continues_run(commit_rows, categories, index),
                        findings, commit_url)
                if dirty_base:
                    dirty_base = False
                    tree = _check_tree(worktree, [], False, changed)
                    if not tree.clean:
                        findings.error(
                            f"The base `{base_ref}` of the change set is not "
                            f"clean, and the first commit {commit_url} does "
                            "not make the tree clean:",
                            "\n".join(tree.details))
                        base_row[-1] = _ERROR
                status = (_OK if findings.error_count == errors_before else
                          _ERROR)
                rows.append([
                    f"[{subject}]({commit_url})", ", ".join(found), fmt,
                    export, deleted, status
                ])
                if pending is not None and pending.url == commit_url:
                    pending_row = rows[-1]
            if pending is not None:
                pending_row[-1] = _ERROR
                missing = "items" if pending.merge else "generated files"
                findings.error(
                    f"In {pending.url}, the export does not reproduce the "
                    f"tree, and no commit follows which provides the "
                    f"{missing}:", pending.result.describe())
            errors_before = findings.error_count
            head = _check_head(worktree, base_ref, inspect_ref, changed,
                               findings, head_ref)
            rows.append([
                f"Head `{head_ref}`", "", head.fmt, head.export, _SKIP,
                _OK if findings.error_count == errors_before else _ERROR
            ])
        finally:
            subprocess.run(
                ["git", "worktree", "remove", "--force",
                 str(worktree)],
                cwd=repository,
                check=False,
                capture_output=True)
    if has_upstream:
        _check_extractable(repository, args.upstream_ref, commits, categories,
                           originals, findings)
    action_maps = _get_action_maps(repository, base_ref, head_ref, findings)
    content = CommonMarkContent(context="CC-BY-SA-4.0")
    content.add_simple_table(rows)
    content.add(findings.content)
    content.add(action_maps)
    report = str(content)
    if args.output:
        Path(args.output).write_text(report, encoding="utf-8")
    else:
        sys.stdout.write(report)
    return 1 if findings.error_count else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
