# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import json
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build.py"
CLI = ROOT / "cli.py"


def run(script, *args):
    return subprocess.run([sys.executable, str(script), *args], cwd=ROOT, text=True, capture_output=True, check=False)


def test_build_surface_is_fresh_and_complete():
    assert (ROOT / "case_io.py").is_file()
    result = run(BUILD, "check")
    assert result.returncode == 0, result.stdout + result.stderr
    agent = json.loads((ROOT / "index/agent.json").read_text(encoding="utf-8"))
    assert agent["sample_count"] == 1
    assert agent["profile_count"] == 4
    assert set(agent["routes"]) == {"patterns", "apis", "graph", "glossary", "traversal"}
    glossary = agent["routes"]["glossary"]
    assert (ROOT / glossary).is_file()
    assert f"]({glossary})" in (ROOT / "index.md").read_text(encoding="utf-8")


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
        test_items = {p.name for p in (sample / "tests").iterdir() if p.name != "__pycache__"}
        assert test_items <= {"golden.py", "validate.py", "fixtures.json"}, (sample.name, test_items)
        for path in sample.rglob("*.py"):
            item = files[path.relative_to(sample).as_posix()]
            assert item["role"]
            lines = path.read_text(encoding="utf-8").splitlines()
            for symbol, number in item.get("entries", {}).items():
                assert f"def {symbol.split('.')[-1]}(" in lines[number - 1]


def test_outline_covers_all_profiles_and_kernel_launches():
    for spec in ROOT.glob("*/build-spec.json"):
        profiles = json.loads(spec.read_text(encoding="utf-8"))["profiles"]
        kernels = json.loads((spec.parent / "outline.json").read_text(encoding="utf-8"))["kernels"]
        assert len(kernels) == len(profiles)
        for profile in profiles:
            kernel = kernels[profile["profile"]]
            assert kernel["path"] == profile["source"]
            assert kernel["path"].startswith("kernels/") and kernel["path"].endswith(".asc")
            lines = (spec.parent / kernel["path"]).read_text(encoding="utf-8").splitlines()
            launches = [number for number, line in enumerate(lines, 1) if "<<<" in line]
            assert launches and launches == [entry["launch"] for entry in kernel["entries"]]
            for entry in kernel["entries"]:
                definition = lines[entry["line"] - 1]
                assert "__global__" in definition and entry["symbol"] in definition
                assert entry["symbol"] in lines[entry["launch"] - 1]


def test_read_order_starts_with_card_and_stays_bounded():
    for sample_json in ROOT.glob("*/sample.json"):
        sample = json.loads(sample_json.read_text(encoding="utf-8"))
        order = sample["retrieval"]["read_order"]
        assert order[0] == "SAMPLE_CARD.md"
        assert 3 <= len(order) <= 6
        assert all(not Path(path).is_absolute() and ".." not in Path(path).parts for path in order)
        assert all((sample_json.parent / path).is_file() for path in order)


def test_cli_list_and_show_are_global_read_operations():
    listing = run(CLI, "list", "--family", "engram_gate", "--limit", "2")
    assert listing.returncode == 0
    payload = json.loads(listing.stdout)
    assert payload["schema_version"] == 1
    assert payload["data"]["count"] == 1
    assert len(payload["data"]["items"]) == 1

    showing = run(CLI, "show", "engram_gate", "--section", "card")
    assert showing.returncode == 0
    card = json.loads(showing.stdout)["data"]["card"]
    assert "## 建议阅读顺序" in card
    assert "outline.json" in card
    assert "csrc/" not in card
    assert "capi_sample/" not in card


def test_cli_unknown_sample_has_stable_error_code():
    result = run(CLI, "show", "does-not-exist")
    assert result.returncode == 1
    assert json.loads(result.stdout)["status"] == "unknown_sample"
