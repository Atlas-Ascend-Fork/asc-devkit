# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Intersect a CI part with the owners registered by run_llt_test."""

import hashlib
import json
import os
import tempfile
import re
import sys
from collections import defaultdict, deque
from pathlib import Path

from parse_changed_files import get_file_action


ROOT = Path(__file__).resolve().parents[2]


def load_owners(manifest):
    owners = defaultdict(set)
    with manifest.open(encoding="utf-8") as stream:
        for line in stream:
            target, directory, source = line.rstrip("\n").split("\t")
            if "$<" in source:
                raise ValueError("unresolved generator expression in LLT sources")
            filename = Path(os.path.normpath(Path(directory) / source))
            if ROOT in filename.parents:
                owners[filename.relative_to(ROOT)].add(target)
    return owners


HEADERS = {".h", ".hpp", ".inl", ".inc", ".hh", ".tpp", ".cuh"}
SOURCES = {".cpp", ".cc", ".c", ".cxx", ".asc"}


def guarded_arches(prefix):
    # Consecutive includes share the same branch. Never infer a restriction
    # through an else, a nested directive, or an unfamiliar expression.
    while prefix:
        prefix, _, line = prefix.rstrip().rpartition(b"\n")
        line = line.strip()
        if not re.match(rb"#\s*include\b", line):
            break
    else:
        return None
    match = re.fullmatch(rb"#\s*(?:if|elif)\s+(.+)", line)
    if not match:
        return None
    expr = re.sub(rb"\s+", b"", match[1])
    expr = re.sub(rb"^defined\(__NPU_ARCH__\)&&", b"", expr)
    # Public C API headers also support host compilation without an arch.
    # Only targets with known architecture flags are ever pruned.
    expr = re.sub(rb"^!defined\(__NPU_ARCH__\)\|\|\(defined\(__NPU_ARCH__\)&&", b"", expr)
    expr = expr.replace(b"(", b"").replace(b")", b"")
    if not re.fullmatch(rb"__NPU_ARCH__==\d+(?:\|\|__NPU_ARCH__==\d+)*", expr):
        return None
    return {arch.decode() for arch in re.findall(rb"\d+", expr)}


def target_arches(build):
    result = {}
    manifest = build / "CMakeFiles/TargetDirectories.txt"
    if not manifest.is_file():
        return result
    for entry in manifest.read_text(encoding="utf-8").splitlines():
        directory = build / entry
        flags = directory / "flags.make"
        if not directory.name.startswith("ascendc_ut_") or not flags.is_file():
            continue
        arches = set(re.findall(r"-D__NPU_ARCH__=(\d+)\b", flags.read_text(encoding="utf-8")))
        if arches:
            result[directory.stem] = arches
    return result


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, mode="w", encoding="utf-8", delete=False) as stream:
        json.dump(value, stream, ensure_ascii=False, sort_keys=True)
    os.replace(stream.name, path)


def include_index(guards=None, cache=None, report=None):
    by_name = defaultdict(list)
    signature = hashlib.sha256(Path(__file__).read_bytes())
    for folder in ("tests", "include", "impl"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix in HEADERS | SOURCES and path.is_file():
                by_name[path.name].append(path.relative_to(ROOT))
                if cache:
                    stat = path.stat()
                    signature.update(os.fsencode(path))
                    signature.update(f"/{stat.st_size}/{stat.st_mtime_ns}/{stat.st_ctime_ns}\n".encode())
    reverse = defaultdict(set)
    if report is not None:
        report["index_key"] = signature.hexdigest()
    if cache and guards is not None:
        try:
            data = json.loads(cache.read_text(encoding="utf-8"))
            if data["key"] == signature.hexdigest():
                for dependency, consumer, arches in data["edges"]:
                    edge = (Path(dependency), Path(consumer))
                    reverse[edge[0]].add(edge[1])
                    guards[edge] = set(arches) if arches else None
                if report is not None:
                    report["dependency_index"] = "hit"
                return reverse
        except (OSError, ValueError, TypeError, KeyError):
            reverse.clear()
            guards.clear()
    pattern = re.compile(rb'^\s*#\s*include\s*[<"]([^>"]+)', re.MULTILINE)
    for files in by_name.values():
        for consumer in files:
            data = (ROOT / consumer).read_bytes().replace(b"\\\n", b" ")
            for match in pattern.finditer(data):
                name = Path(os.fsdecode(match[1]))
                dependencies = by_name.get(name.name, ())
                local = Path(os.path.normpath(consumer.parent / name))
                if data[match.start(1) - 1] == ord('"') and local in dependencies:
                    dependencies = [local]
                    name = local
                elif ".." in name.parts:
                    # The compiler also tries each -I directory.
                    name = Path(*(part for part in Path(os.path.normpath(name)).parts if part != ".."))
                suffix_start = -len(name.parts)
                for dependency in dependencies:
                    if dependency.parts[suffix_start:] != name.parts:
                        continue
                    reverse[dependency].add(consumer)
                    if guards is not None:
                        key = (dependency, consumer)
                        arches = guarded_arches(data[: match.start()])
                        previous = guards.get(key, set())
                        guards[key] = previous | arches if previous is not None and arches else None
    if cache and guards is not None:
        edges = [(str(a), str(b), sorted(arches or ())) for (a, b), arches in guards.items()]
        write_json(cache, {"key": signature.hexdigest(), "edges": edges})
        if report is not None:
            report["dependency_index"] = "rebuilt"
    return reverse


# Some private entry headers have no textual consumer (for example,
# kernel_tpipe_impl_l300_vec.h). Only use this mapping at such a leaf.
KIRIN_BACKENDS = {"dav_l300": {"3003"}, "dav_l311": {"3113"}, "dav_5161": {"5101", "5161", "5163", "5165"}}


def kirin_backend(source):
    if source.parent.parent in (Path("impl/basic_api"), Path("impl/basic_api/reg_compute")):
        return KIRIN_BACKENDS.get(source.parent.name)
    return None


def implementation_arches(source, owners, reverse, guards):
    # Follow unguarded intermediate headers, including cross-product reuse.
    # A single unrestricted path to a source prevents architecture pruning.
    pending = [source]
    visited = set()
    arches = set()
    while pending:
        current = pending.pop()
        if current in visited:
            continue
        visited.add(current)
        if current in owners or current.suffix in SOURCES:
            return None
        if not reverse.get(current):
            backend = kirin_backend(current)
            if not backend:
                return None
            arches.update(backend)
            continue
        for consumer in reverse[current]:
            guard = guards.get((current, consumer))
            if guard:
                arches.update(guard)
            else:
                pending.append(consumer)
    return arches or None


def production_consumers(owners, reverse, guards, architectures):
    """Propagate all registered consumers together, including cyclic includes."""
    dependencies = defaultdict(list)
    for dependency, consumers in reverse.items():
        for consumer in consumers:
            dependencies[consumer].append((dependency, guards.get((dependency, consumer))))
    result = defaultdict(set)
    pending = deque()
    for source, targets in owners.items():
        result[source].update(targets)
        pending.append(source)
    queued = set(pending)
    while pending:
        consumer = pending.popleft()
        queued.remove(consumer)
        for dependency, guard in dependencies.get(consumer, ()):
            additions = result[consumer] - result[dependency]
            if guard:
                additions = {t for t in additions if t not in architectures or guard & architectures[t]}
            if not additions:
                continue
            result[dependency].update(additions)
            if dependency not in queued:
                queued.add(dependency)
                pending.append(dependency)
    return result


def indexed_consumers(build, owners, reverse, guards, architectures, report):
    if not build or report is None:
        return production_consumers(owners, reverse, guards, architectures)
    # CMake may change the product list, sources or macros between two parts.
    # Reuse only the static graph. Compiler dependencies are always reread.
    signature = hashlib.sha256(report["index_key"].encode())
    for source, targets in sorted(owners.items()):
        signature.update(os.fsencode(source))
        signature.update(json.dumps(sorted(targets)).encode())
    for target, arches in sorted(architectures.items()):
        signature.update(json.dumps([target, sorted(arches)]).encode())
    path = build / "llt/target_index.json"
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        if data["key"] == signature.hexdigest():
            report["target_index"] = "hit"
            return {Path(source): set(targets) for source, targets in data["consumers"].items()}
    except (OSError, ValueError, TypeError, KeyError, AttributeError):
        pass
    result = production_consumers(owners, reverse, guards, architectures)
    consumers = {str(p): sorted(ts) for p, ts in result.items() if p.parts[0] in ("include", "impl")}
    write_json(path, {"key": signature.hexdigest(), "consumers": consumers})
    report["target_index"] = "rebuilt"
    return result


def header_owners(source, owners, reverse):
    targets = set()
    pending = [source]
    visited = set()
    while pending:
        current = pending.pop()
        if current in visited:
            continue
        visited.add(current)
        targets.update(owners.get(current, ()))
        # Forced includes in -fsyntax-only commands have no object dependency file.
        if current == Path("tests/stub/headers/kernel_fp16.h"):
            targets.update(
                (
                    "ascendc_run_all_header_checks_cpu",
                    "ascendc_run_all_header_checks_cpu_single",
                    "ascendc_run_all_reg_header_checks",
                )
            )
        elif current == Path("tests/stub/headers/basic_syntax.h"):
            targets.update(("ascendc_run_all_header_checks_cpu", "ascendc_run_all_header_checks_cpu_single"))
        if current.suffix in SOURCES and current not in owners:
            if current.parts[:2] == ("tests", "compile") or any("header_checker" in part for part in current.parts):
                continue
            return None
        pending.extend(reverse.get(current, ()))
    return targets


def compiled_consumers(build, headers, candidates):
    selected = set()
    basenames = {header.name.encode() for header in headers}
    if not basenames:
        return selected
    for depfile in build.rglob("*.o.d"):
        target = next((part[:-4] for part in depfile.relative_to(build).parts if part.endswith(".dir")), None)
        if target not in candidates or target in selected:
            continue
        data = depfile.read_bytes()
        if not any(name in data for name in basenames):
            continue
        paths = data.replace(b"\\\n", b" ").partition(b":")[2]
        for entry in re.split(rb"(?<!\\)\s+", paths):
            if not entry or entry.split(b"/")[-1].replace(b"\\ ", b" ") not in basenames:
                continue
            path = Path(os.fsdecode(entry.replace(b"\\ ", b" ")))
            if not path.is_absolute():
                path = build / path
            path = Path(os.path.normpath(path))
            if ROOT in path.parents and path.relative_to(ROOT) in headers:
                selected.add(target)
                break
    return selected


def affected_targets(changed, owners, build=None, candidates=(), report=None):
    headers = None
    guards = {}
    architectures = {}
    production = None
    changed_headers = set()
    selected = set()
    records = {} if report is None else report.setdefault("files", {})
    sources = set()
    fallback = False
    for name in dict.fromkeys(changed):
        action = get_file_action(name)
        if action != "COMPILE":
            records[name] = {"reason": action}
            continue
        path = Path(name)
        if path.is_absolute() and ROOT in path.parents:
            path = path.relative_to(ROOT)
        known = (
            path.parts[:1] in (("include",), ("impl",))
            or path == Path("tests/main_global.cpp")
            or path.parts[:2] in (("tests", "api"), ("tests", "stub"))
        )
        if not known or ".." in path.parts or not (ROOT / path).exists():
            records[name] = {"reason": "shared, missing or unknown path"}
            fallback = True
        elif (ROOT / path).is_dir():
            files = {item.relative_to(ROOT) for item in (ROOT / path).rglob("*") if item.is_file()}
            records[name] = {"reason": "directory", "count": len(files)}
            fallback |= not files
            sources.update(files)
        else:
            sources.add(path)
    if fallback or not sources:
        return None

    for source in sorted(sources):
        if source.suffix in HEADERS:
            if source.parts[0] in {"include", "impl"} and (
                len(source.parts) < 3 or source.name.endswith("tilingdata.h")
            ):
                records[str(source)] = {"reason": "global header"}
                return None
            if headers is None:
                cache = build / "llt/dependency_index.json" if build else None
                headers = include_index(guards, cache, report)
                architectures = target_arches(build) if build else {}
            changed_headers.add(source)
            if source.parts[0] in ("include", "impl"):
                if production is None:
                    production = indexed_consumers(build, owners, headers, guards, architectures, report)
                targets = production.get(source)
            else:
                targets = header_owners(source, owners, headers)
            if architectures and source.parts[:2] == ("impl", "basic_api"):
                arches = implementation_arches(source, owners, headers, guards)
                if arches:
                    pool = targets or set(candidates)
                    backend = kirin_backend(source)
                    private = backend is not None and arches <= backend
                    if private:
                        # Host tools without an architecture cannot take this branch.
                        # For private entry headers without source owners, use only
                        # legacy Kirin jobs, not unrelated utilities like ceil_div.
                        pool = {t for t in targets or () if t in architectures or "_kirin" in t}
                        if not pool:
                            pool = {t for t in candidates if "_kirin" in t}
                    targets = {t for t in pool if t not in architectures or architectures[t] & arches}
                    records[str(source)] = {
                        "reason": "kirin backend" if private else "architecture",
                        "arches": sorted(arches),
                        "targets": sorted(targets),
                    }
                    selected.update(targets)
                    continue
        elif source.suffix in SOURCES:
            targets = owners.get(source)
        else:
            targets = None
        if not targets:
            records[str(source)] = {"reason": "unknown ownership"}
            return None
        records[str(source)] = {
            "reason": "include" if source in changed_headers else "source",
            "targets": sorted(targets),
        }
        selected.update(targets)
    if build and changed_headers:
        compiled = compiled_consumers(build, changed_headers, set(candidates))
        if report is not None:
            report["additional_compiled_targets"] = sorted(compiled - selected)
        selected.update(compiled)
    return selected if changed_headers else selected or None


def select_part(paths, owners, build, candidates, report):
    affected = affected_targets(paths, owners, build, candidates, report)
    if affected is None:
        report["fallback"] = True
        print("LLT shared or unknown change, keeping complete part", file=sys.stderr)
        return candidates
    if any(
        Path(p).parts[:1] in (("include",), ("impl",))
        and entry["reason"] not in {"kirin backend", "directory", "SKIP", "PKG"}
        for p, entry in report["files"].items()
    ):
        # Custom commands and header checkers have no source manifest.
        extra = set(candidates) - set().union(*owners.values())
        report["unregistered"] = sorted(extra)
        affected.update(extra)
    report["affected"] = sorted(affected)
    # A changed header or compiler dependency may reach the parent without
    # reaching every child. Only substitute modules for direct source edits.
    source_only = all(entry["reason"] in {"source", "directory", "SKIP", "PKG"} for entry in report["files"].values())
    groups = defaultdict(set)
    if source_only:
        for targets in owners.values():
            for target in targets:
                if "__part_" in target:
                    groups[target.partition("__part_")[0]].add(target)
    selected = []
    for target in candidates:
        if target not in affected:
            continue
        children = groups[target] & affected
        if children and children != groups[target]:
            selected.extend(sorted(children))
        else:
            selected.append(target)
    return selected


def main():
    changes, manifest, *candidates = sys.argv[1:]
    paths = Path(changes).read_text(encoding="utf-8").splitlines()
    owners = load_owners(Path(manifest))
    paths = list(dict.fromkeys(path.strip() for path in paths if path.strip()))
    build = Path(manifest).parent
    report = {
        "paths": paths,
        "candidates": candidates,
        "fallback": False,
        "shadow": os.environ.get("LLT_SHADOW") == "1",
    }
    selected = select_part(paths, owners, build, candidates, report)
    report["selected"] = selected
    report["execution"] = candidates if report["shadow"] else selected
    part = os.environ.get("ASC_LLT_PART", "selection")
    if not re.fullmatch(r"[a-z0-9_]+", part):
        raise ValueError("Invalid LLT part")
    destination = build / "llt" / (part + "_report.json")
    write_json(destination, report)
    print(f"LLT selection report {destination}", file=sys.stderr)
    print(f"LLT selected {len(selected)}/{len(candidates)}: {', '.join(selected)}", file=sys.stderr)
    for target in selected:
        print(target)


if __name__ == "__main__":
    main()
