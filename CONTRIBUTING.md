# Contributing

This repository holds the pre-qualified RTEMS of embedded brains. The
[Software Development Handbook](https://embedded-brains.github.io/rtems-docs-ecss/doc/technical-notes/sdh/index.html)
states the rules for the code, the specification items and the documentation.

## Issues

Report an issue in the
[issue tracker](https://github.com/embedded-brains/rtems/issues) of this
repository. Name the branch, the BSP and the configuration. Attach the test
output where a test fails.

## Branches

| Branch    | Content                                                                                          | Changes enter through                            |
| --------- | ------------------------------------------------------------------------------------------------ | ------------------------------------------------ |
| `eb/main` | the baseline, the fixes of the regression test runs, and the build and CI infrastructure         | a pull request of a maintainer against `eb/main` |
| `eb/qual` | `eb/main` plus the specification items in `spec/` and the pre-qualified RTEMS, ready for an ISVV | a pull request against `eb/qual`                 |

Open your pull request against `eb/qual`. This holds for every change of a
contributor, also for a kernel or BSP fix. A change of `eb/main` reaches every
branch, so a maintainer makes it.

A maintainer changes `eb/main` only for content which all branches need:

- a fix which the regression test runs of `eb/main` need,
- a change of the CI or of the tooling,
- a change of the files which build and test RTEMS.

A fix in a pull request against `eb/qual` stays on `eb/qual`. A maintainer
moves it to `eb/main` only where `eb/main` needs it.

The workflow Harmonia merges every change of `eb/main` into `eb/qual` through a
pull request. A maintainer merges it with "Create a merge commit". Never merge
it with "Rebase and merge" or "Squash and merge". These copy the commits of
`eb/main` into `eb/qual`, and the next Harmonia pull request offers the same
changes again.

A change of a specification item enters `eb/qual` in one pull request. The pull
request holds the item, the generated files and the build items of the
generated tests. A kernel fix which the tests need is a `source` commit of the
same pull request, before the commits of the item.

### Merge requests on rtems.org

Open a merge request on
[gitlab.rtems.org](https://gitlab.rtems.org/rtems/rtos/rtems) in parallel to
your pull request. Submit the `source` commits which you want in the RTEMS
mainline. A maintainer later rebases this repository onto a new baseline, for
example after an RTEMS release. A commit which rtems.org accepted then drops
out of the rebase, so the gap to the mainline shrinks.

The merge request is not a condition of the merge of your pull request. It
follows the rules of rtems.org. The
[Software Development Handbook](https://embedded-brains.github.io/rtems-docs-ecss/doc/technical-notes/sdh/index.html)
gives the steps.

### Linearize eb/qual

After the end of a project, a maintainer rebases `eb/qual` onto `eb/main`. The
rebase drops the merge commits of Harmonia, so the history becomes linear.

1. Make sure that no pull request against `eb/qual` is open.

2. Merge all changes of `eb/main` into `eb/qual` through Harmonia.

3. Update the local branches `eb/main` and `eb/qual`, then rebase:

   ```sh
   git switch -c linearize eb/qual
   git rebase eb/main
   ```

4. Where the rebase stops on a copy of an `eb/main` commit, run
   `git rebase --skip`. Resolve any other stop.

5. Do the checks below.

6. Push with a lease on the old tip:

   ```sh
   git push --force-with-lease=eb/qual:<old tip> <remote> linearize:eb/qual
   ```

7. Tell the owners of branches and worktrees on `eb/qual` to rebase them.

| Check                      | Command                                                     | Expected result                                                       |
| -------------------------- | ----------------------------------------------------------- | --------------------------------------------------------------------- |
| no change of the tree      | `git diff eb/qual linearize`                                | no output                                                             |
| no lost commit             | `git range-diff eb/main..eb/qual eb/main..linearize`        | each commit which the rebase dropped is a copy of an `eb/main` commit |
| delivered commits are kept | `python3 .github/check_delivered_spec.py linearize eb/main` | exit status 0                                                         |

A difference in the tree means a lost conflict resolution of a merge commit.

## Commit messages

A commit holds the files of one category. The category gives the form of the
subject:

| Category     | Paths                                                                     | Subject                 |
| ------------ | ------------------------------------------------------------------------- | ----------------------- |
| `source`     | the RTEMS source tree, which exists in the rtems.org repository           | `<scope>: <Summary>`    |
| `spec`       | `spec/` outside `spec/build/`                                             | `spec: <Summary>`       |
| `build-qual` | the items in `spec/build/` whose name ends in `extra.yml` or `qual.yml`   | `build-qual: <Summary>` |
| `pkg`        | the package files, for example `Makefile`, `spec-pkg-bsps/` and this file | `pkg: <Summary>`        |
| `ci`         | `.github/`                                                                | `ci: <Summary>`         |

The table `_CATEGORIES` and the pattern `_BUILD_QUAL` in
`.github/inspect_changes.py` assign the category of a path. A commit of another
category does not use the prefix `spec:`, `build-qual:`, `pkg:` or `ci:`. A
`spec` commit may leave its generated files to the `source` commits which
follow it. A `build-qual` commit between them does not end this run. The last
`source` commit of the run must provide the generated files.

Two cases combine the categories `source` and `build-qual`:

| Commit                                                                                      | Category               | Subject                 |
| ------------------------------------------------------------------------------------------- | ---------------------- | ----------------------- |
| moves only list entries between a `source` build item and a `build-qual` build item         | `build-qual`           | `build-qual: <Summary>` |
| registers the files which it adds or deletes in a build item whose name ends in `extra.yml` | `source`, `build-qual` | `<scope>: <Summary>`    |

A file which leaves an `extra.yml` build item enters another build item in the
same commit, unless the commit deletes the file. Otherwise no build contains
the file at that commit. A `build-qual` commit moves such a file into the
library of the pre-qualified build before the test which needs it. The coverage
of the file holds at the commit of the test and not at the move.

The scope of a `source` subject names the area of the change, as the
[commit header guidance](https://docs.rtems.org/docs/main/eng/vc-users.html#commit-header)
of RTEMS describes. An example is
`bsps/aarch64/raspberrypi: Add framebuffer driver`. The subject has at most 50
characters. The second line is blank. The body wraps at 72 columns.

The body states the problem, then the solution in the imperative. Reference an
issue with `Closes #NNNN`.

An assisted commit carries `Assisted-by:` immediately before `Signed-off-by:`:

```
Assisted-by: Claude:claude-opus-5-5 claude-code
Signed-off-by: Jane Doe <jane.doe@example.com>
```

`Signed-off-by:` certifies the [Developer Certificate of Origin](DCO.txt). Add
it with `git commit -s`. Use your own name, never the name of an assistant.

## Local checks

These commands run the checks of the CI on your machine:

| Command                                                 | Check                                                   |
| ------------------------------------------------------- | ------------------------------------------------------- |
| `make tools TOOLS_ARCH=<arch>`                          | builds the tools of an architecture                     |
| `make analyzers`                                        | builds the static analysis tools                        |
| `make image UBUNTU=<version>`                           | builds the image of the package build                   |
| `make bsps TOOLS_ARCH=<arch>`                           | builds all BSPs of an architecture                      |
| `make tests TOOLS_ARCH=<arch>`                          | runs the test suites on the simulators                  |
| `make config-tests CONFIG=<name>`                       | builds a special configuration and runs its test suites |
| `make pkg TOOLS_ARCH=sparc PKG_BSP=<bsp>`               | builds a package                                        |
| `python .github/inspect_changes.py <URL> <base> <head>` | inspects the commits of a change set                    |

The inspection needs the tools of `.venv/bin` in `PATH`. `make prepare` creates
the virtual environment. The inspection uses `uv` to export all items of the
base with the tools which the base pins. It stores the result in
`tmp/inspect-changes/`, so the next inspection of the same base reuses it.

`BSPS=<regex>` restricts `make bsps` and `make tests` to the BSPs whose full
name matches the extended regular expression, such as `BSPS='arm/lm3s.*'`.
`BSPS_INVERT=1` selects the BSPs which do not match it.

`make tests` and Sisyphos test the BSPs whose target in `bin/run_tests.py` has
`ci=True`. These are one BSP of each processor family and simulator, without
the BSPs of the packages, which Zerberus tests.
`python3 bin/run_tests.py run <bsp>` tests each other target locally.

`python3 bin/run_tests.py configurations` lists the special configurations. The
test runner items scale the measured test durations by four. The CI runner is
slower than the host which measured them, and the package build and the
simulator tests share this margin. `TIMEOUT_SCALER` overrides it for a local
run.

## Images of the CI and of the package build

`tooling/Dockerfile` gives two images for Ubuntu 24.04 and 26.04:

| Image           | Content                                                                                                                            |
| --------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| `rtems-ci`      | the host packages of the CI builds and the static analysis tools of `spec-pkg-analyzers/` in `/opt/analyzers/`, which `PATH` names |
| `rtems-package` | the CI image with TeX, the PDF tools and MinGW for a package build with its documents                                              |

The RTEMS tools are not part of the images. `make tools` builds them. The CI
builds and publishes only the CI image.

`make image UBUNTU=26.04` builds `rtems-ci:ubuntu26.04` and
`rtems-package:ubuntu26.04` with Podman. `CONTAINER=docker` selects Docker. The
build needs only this repository and public source archives. It builds LLVM,
which takes about 1.5 hours on a host with four processors.

Add site-specific parts, such as a CA certificate, in a Dockerfile of your own
which starts with `FROM rtems-package:ubuntu24.04`. Your CI then uses the same
analysis tools as the CI of this repository.

The ci stage of `tooling/Dockerfile` checks the versions which `cppcheck` and
`clang` report, so that an image with other analysis tools fails to build. A
change of the patches or the options of `spec-pkg-analyzers/` raises the
version suffix in the recipe and in this check. A change of `spec/`,
`spec-pkg-analyzers/`, `bin/`, `tooling/Dockerfile`, the Makefile,
`pyproject.toml` or the lock file builds the analysis tools again.

## CI report

The workflow Olympos checks a push and a pull request of each branch.
Hephaistos, Sisyphos, Daidalos and Zerberus run in the CI image for Ubuntu
24.04. Zerberus builds the gr712rc package in the CI image for Ubuntu 26.04.
Olympos runs these jobs:

| Job        | Check                                                                                  |
| ---------- | -------------------------------------------------------------------------------------- |
| Argos      | inspects the category, the item format and the export of each commit of a pull request |
| Hephaistos | builds the tools of each architecture                                                  |
| Atlas      | builds the CI images for Ubuntu 24.04 and 26.04                                        |
| Sisyphos   | builds all BSPs of each architecture and runs their test suites, arm in two groups     |
| Daidalos   | builds each special configuration and runs its test suites                             |
| Zerberus   | builds the packages of the gr712rc, gr740 and gr765 BSPs                               |

After each push to `eb/qual`, the workflow Themis exports all items of the tip.
It fails if the export does not reproduce the tree. Argos restores the result
for the base of a pull request, because Argos exports only the items of the
change set.

The workflow Hermes posts the report of Argos and the package summaries of
Zerberus as a comment on the pull request. It updates the comment after each
push.
