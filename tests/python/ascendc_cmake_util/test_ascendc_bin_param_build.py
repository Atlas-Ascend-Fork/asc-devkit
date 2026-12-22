#!/usr/bin/env python3
# -*- coding: utf-8 -*-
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
import shlex
import subprocess
import sys
from types import SimpleNamespace

import pytest
from collections import defaultdict
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[3]
UTIL_DIR = REPO_ROOT / "cmake/asc/fwk_modules/util"
sys.path.insert(0, str(UTIL_DIR))

import ascendc_bin_param_build


def test_parse_keeps_simplified_key_mode_as_text_until_final_resolution():
    mode_info = defaultdict(dict)

    ascendc_bin_param_build._process_simplified_key_mode_option(
        "AddCustomTemplate", "--simplified_key_mode=1", mode_info
    )

    assert mode_info["AddCustomTemplate"] == "1"


class _FakeOpDesc:
    def __init__(self):
        self.op_type = "AddCustomTemplate"
        self.simplified_key_mode = 0
        self.json_file = ""
        self.final_json_file = ""

    def set_soc_version(self, _soc):
        pass

    def set_out_path(self, _out_path):
        pass

    def set_kernel_template_input(self, _value):
        pass

    def gen_input_json_based_on_specified_json(self, json_file, _out_dir):
        self.final_json_file = json_file


def test_op_specific_config_overrides_all_config(tmp_path, monkeypatch):
    cfg_file = tmp_path / "op_info.ini"
    cfg_file.write_text("", encoding="utf-8")
    opc_file = tmp_path / "custom_opc_options.ini"
    opc_file.write_text(
        "ALL@ALL@--kernel-json-file=/all.json@--simplified_key_mode=0\n"
        "AddCustomTemplate@ALL@--kernel-json-file=/op.json@--simplified_key_mode=1\n",
        encoding="utf-8",
    )
    op_desc = _FakeOpDesc()
    monkeypatch.setattr(ascendc_bin_param_build.opdesc_parser, "get_op_desc", lambda *_args, **_kwargs: [op_desc])

    ascendc_bin_param_build.gen_bin_param_file(str(cfg_file), str(tmp_path), "ascend910b", str(opc_file))

    assert op_desc.final_json_file == "/op.json"
    assert op_desc.simplified_key_mode == 1


def test_build_command_passes_default_numeric_mode(tmp_path):
    builder = ascendc_bin_param_build.BinParamBuilder("AddCustomTemplate")
    builder.op_file = "add_custom_template"
    builder.op_intf = "add_custom_template"
    builder.soc = "ascend910b"
    builder.out_path = str(tmp_path)

    builder._write_build_cmd(str(tmp_path / "param.json"), "AddCustomTemplate_FP16", 0, str(tmp_path))

    command = (tmp_path / "AddCustomTemplate-add_custom_template-0.sh").read_text(encoding="utf-8")
    assert "--simplified_key_mode=0" in command
    assert "--simplified_key_mode=None" not in command


def test_relocatable_command_skips_kernel_spec_options_and_logs_once(tmp_path, capsys):
    builder = ascendc_bin_param_build.BinParamBuilder("AddCustomTemplate")
    builder.op_file = "add_custom_template"
    builder.op_intf = "add_custom_template"
    builder.soc = "ascend910b"
    builder.out_path = str(tmp_path)
    builder.op_super_config = ["--op_relocatable_kernel_binary=true"]
    ascendc_bin_param_build._set_kernel_spec_options(builder, "Normal", str(tmp_path / "kernel_spec"), "ascend910b")

    builder._write_build_cmd(str(tmp_path / "normal.json"), "AddCustomTemplate_FP16", 0, str(tmp_path))
    builder._write_build_cmd(
        str(tmp_path / "relocatable.json"), "AddCustomTemplate_FP16_relocatable", 1, str(tmp_path), True
    )
    builder._write_build_cmd(
        str(tmp_path / "relocatable_2.json"), "AddCustomTemplate_FP16_relocatable_2", 2, str(tmp_path), True
    )

    normal_command = (tmp_path / "AddCustomTemplate-add_custom_template-0.sh").read_text(encoding="utf-8")
    relocatable_command = (tmp_path / "AddCustomTemplate-add_custom_template-1.sh").read_text(encoding="utf-8")
    assert "--kernel-spec=Normal" in normal_command
    assert "--op_relocatable_kernel_binary=true" in relocatable_command
    assert "--kernel-spec" not in relocatable_command
    assert (
        capsys.readouterr().out.count(
            "INFO: [ascend910b] Skip Kernel Spec options for AddCustomTemplate relocatable binary."
        )
        == 1
    )


def test_kernel_json_without_simplified_key_keeps_legacy_behavior(tmp_path, monkeypatch):
    json_file = tmp_path / "legacy.json"
    json_file.write_text(
        json.dumps({"op_type": "AddCustomTemplate", "op_list": [{"bin_filename": "AddCustomTemplate_FP16"}]}),
        encoding="utf-8",
    )
    builder = ascendc_bin_param_build.BinParamBuilder("AddCustomTemplate")
    build_commands = []
    monkeypatch.setattr(builder, "_write_build_cmd", lambda *args: build_commands.append(args))

    builder.gen_input_json_based_on_specified_json(str(json_file), str(tmp_path))

    assert len(build_commands) == 1
    split_json = json.loads(Path(build_commands[0][0]).read_text(encoding="utf-8"))
    assert "_ascendc_custom_binary_json" not in split_json


@pytest.mark.parametrize("mode", ["Normal", "SK", "None"])
def test_bin_param_receives_kernel_spec_directly(tmp_path, monkeypatch, mode):
    monkeypatch.delattr(shlex, "join", raising=False)
    cfg_file = tmp_path / "op_info.ini"
    cfg_file.write_text("")
    opc_file = tmp_path / "custom_opc_options.ini"
    opc_file.write_text("ALL@@--kernel-json-file=/op.json\n")
    op_desc = _FakeOpDesc()
    monkeypatch.setattr(ascendc_bin_param_build.opdesc_parser, "get_op_desc", lambda *_args, **_kwargs: [op_desc])
    ascendc_bin_param_build.gen_bin_param_file(
        str(cfg_file),
        str(tmp_path),
        "ascend910b",
        str(opc_file),
        kernel_spec_mode=mode,
        kernel_spec_dir=str(tmp_path / "resources with spaces") if mode != "None" else None,
    )
    assert shlex.split(op_desc.kernel_spec_options) == ([f"--kernel-spec={mode}"] if mode != "None" else [])
    assert "kernel-spec" not in opc_file.read_text()


@pytest.mark.parametrize(
    "mode,root,message",
    [("Invalid", "/tmp/resources", "None, Normal or SK"), ("Normal", None, "absolute"), ("SK", "relative", "absolute")],
)
def test_bin_param_validates_kernel_spec_mode_and_root(tmp_path, monkeypatch, mode, root, message):
    cfg_file = tmp_path / "op_info.ini"
    cfg_file.write_text("")
    op_desc = _FakeOpDesc()
    monkeypatch.setattr(ascendc_bin_param_build.opdesc_parser, "get_op_desc", lambda *_args, **_kwargs: [op_desc])
    with pytest.raises(ValueError, match=message):
        ascendc_bin_param_build.gen_bin_param_file(
            str(cfg_file), str(tmp_path), "ascend910b", kernel_spec_mode=mode, kernel_spec_dir=root
        )


def _run_receipt_initializer(text):
    start = text.index("mkdir -p -- ")
    end = text.index("res=$(asc_opc ")
    subprocess.run(["bash", "-c", text[start:end]], check=True)


def test_direct_cli_forwards_kernel_spec_options(tmp_path):
    config = tmp_path / "ops.ini"
    config.write_text(
        "[AddCustom]\ninput0.name=x\ninput0.paramType=required\ninput0.dtype=float32\ninput0.format=ND\n"
        "output0.name=y\noutput0.paramType=required\noutput0.dtype=float32\noutput0.format=ND\n"
        "opFile.value=add_custom\nopInterface.value=add_custom\n"
    )
    output = tmp_path / "commands"
    output.mkdir()
    result = subprocess.run(
        [
            sys.executable,
            str(UTIL_DIR / "ascendc_bin_param_build.py"),
            str(config),
            str(output),
            "ascend910b",
            "--kernel-spec-mode=SK",
            "--kernel-spec-dir=" + str(tmp_path / "resources"),
        ],
        text=True,
        capture_output=True,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    script = next(output.glob("*.sh"))
    assert "res=$(asc_opc " in script.read_text()
    assert "--kernel-spec=SK" in script.read_text()
    assert str(tmp_path / "resources/ascend910b/AddCustom") in script.read_text()
    text = script.read_text()
    _run_receipt_initializer(text)
    first_variant = next((tmp_path / "resources").rglob(".producer-result.json")).parent
    marker = first_variant / "first-batch-resource"
    marker.write_text("float32 resource")
    config.write_text(config.read_text().replace("float32", "float16"))
    subprocess.run(result.args, check=True, capture_output=True)
    assert marker.read_text() == "float32 resource"


@pytest.mark.parametrize(
    "option",
    [
        "--tiling_key",
        "--tiling_key=",
        "--tiling_key=abc",
        "--tiling_key=1=2",
        "--tiling_key=3-1",
        "--tiling_key=1;bad",
        "--tiling_key=1;",
        "--tiling_key=-1",
    ],
)
def test_invalid_tiling_key_reports_operator_and_option(tmp_path, option):
    config = tmp_path / "opc.ini"
    config.write_text("Add@ALL@" + option + "\n")
    with pytest.raises(ValueError, match="Invalid --tiling_key.*Add") as error:
        ascendc_bin_param_build.parse_op_debug_config(str(config), "ascend910b")
    assert option in str(error.value)


@pytest.mark.parametrize("option", ["--tiling_key_flag", "--tiling_key_flag=7", "--other=--tiling_key"])
def test_similar_option_does_not_select_tiling_keys(tmp_path, option):
    config = tmp_path / "opc.ini"
    config.write_text("Add@ALL@" + option + "\n")
    result = ascendc_bin_param_build.parse_op_debug_config(str(config), "ascend910b")
    assert not result.tiling_key_info


def test_tiling_key_ranges_merge_and_other_soc_is_ignored(tmp_path):
    config = tmp_path / "opc.ini"
    config.write_text("Add@ALL@--tiling_key=0;3-5\nAdd@ALL@--tiling_key=4;9\nAdd@ascend310p@--tiling_key\n")
    result = ascendc_bin_param_build.parse_op_debug_config(str(config), "ascend910b")
    assert result.tiling_key_info["Add"] == {0, 3, 4, 5, 9}


def test_native_pending_registration_is_unique_and_resets_on_execution(tmp_path):
    builder = ascendc_bin_param_build.BinParamBuilder("Add")
    builder.op_file = "add"
    builder.op_intf = "add"
    builder.set_soc_version("ascend910b")
    builder.set_out_path(str(tmp_path / "scripts"))
    (tmp_path / "scripts").mkdir()
    ascendc_bin_param_build._set_kernel_spec_options(builder, "SK", str(tmp_path / "input"), "ascend910b")
    for index in (0, 1):
        builder._write_build_cmd("input.json", "same_kernel", index, str(tmp_path))
    assert not list((tmp_path / "input").rglob(".producer-result.json"))
    for script in sorted((tmp_path / "scripts").glob("*.sh")):
        text = script.read_text()
        _run_receipt_initializer(text)
    receipts = sorted((tmp_path / "input").rglob(".producer-result.json"))
    assert len(receipts) == 2
    assert all(json.loads(path.read_text()) == {"status": "pending"} for path in receipts)
    receipts[0].write_text('{"status":"completed","resources":[],"reason":"kept"}')
    builder._write_build_cmd("input.json", "same_kernel", 0, str(tmp_path))
    text = sorted((tmp_path / "scripts").glob("*.sh"))[0].read_text()
    _run_receipt_initializer(text)
    assert json.loads(receipts[0].read_text()) == {"status": "pending"}
    for script in (tmp_path / "scripts").glob("*.sh"):
        text = script.read_text()
        assert "res=$(asc_opc " in text
        assert "ASCENDC_KERNEL_SPEC_RESULT" not in text
        assert "--kernel-spec=SK" in text
        assert "--kernel-spec-dir=" in text


@pytest.mark.parametrize(
    "exit_code,tiling,stale,expected",
    [
        (1, False, True, 1),
        (2, False, True, 2),
        (2, True, True, 2),
        (1, True, False, 0),
        (0, False, False, 1),
        (0, False, True, 0),
    ],
)
def test_generated_script_checks_opc_before_artifacts(tmp_path, exit_code, tiling, stale, expected):
    builder = ascendc_bin_param_build.BinParamBuilder("Add")
    builder.op_file = "add"
    builder.op_intf = "add"
    builder.set_soc_version("ascend910b")
    builder.set_out_path(str(tmp_path))
    builder.tiling_keys = {3} if tiling else set()
    ascendc_bin_param_build._set_kernel_spec_options(builder, "SK", str(tmp_path / "input"), "ascend910b")
    builder._write_build_cmd("input.json", "add", 0, str(tmp_path))
    if stale:
        (tmp_path / "add.o").touch()
        (tmp_path / "add.json").touch()
    script = next(tmp_path.glob("*.sh"))
    opc = f"asc_opc() {{ return {exit_code}; }}"
    if tiling and exit_code == 1:
        opc = """asc_opc() {
    echo '{"status":"filtered","resources":[],"reason":"tiling keys"}' > "$receipt"
    echo "None of the given tiling keys are in the supported list."
    return 1
}"""
    result = subprocess.run(["bash", "-c", opc + '\nsource "$0"', str(script), "add.py", str(tmp_path)])
    assert result.returncode == expected
    if exit_code:
        receipt = next((tmp_path / "input").rglob(".producer-result.json"))
        assert json.loads(receipt.read_text())["status"] == ("filtered" if expected == 0 else "failed")
