# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build.py"
CLI = ROOT / "cli.py"


def _load_build_module():
    spec = importlib.util.spec_from_file_location("samples_build", BUILD)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(module)
    return module


def run(script, *args):
    return subprocess.run([sys.executable, str(script), *args], cwd=ROOT, text=True, capture_output=True, check=False)


def test_build_surface_is_fresh_and_within_budgets():
    build_mod = _load_build_module()
    assert (ROOT / "case_io.py").is_file()
    result = run(BUILD, "check")
    assert result.returncode == 0, result.stdout + result.stderr

    sample_dirs = sorted(p.parent for p in ROOT.glob("*/sample.json"))
    expected_samples = len(sample_dirs)
    expected_families = {json.loads((d / "sample.json").read_text(encoding="utf-8"))["family"] for d in sample_dirs}
    expected_profiles = sum(
        len(json.loads((d / "sample.json").read_text(encoding="utf-8"))["build"]["profiles"]) for d in sample_dirs
    )

    agent_path = ROOT / "index/agent.json"
    agent_bytes = agent_path.read_bytes()
    assert len(agent_bytes) <= build_mod.MAX_AGENT_JSON_BYTES
    agent = json.loads(agent_bytes.decode("utf-8"))
    assert agent["sample_count"] == expected_samples
    assert agent["profile_count"] == expected_profiles
    assert set(agent["families"]) == expected_families
    assert set(agent["families"]) <= set(build_mod.FAMILIES)
    assert set(agent["routes"]) == {"patterns", "apis", "graph", "glossary", "traversal"}
    assert agent["target"]["architecture"] == "dav-3510"
    assert agent["excluded_domains"]

    index_md = (ROOT / "index.md").read_text(encoding="utf-8")
    assert len(index_md.splitlines()) <= build_mod.MAX_INDEX_MD_LINES
    glossary = agent["routes"]["glossary"]
    assert (ROOT / glossary).is_file()
    assert f"]({glossary})" in index_md

    apis_path = ROOT / "index/apis.md"
    apis_text = apis_path.read_text(encoding="utf-8")
    assert len(apis_text.splitlines()) <= build_mod.MAX_APIS_MD_LINES
    assert len(apis_path.read_bytes()) <= build_mod.MAX_APIS_MD_BYTES

    family_dir = ROOT / "index/families"
    json_shards = sorted(family_dir.glob("*.json"))
    md_pages = sorted(family_dir.glob("*.md"))
    assert {p.stem for p in json_shards} == expected_families
    assert {p.stem for p in md_pages} == expected_families
    for shard in json_shards:
        assert len(shard.read_bytes()) <= build_mod.MAX_FAMILY_SHARD_BYTES
        payload = json.loads(shard.read_text(encoding="utf-8"))
        for rec in payload["samples"]:
            assert rec["core_type"] in build_mod.CORE_TYPES
            assert rec["programming_models"]
            assert rec["target"]["architecture"] == "dav-3510"
            assert "variants" in rec


def test_metadata_governance_and_symmetric_graph():
    build_mod = _load_build_module()
    docs = {}
    for sample_json in sorted(ROOT.glob("*/sample.json")):
        meta = json.loads(sample_json.read_text(encoding="utf-8"))
        sid = meta["id"]
        docs[sid] = meta
        assert meta["family"] in build_mod.FAMILIES
        assert meta["dtypes"] and set(meta["dtypes"]) <= build_mod.CANONICAL_DTYPES
        assert meta["tags"] and all(build_mod.TAG_RE.fullmatch(t) for t in meta["tags"])
        assert meta["target"]["products"] == ["Ascend950"]
        assert meta["target"]["cann_version"] == ">=9.3.0"
        assert meta["execution"]["core_type"] in build_mod.CORE_TYPES
        assert set(meta["execution"]["programming_models"]) <= build_mod.PROGRAMMING_MODELS
        ret = meta["retrieval"]
        assert ret["patterns"] and set(ret["patterns"]) <= set(build_mod.PATTERNS)
        assert ret["best_for"] != meta["description"]
        assert not (set(ret["similar_to"]) & set(ret["contrast_with"]))
        card_lines = (sample_json.parent / "SAMPLE_CARD.md").read_text(encoding="utf-8").splitlines()
        assert len(card_lines) <= build_mod.MAX_CARD_LINES

    assert build_mod.validate_graph_symmetry(docs) == []


def test_outline_locates_operator_and_golden_entries():
    for metadata in ROOT.glob("*/sample.json"):
        sample = metadata.parent
        outline = json.loads((sample / "outline.json").read_text(encoding="utf-8"))
        assert outline["schema"] == "capi-sample-outline/2"
        files = outline["files"]
        assert sample.name in files["tests/validate.py"]["entries"]
        assert "main" in files["tests/validate.py"]["entries"]
        assert files["tests/golden.py"]["entries"]
        assert "CMakeLists.txt" in files
        assert "sample_runner.h" in files
        if (sample / "README.md").is_file():
            assert "README.md" in files
        test_items = {p.name for p in (sample / "tests").iterdir() if p.name != "__pycache__"}
        assert test_items <= {"golden.py", "validate.py", "fixtures.json"}, (sample.name, test_items)
        for path in sample.rglob("*.py"):
            item = files[path.relative_to(sample).as_posix()]
            assert item["role"]
            lines = path.read_text(encoding="utf-8").splitlines()
            for symbol, number in item.get("entries", {}).items():
                assert f"def {symbol.split('.')[-1]}(" in lines[number - 1]


def test_outline_covers_all_profiles_and_kernel_launches():
    assert list(ROOT.glob("*/build-spec.json")) == []
    for sample_json in ROOT.glob("*/sample.json"):
        meta = json.loads(sample_json.read_text(encoding="utf-8"))
        profiles = meta["build"]["profiles"]
        kernels = json.loads((sample_json.parent / "outline.json").read_text(encoding="utf-8"))["kernels"]
        assert len(kernels) == len(profiles)
        for profile in profiles:
            kernel = kernels[profile["profile"]]
            assert kernel["path"] == profile["source"]
            assert kernel["target"] == profile["target"]
            assert kernel["path"].startswith("kernels/") and kernel["path"].endswith(".asc")
            lines = (sample_json.parent / kernel["path"]).read_text(encoding="utf-8").splitlines()
            assert "main_line" in kernel
            assert "int main(" in lines[kernel["main_line"] - 1]
            for vf_name, vf_line in kernel.get("vf_entries", {}).items():
                defn = lines[vf_line - 1]
                assert ("__simd_vf__" in defn or "__simt_vf__" in defn) and vf_name in defn
            launches = [number for number, line in enumerate(lines, 1) if "<<<" in line]
            assert launches and launches == [entry["launch"] for entry in kernel["entries"]]
            for entry in kernel["entries"]:
                definition = lines[entry["line"] - 1]
                assert "__global__" in definition and entry["symbol"] in definition
                launch_line = lines[entry["launch"] - 1]
                assert entry["symbol"] in launch_line
                if "template_args" in entry:
                    assert entry["template_args"] in launch_line


def test_read_order_starts_with_card_and_includes_outline():
    for sample_json in ROOT.glob("*/sample.json"):
        sample = json.loads(sample_json.read_text(encoding="utf-8"))
        order = sample["retrieval"]["read_order"]
        assert order[0] == "SAMPLE_CARD.md"
        assert "outline.json" in order
        assert 3 <= len(order) <= 6
        assert all(not Path(path).is_absolute() and ".." not in Path(path).parts for path in order)
        assert all((sample_json.parent / path).is_file() for path in order)


def test_cli_list_and_show_are_global_read_operations():
    listing = run(CLI, "list", "--family", "vector_indexing", "--limit", "2")
    assert listing.returncode == 0
    payload = json.loads(listing.stdout)
    assert payload["schema_version"] == 1
    assert payload["data"]["count"] >= 1
    assert any(item["id"] == "engram_gate" for item in payload["data"]["items"])
    assert all("core_type" in item and "variants" in item for item in payload["data"]["items"])

    aiv = run(CLI, "list", "--core-type", "aiv", "--model", "simd_c_api")
    assert aiv.returncode == 0
    assert any(item["id"] == "engram_gate" for item in json.loads(aiv.stdout)["data"]["items"])

    showing = run(CLI, "show", "engram_gate", "--section", "card")
    assert showing.returncode == 0
    card = json.loads(showing.stdout)["data"]["card"]
    assert "## 建议阅读顺序" in card
    assert "outline.json" in card
    assert "build-spec.json" not in card
    assert "csrc/" not in card
    assert "capi_sample/" not in card

    ident = run(CLI, "show", "engram_gate", "--section", "identity")
    assert ident.returncode == 0
    assert json.loads(ident.stdout)["data"]["execution"]["core_type"] == "aiv"

    full = run(CLI, "show", "engram_gate", "--section", "all")
    assert full.returncode == 0
    assert json.loads(full.stdout)["data"]["identity"]["execution"]["core_type"] == "aiv"


def test_cli_unknown_sample_has_stable_error_code():
    result = run(CLI, "show", "does-not-exist")
    assert result.returncode == 1
    assert json.loads(result.stdout)["status"] == "unknown_sample"


def test_build_check_catches_stale_legacy_and_invalid_metadata(tmp_path):
    build_mod = _load_build_module()
    shutil.copy2(ROOT / "case_io.py", tmp_path / "case_io.py")
    shutil.copytree(ROOT / "engram_gate", tmp_path / "engram_gate")
    meta_path = tmp_path / "engram_gate/sample.json"
    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    meta["retrieval"]["similar_to"] = []
    meta["retrieval"]["contrast_with"] = []
    meta_path.write_text(json.dumps(meta, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    built = build_mod.build(tmp_path)
    assert built["status"] == "built"
    assert build_mod.check(tmp_path)["status"] == "fresh"

    # Mutate index.md to ensure check catches stale surface.
    (tmp_path / "index.md").write_text("# stale\n", encoding="utf-8")
    try:
        build_mod.check(tmp_path)
        assert False, "expected stale check failure"
    except ValueError as exc:
        assert "index_stale" in str(exc)

    # Restore fresh, then verify legacy build-spec.json is rejected.
    build_mod.build(tmp_path)
    (tmp_path / "engram_gate/build-spec.json").write_text("{}\n", encoding="utf-8")
    try:
        build_mod.check(tmp_path)
        assert False, "expected legacy build-spec.json rejection"
    except ValueError as exc:
        assert "build-spec.json" in str(exc)
    (tmp_path / "engram_gate/build-spec.json").unlink()

    # Verify non-canonical dtype rejection.
    meta["dtypes"] = ["fp8_e4m3fn"]
    meta_path.write_text(json.dumps(meta, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    try:
        build_mod.check(tmp_path)
        assert False, "expected invalid_dtypes failure"
    except ValueError as exc:
        assert "invalid_dtypes" in str(exc)
