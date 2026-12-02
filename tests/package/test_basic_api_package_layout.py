#!/usr/bin/env python3
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Regression test for the installed basic_api header layout.

Kernel builds using an installed CANN package compile with
"<arch>-linux/tikcpp/tikcfw" as an include root. Two link farms are created by
"impl/basic_api/CMakeLists.txt":

* "asc/include/interface" -> interface/ public headers
* "ascendc/include/basic_api/impl" -> internal basic_api headers

Files missing from these link farms cannot be resolved after installation even
though they exist in the source tree. The test also checks that root-relative
"impl/...", "interface/..." and "utils/..." includes used by the basic API stack
resolve through the same package layout. Includes are resolved by following the
install symlinks, so a directory link only counts when the remaining path exists
in the linked source tree.

"""

from pathlib import Path
import posixpath
import re
import unittest

REPO = Path(__file__).resolve().parents[2]
BASIC_API = REPO / "impl/basic_api"
PUBLIC_BASIC_API = REPO / "include/basic_api"
CMAKE = BASIC_API / "CMakeLists.txt"

BASIC_STACK_DIRS = (BASIC_API, REPO / "impl/utils", PUBLIC_BASIC_API, REPO / "include/utils")

ADV_LINK_FILES = (
    REPO / "impl/adv_api/cmake/kernel_headers.cmake",
    REPO / "impl/adv_api/cmake/tiling_headers.cmake",
    REPO / "impl/adv_api/cmake/kernel_impl.cmake",
)

LINK_CMAKE_FILES = (
    CMAKE,
    *ADV_LINK_FILES,
    REPO / "impl/adv_api/cmake/kernel_directory.cmake",
    REPO / "impl/adv_api/cmake/tiling_directory.cmake",
    REPO / "impl/c_api/CMakeLists.txt",
    REPO / "impl/tensor_api/CMakeLists.txt",
    REPO / "impl/utils/CMakeLists.txt",
)

PACKAGE_ROOTS = (("asc/include/", REPO / "include"), ("asc/impl/", REPO / "impl"))

INSTALL_PREFIX = "../../../../asc/"

IMPL_LINK_RE = re.compile(r'CREATE_LINK\s+(\S+)\s+[^\n"]*?ascendc/include/basic_api/impl/([^\s"\\]+)')
INTERFACE_LINK_RE = re.compile(r'CREATE_LINK\s+(\S+)\s+[^\n"]*?asc/include/interface/([^\s"\\]+)')
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.MULTILINE)
CREATE_LINK_RE = re.compile(r"CREATE_LINK\s+(\S+)\s+(\S+)")
INSTALL_PATH_RE = re.compile(r'(?:^|/)(asc(?:endc)?/[^\s"\\;,\)]+)')


def read_links(pattern):
    text = " ".join(CMAKE.read_text(encoding="utf-8").split())
    links = {}
    for source, destination in pattern.findall(text):
        links[destination.rstrip(')"')] = source
    return links


def is_covered(links, relative_path):
    parts = relative_path.split("/")
    for index in range(1, len(parts) + 1):
        if "/".join(parts[:index]) in links:
            return True
    return False


def strip_prefix(value, prefix):
    prefix_length = len(prefix)
    return value[prefix_length:]


def read_install_links(cmake):
    text = " ".join(cmake.read_text(encoding="utf-8").split())
    for source, destination in CREATE_LINK_RE.findall(text):
        match = INSTALL_PATH_RE.search(destination)
        if not match:
            continue
        if "${" in source or "$ENV" in source or source.startswith("/"):
            continue
        yield match.group(1).rstrip(')"').rstrip("/"), source


class PackageLinks:
    """Model of the symbolic link farms created by the install rules.

    Links are stored at the location where they physically end up. When a
    directory link already exists, links created below it are placed inside
    the directory the link points to, matching how the installer and the
    filesystem resolve them.
    """

    def __init__(self, cmake_files):
        self.links = {}
        for cmake in cmake_files:
            for destination, source in read_install_links(cmake):
                physical_parent = self.resolve(posixpath.dirname(destination))
                if physical_parent is None:
                    continue
                link_path = posixpath.join(physical_parent, posixpath.basename(destination))
                self.links[link_path] = posixpath.normpath(posixpath.join(physical_parent, source))

    def _longest_prefix(self, path):
        parts = path.split("/")
        for index in range(len(parts), 0, -1):
            candidate = "/".join(parts[:index])
            if candidate in self.links:
                return candidate
        return None

    def resolve(self, path):
        seen = set()
        while path not in seen:
            seen.add(path)
            prefix = self._longest_prefix(path)
            if prefix is None:
                return path
            path = posixpath.normpath(posixpath.join(self.links[prefix], strip_prefix(path, prefix).lstrip("/")))
        return None

    def exists(self, installed_path):
        physical = self.resolve(installed_path)
        if physical is None:
            return False
        for prefix, base in PACKAGE_ROOTS:
            if physical.startswith(prefix):
                return (base / strip_prefix(physical, prefix)).exists()
        return False


def interface_link_source_exists(destination, source):
    installed = posixpath.normpath(posixpath.join(posixpath.dirname("asc/include/interface/" + destination), source))
    prefix = "asc/include/"
    if not installed.startswith(prefix):
        return False
    return (REPO / "include" / strip_prefix(installed, prefix)).exists()


def adv_link_source_path(destination, source):
    installed = posixpath.normpath(posixpath.join(posixpath.dirname(destination), source))
    for prefix, base in (
        ("asc/include/adv_api/", REPO / "include/adv_api"),
        ("asc/include/utils/", REPO / "include/utils"),
        ("asc/impl/", REPO / "impl"),
    ):
        if installed.startswith(prefix):
            return base / strip_prefix(installed, prefix)
    prefix = "asc/include/tiling/"
    if installed.startswith(prefix):
        relative = strip_prefix(installed, prefix)
        for base in ("include/adv_api", "include/utils", "include"):
            candidate = REPO / base / relative
            if candidate.exists():
                return candidate
    return None


class BasicApiPackageLayout(unittest.TestCase):
    def setUp(self):
        self.impl_links = read_links(IMPL_LINK_RE)
        self.interface_links = read_links(INTERFACE_LINK_RE)
        self.package_links = PackageLinks(LINK_CMAKE_FILES)

    def test_impl_links_cover_basic_api_sources(self):
        failures = []
        for entry in sorted(BASIC_API.iterdir()):
            if entry.name == "CMakeLists.txt":
                continue
            if not is_covered(self.impl_links, entry.name):
                failures.append(entry.name)
        self.assertFalse(
            failures,
            "impl/basic_api entries missing from ascendc/include/basic_api/impl link list: {}".format(
                ", ".join(failures)
            ),
        )

    def test_interface_links_cover_public_headers(self):
        failures = []
        for entry in sorted(PUBLIC_BASIC_API.iterdir()):
            if entry.name == "op_frame":
                continue
            if not is_covered(self.interface_links, entry.name):
                failures.append(entry.name)
        self.assertFalse(
            failures,
            "include/basic_api entries missing from asc/include/interface link list: {}".format(", ".join(failures)),
        )

    def test_basic_stack_includes_resolve_in_package(self):
        failures = []
        for directory in BASIC_STACK_DIRS:
            for header in sorted(directory.rglob("*.h")):
                text = header.read_text(encoding="utf-8", errors="ignore")
                for match in INCLUDE_RE.finditer(text):
                    include = match.group(1)
                    if self._resolves(header, include):
                        continue
                    line = text.count("\n", 0, match.start()) + 1
                    failures.append(
                        "{}:{}: '{}' is not available in the installed basic API header layout".format(
                            header.relative_to(REPO), line, include
                        )
                    )
        self.assertFalse(failures, "\n".join(failures))

    def test_link_resolution_follows_nested_links(self):
        # "utils" is a directory link, and "utils/debug" is only created by
        # the advanced API install rules. Both layers must be followed and
        # the final file must exist in the linked source tree.
        self.assertTrue(
            self.package_links.exists("ascendc/include/basic_api/impl/basic_api/utils/kernel_utils_constants.h")
        )
        self.assertTrue(self.package_links.exists("ascendc/include/basic_api/impl/utils/debug/asc_debug_utils.h"))
        self.assertFalse(self.package_links.exists("ascendc/include/basic_api/impl/utils/debug/missing_header.h"))
        self.assertFalse(self.package_links.exists("ascendc/include/basic_api/impl/basic_api/missing_header.h"))

    @staticmethod
    def _link_targets(include):
        if include.startswith("impl/"):
            return ["ascendc/include/basic_api/impl/" + strip_prefix(include, "impl/")]
        if include.startswith("interface/"):
            return ["asc/include/interface/" + strip_prefix(include, "interface/")]
        if include.startswith("reg_compute/"):
            return ["asc/include/basic_api/" + include]
        if include.startswith("utils/"):
            return ["asc/include/interface/" + include, "ascendc/include/basic_api/impl/" + include]
        return []

    @staticmethod
    def _source_paths(include):
        if include.startswith("impl/"):
            rest = strip_prefix(include, "impl/")
            return (REPO / include, REPO / "impl/basic_api" / rest)
        if include.startswith("interface/"):
            rest = strip_prefix(include, "interface/")
            return (REPO / "include/basic_api" / rest, REPO / "include/utils" / rest, REPO / "include" / rest)
        if include.startswith("reg_compute/"):
            return (REPO / "include/basic_api" / include,)
        if include.startswith("utils/"):
            return (REPO / "include" / include, REPO / "impl/basic_api" / include, REPO / "impl" / include)
        return ()

    def _is_external(self, include):
        source_paths = self._source_paths(include)
        # Only a path whose whole source subtree is absent can belong to an
        # external component. A file missing from an existing directory is a
        # stale or wrong include and must fail the check.
        return bool(source_paths) and all(not path.parent.exists() for path in source_paths)

    def _resolves(self, header, include):
        if (header.parent / include).exists():
            return True
        targets = self._link_targets(include)
        if targets:
            resolved = any(self.package_links.exists(installed) for installed in targets)
            return resolved or self._is_external(include)
        if include.startswith("include/"):
            return (REPO / include).exists()
        if include.startswith(("c_api/", "simt_api/", "tensor_api/")):
            return (REPO / "include" / include).exists() or (REPO / "impl" / include).exists()
        return True

    def test_missing_in_repo_header_fails_layout_check(self):
        header = BASIC_API / "kernel_operator_intf_impl.h"
        self.assertFalse(self._resolves(header, "impl/basic_api/missing_header.h"))

    def test_link_sources_exist(self):
        failures = []
        for destination, source in sorted(self.impl_links.items()):
            if not source.startswith(INSTALL_PREFIX):
                failures.append("{}: unexpected impl link source '{}'".format(destination, source))
                continue
            if not (REPO / strip_prefix(source, INSTALL_PREFIX)).exists():
                failures.append("{}: impl link source '{}' does not exist".format(destination, source))
        for destination, source in sorted(self.interface_links.items()):
            if not interface_link_source_exists(destination, source):
                failures.append("{}: interface link source '{}' does not exist".format(destination, source))
        self.assertFalse(failures, "\n".join(failures))

    def test_adv_api_link_sources_exist(self):
        failures = []
        link_re = re.compile(r"CREATE_LINK\s+(\S+)\s+(\S+)")
        for cmake in ADV_LINK_FILES:
            text = " ".join(cmake.read_text(encoding="utf-8").split())
            for source, destination in link_re.findall(text):
                match = re.search(r"(?:^|/)(asc/\S*)", destination)
                if not match:
                    continue
                destination = match.group(1).rstrip(')"')
                source_path = adv_link_source_path(destination, source)
                if source_path is None:
                    continue
                if not source_path.exists():
                    failures.append("{}: link source '{}' does not exist".format(cmake.relative_to(REPO), source))
        self.assertFalse(failures, "\n".join(failures))


if __name__ == "__main__":
    unittest.main()
