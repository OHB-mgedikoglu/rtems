#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause
""" Read a package of the GitHub container registry. """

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
#
# The commands read a package through the OCI distribution API of ghcr.io.
# The environment variables GITHUB_ACTOR and TOKEN provide the credentials.
# The exit status is 0 if the package version exists, 2 if it does not exist,
# and 1 on any other error.
#
# The command fetch prints the digest of the manifest.
#
# The command wait waits for the job of a push or a manual run of the workflow
# on eb/main which publishes the package.  With recipe paths, it waits for a
# run with the same recipe and returns as soon as the package version exists.
# Without recipe paths, it waits until no such job runs, because the job moves
# the tag to a new package version.  The token needs the permission to read
# actions.

import argparse
import base64
import hashlib
import http.client
import json
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

_MISSING = 2

_ATTEMPTS = 5

_WAIT_SECONDS = 60

_MANIFEST_TYPES = ("application/vnd.oci.image.manifest.v1+json, "
                   "application/vnd.oci.image.index.v1+json, "
                   "application/vnd.docker.distribution.manifest.v2+json")


class _NoRedirect(urllib.request.HTTPRedirectHandler):

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def _open(request: urllib.request.Request, follow: bool = False):
    """
    Open the request.  Follow a redirect without the authorization header.
    """
    opener = urllib.request.build_opener(_NoRedirect)
    for attempt in range(_ATTEMPTS):
        try:
            return opener.open(request, timeout=60)
        except urllib.error.HTTPError as error:
            if follow and error.code in (301, 302, 303, 307, 308):
                return _open(urllib.request.Request(error.headers["Location"]))
            if error.code < 500 and error.code not in (408, 429):
                raise
            if attempt == _ATTEMPTS - 1:
                raise
        except (OSError, http.client.HTTPException):
            # urllib wraps an error of the request in URLError.  An error of
            # the response, such as a closed connection, passes unwrapped.
            if attempt == _ATTEMPTS - 1:
                raise
        time.sleep(10 * (attempt + 1))
    raise AssertionError("unreachable")


def _split(reference: str) -> tuple[str, str]:
    name, tag = reference.rsplit(":", 1)
    host, repository = name.split("/", 1)
    if host != "ghcr.io":
        raise ValueError(f"the registry of '{reference}' is not ghcr.io")
    return repository, tag


def _token(repository: str) -> str:
    credentials = f"{os.environ['GITHUB_ACTOR']}:{os.environ['TOKEN']}"
    query = urllib.parse.urlencode({
        "service": "ghcr.io",
        "scope": f"repository:{repository}:pull"
    })
    request = urllib.request.Request(f"https://ghcr.io/token?{query}")
    request.add_header(
        "Authorization",
        "Basic " + base64.b64encode(credentials.encode()).decode())
    with _open(request) as response:
        return json.load(response)["token"]


def _manifest(repository: str, tag: str,
              token: str) -> tuple[dict, str] | None:
    request = urllib.request.Request(
        f"https://ghcr.io/v2/{repository}/manifests/{tag}")
    request.add_header("Authorization", f"Bearer {token}")
    request.add_header("Accept", _MANIFEST_TYPES)
    try:
        with _open(request) as response:
            data = response.read()
            return json.loads(
                data), "sha256:" + hashlib.sha256(data).hexdigest()
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return None
        raise


def _fetch(repository: str, manifest: dict, title: str, token: str,
           path: str) -> None:
    digests = [
        layer["digest"] for layer in manifest["layers"] if layer.get(
            "annotations", {}).get("org.opencontainers.image.title") == title
    ]
    if len(digests) != 1:
        raise ValueError(f"the package has no single layer titled '{title}'")
    request = urllib.request.Request(
        f"https://ghcr.io/v2/{repository}/blobs/{digests[0]}")
    request.add_header("Authorization", f"Bearer {token}")
    for attempt in range(_ATTEMPTS):
        try:
            with _open(request, follow=True) as response, open(path,
                                                               "wb") as dst:
                shutil.copyfileobj(response, dst)
            return
        except (ConnectionError, TimeoutError, http.client.HTTPException):
            if attempt == _ATTEMPTS - 1:
                raise
        time.sleep(10 * (attempt + 1))


def _api(path: str) -> dict:
    request = urllib.request.Request(
        f"{os.environ['GITHUB_API_URL']}/repos/"
        f"{os.environ['GITHUB_REPOSITORY']}/{path}")
    request.add_header("Authorization", f"Bearer {os.environ['TOKEN']}")
    request.add_header("Accept", "application/vnd.github+json")
    with _open(request) as response:
        return json.load(response)


def _has_recipe(commit: str, paths: list[str]) -> bool:
    subprocess.run(["git", "fetch", "--quiet", "--depth=1", "origin", commit],
                   check=True)
    return subprocess.run(
        ["git", "diff", "--quiet", "FETCH_HEAD", "HEAD", "--"] + paths,
        check=False).returncode == 0


def _is_publishing(job: str, paths: list[str]) -> bool:
    # GITHUB_WORKFLOW_REF is OWNER/REPOSITORY/PATH@REF.
    workflow = os.environ["GITHUB_WORKFLOW_REF"].split("@",
                                                       1)[0].rsplit("/", 1)[1]
    runs = _api(f"actions/workflows/{workflow}/runs?branch=eb/main&"
                "per_page=20")["workflow_runs"]
    for run in runs:
        if run["status"] == "completed" or run["event"] not in (
                "push", "workflow_dispatch"):
            continue
        # A queued run has no jobs yet.
        jobs = _api(f"actions/runs/{run['id']}/jobs?per_page=100")["jobs"]
        if any(item["name"] == job and item["status"] == "completed"
               for item in jobs):
            continue
        if not paths or _has_recipe(run["head_sha"], paths):
            print(
                f"registry.py: wait for job '{job}' of run {run['html_url']}",
                file=sys.stderr)
            return True
    return False


def _wait(repository: str, tag: str, job: str, paths: list[str]) -> bool:
    while True:
        if paths and _manifest(repository, tag,
                               _token(repository)) is not None:
            return True
        if not _is_publishing(job, paths):
            # The job may publish between the two queries.
            return _manifest(repository, tag, _token(repository)) is not None
        time.sleep(_WAIT_SECONDS)


def main(argv: list[str]) -> int:
    """ Run the command. """
    parser = argparse.ArgumentParser(description="Read a package of ghcr.io.")
    commands = parser.add_subparsers(dest="command", required=True)
    exists = commands.add_parser("exists",
                                 help="check that the package version exists")
    exists.add_argument("reference", help="ghcr.io/OWNER/NAME:TAG")
    fetch = commands.add_parser(
        "fetch", help="write the layer with the title to the file")
    fetch.add_argument("reference", help="ghcr.io/OWNER/NAME:TAG")
    fetch.add_argument("title", help="the title annotation of the layer")
    fetch.add_argument("path", help="the file to write")
    wait = commands.add_parser(
        "wait",
        help="wait while a run of eb/main publishes the package version")
    wait.add_argument("reference", help="ghcr.io/OWNER/NAME:TAG")
    wait.add_argument("job", help="the name of the job which publishes it")
    wait.add_argument("paths",
                      nargs="*",
                      help="the paths of the recipe of the package version")
    args = parser.parse_args(argv[1:])
    try:
        repository, tag = _split(args.reference)
        if args.command == "wait":
            return 0 if _wait(repository, tag, args.job,
                              args.paths) else _MISSING
        token = _token(repository)
        found = _manifest(repository, tag, token)
        if found is None:
            return _MISSING
        if args.command == "fetch":
            manifest, digest = found
            _fetch(repository, manifest, args.title, token, args.path)
            print(digest)
    except (OSError, http.client.HTTPException, ValueError, KeyError,
            subprocess.CalledProcessError) as error:
        print(f"registry.py: {args.reference}: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
