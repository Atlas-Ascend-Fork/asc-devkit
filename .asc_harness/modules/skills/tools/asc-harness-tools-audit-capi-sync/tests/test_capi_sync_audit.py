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
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SKILL = Path(__file__).resolve().parents[1]
CLI = SKILL / "scripts/capi_sync_audit.py"
sys.path.insert(0, str(CLI.parent))
from rules import RULES, RULE_IDS, validate_rule_ids

WAIT = "asc_sync_wait(PIPE_MTE2, PIPE_S, EVENT_ID0);"
SEND = WAIT.replace("_wait", "_notify")
MINIMAL_ADD_KERNEL = """__simd_vf__ inline void add_vf(__ubuf__ int32_t* dst,
    __ubuf__ int32_t* left, __ubuf__ int32_t* right, uint32_t count)
{
    vector_int32_t result, first, second;
    asc_loadalign(first, left);
    asc_loadalign(second, right);
    asc_add(result, first, second, mask);
    asc_storealign(dst, result, mask);
}
__global__ __vector__ void add_kernel(__gm__ int32_t* output,
    __gm__ int32_t* left, __gm__ int32_t* right, uint32_t count)
{
    asc_init();
    __ubuf__ int32_t result[64];
    __ubuf__ int32_t first[64];
    __ubuf__ int32_t second[64];
    asc_copy_gm2ub_align(first, left, count * sizeof(int32_t));
    asc_copy_gm2ub_align(second, right, count * sizeof(int32_t));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_vf_call<add_vf>(result, first, second, count);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output, result, count * sizeof(int32_t));
    asc_sync();
}
"""
MINIMAL_CROSSCORE_KERNEL = """constexpr uint32_t FLAG_ID = 0;
__aicore__ void asc_sync_block_kernel() {
    asc_sync_block_arrive(PIPE_MTE3, FLAG_ID);
    asc_sync_block_wait(PIPE_MTE2, FLAG_ID);
}
"""


class CapiSyncAuditTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.workspace = Path(temporary.name)
        self.source = self.workspace / "candidate.asc"
        self.out = self.workspace / "evidence"

    def invoke(self, *args):
        return subprocess.run(
            [sys.executable, str(CLI), "scan", *map(str, args)],
            cwd=self.workspace,
            capture_output=True,
            text=True,
            timeout=10,
        )

    def scan(self, body=None, *options, entry="kernel"):
        if body is not None:
            self.source.write_text("__global__ __vector__ void kernel() {\n" + body + "\n}\n", encoding="utf-8")
        result = self.invoke(self.source, "--entry", entry, "--out", self.out, *options)
        self.assertEqual(result.returncode, 0, result.stderr)
        summary = json.loads(result.stdout)
        report = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(summary["source_digest"], report["source_digest"])
        return report

    def test_wait_only_reports_location_key_and_consumption(self):
        report = self.scan(WAIT)
        (finding,) = report["findings"]
        self.assertEqual(
            (finding["rule"], finding["line"], finding["event"]),
            ("CAPI-SYNC-003", 2, ["PIPE_MTE2", "PIPE_S", "EVENT_ID0"]),
        )
        self.assertEqual((report["would_decide"], report["decision"]), ("block", "review"))
        self.assertEqual(self.scan(SEND + WAIT + WAIT, "--mode", "gate")["decision"], "block")

    def test_event_matrix(self):
        for number in range(8):
            with self.subTest(number=number):
                pair = (SEND + WAIT).replace("EVENT_ID0", f"EVENT_ID{number}")
                self.assertFalse(self.scan(pair + pair.replace("PIPE_S", "PIPE_V"))["findings"])
        for body, code in [
            (SEND + SEND, "002"),
            (WAIT.replace("PIPE_S", "PIPE_ALL"), "001"),
            (WAIT.replace("EVENT_ID0", "8"), "001"),
            (SEND + WAIT.replace("ID0", "ID1"), "003"),
        ]:
            with self.subTest(body=body):
                self.assertIn("CAPI-SYNC-" + code, {item["rule"] for item in self.scan(body)["findings"]})

    def test_control_flow_and_unknown_effects_require_review(self):
        for prefix in ["external();", "if (enabled) ", "for (;;) ", "#if ACTIVE\n", "return;"]:
            with self.subTest(prefix=prefix):
                report = self.scan(prefix + WAIT + ("\n#endif" if prefix.startswith("#") else ""), "--mode", "gate")
                self.assertEqual(report["decision"], "review")
        self.assertEqual(self.scan("for (;;) {" + WAIT + SEND + "}", "--mode", "gate")["decision"], "review")

    def test_literals_multiline_and_comments(self):
        report = self.scan(
            "// " + WAIT + "\n/* " + WAIT + ' */\nconst char *msg="' + WAIT + '";\n' + SEND + WAIT.replace(",", ",\n")
        )
        self.assertEqual(len(report["events"]), 2)
        self.assertFalse(report["findings"])

    def test_real_add_and_mutations(self):
        original = MINIMAL_ADD_KERNEL
        send = "asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);"
        wait = send.replace("_notify", "_wait")
        for source, expected in [
            (original, None),
            (original.replace(send, ""), "003"),
            (original.replace(send, "").replace(wait, ""), "005"),
        ]:
            with self.subTest(expected=expected):
                self.source.write_text(source, encoding="utf-8")
                rules = {item["rule"] for item in self.scan(entry="add_kernel")["findings"]}
                if expected is None:
                    self.assertFalse(rules)
                else:
                    self.assertIn("CAPI-SYNC-" + expected, rules)

    def test_directory_and_host_exclusion(self):
        self.source.write_text("void host(){" + WAIT + "}\n__aicore__ void kernel(){" + SEND + WAIT + "}")
        result = self.invoke(self.workspace, "--out", self.out)
        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(len(report["events"]), 2)
        self.assertFalse(report["findings"])

    def test_bad_inputs(self):
        for args in [(self.source,), (self.workspace,), ("--target", "910B", self.workspace)]:
            with self.subTest(args=args):
                self.assertEqual(self.invoke(*args).returncode, 2)

    def test_labeled_capi_corpus(self):
        cases = json.loads((SKILL / "tests/cases.json").read_text(encoding="utf-8"))
        for case in cases:
            with self.subTest(case=case["id"]):
                report = self.scan(case["body"], "--mode", "gate")
                self.assertEqual({item["rule"].split("-")[-1] for item in report["findings"]}, set(case["rules"]))
                if "decision" in case:
                    self.assertEqual(report["decision"], case["decision"])

    def test_crosscore_and_request_binding(self):
        original = MINIMAL_CROSSCORE_KERNEL
        for source, missing in [
            (original, False),
            (original.replace("asc_sync_block_arrive(PIPE_MTE3, FLAG_ID);", ""), True),
        ]:
            self.source.write_text(source, encoding="utf-8")
            request = self.workspace / "request.json"
            request.write_text(
                json.dumps(
                    {
                        "schema_version": "1",
                        "target": "950PR",
                        "scene_id": "mix",
                        "candidate_id": "exp-19",
                        "units": [{"file": "candidate.asc", "entry": "asc_sync_block_kernel"}],
                    }
                )
            )
            result = self.invoke("--request", request)
            self.assertEqual(result.returncode, 0, result.stderr)
            report = json.loads(result.stdout)
            self.assertEqual(report["scene_id"], "mix")
            self.assertTrue(report["events"])
            self.assertEqual(any(item["rule"] == "CAPI-SYNC-004" for item in report["findings"]), missing)

    def test_950_role_and_domains(self):
        for api, value, rule in [
            ("asc_sync_notify", "PIPE_M, PIPE_FIX, EVENT_ID0", "001"),
            ("asc_sync_block_arrive", "PIPE_MTE3, 16", "001"),
            ("asc_sync_intra_wait", "PIPE_V, 16", "001"),
            ("asc_sync_subblock_wait", "PIPE_V, 1", "004"),
        ]:
            with self.subTest(api=api):
                self.assertIn("CAPI-SYNC-" + rule, {item["rule"] for item in self.scan(f"{api}({value});")["findings"]})

    def test_wait_can_be_hidden_in_unevaluated_expression(self):
        for body in ["using Result = decltype(" + WAIT[:-1] + ");", "auto deferred = [](){" + WAIT + "};"]:
            self.assertEqual(self.scan(body, "--mode", "gate")["decision"], "review")

    def test_flow_requires_a_matching_pair_after_write(self):
        write = "asc_copy_gm2ub_align(buf, input, bytes);"
        read = "asc_copy_ub2gm_align(output, buf, bytes);"
        pair = (SEND + WAIT).replace("PIPE_S", "PIPE_MTE3")
        for body, expected in [
            (pair + write + read, True),
            (write + pair + read, False),
            (write + "asc_sync_pipe(PIPE_MTE2);" + read, True),
            (write + "asc_sync_data_barrier(scope);" + read, True),
            (write + "asc_sync_mte2(0);" + read, False),
            (write + "asc_sync();" + read, False),
            (write + read.replace("buf", "other"), False),
        ]:
            with self.subTest(body=body):
                findings = self.scan(body)["findings"]
                self.assertEqual(any(item["rule"] == "CAPI-SYNC-005" for item in findings), expected)

    def test_all_workflows_and_evidence_retention(self):
        for route in ("all", "pair", "deadlock", "stale"):
            with self.subTest(route=route):
                report = self.scan(WAIT, "--check", route)
                self.assertEqual(report["findings"][0]["cases"], ["add-notify-deletion"])
        self.assertEqual(self.scan(SEND)["findings"][0]["rule"], "CAPI-SYNC-007")
        self.assertIn("CAPI-SYNC-006", {item["rule"] for item in self.scan("for (;;) {asc_sync();}")["findings"]})

    def test_invalid_json_unknown_entry_and_budget(self):
        request = self.workspace / "invalid.json"
        for raw in ("{", "[]", "{}", '{"schema_version": "1", "target": "910B"}'):
            request.write_text(raw)
            self.assertEqual(self.invoke("--request", request).returncode, 2)
        report = self.scan(WAIT, entry="absent")
        self.assertEqual(report["decision"], "review")
        self.assertEqual(report["coverage"]["functions"], 0)
        self.assertEqual(self.invoke(self.source, "--budget-ms", "0").returncode, 3)

    def test_mode_four_uses_logical_channel_and_direction(self):
        peer = self.workspace / "peer.asc"
        request = self.workspace / "request.json"
        request.write_text(
            json.dumps(
                {
                    "schema_version": "1",
                    "candidate_id": "mix",
                    "scene_id": "pair",
                    "target": "950DT",
                    "units": [
                        {"file": self.source.name, "entry": "vec", "participant": "AIV1"},
                        {"file": peer.name, "entry": "cube", "participant": "AIC"},
                    ],
                }
            )
        )
        self.source.write_text("__global__ __vector__ void vec(){asc_sync_intra_arrive(PIPE_MTE3,0);}")
        for channel in (0, 16):
            with self.subTest(channel=channel):
                peer.write_text(f"__global__ __cube__ void cube(){{asc_sync_intra_wait(PIPE_FIX,{channel});}}")
                result = self.invoke("--request", request)
                self.assertEqual(result.returncode, 0, result.stderr)
                findings = json.loads(result.stdout)["findings"]
                self.assertEqual(sum(item["rule"] == "CAPI-SYNC-004" for item in findings), 0 if channel == 16 else 2)

    def test_parent_delta_replay_and_line_shift(self):
        original = self.scan(WAIT)
        parent = self.workspace / "parent.json"
        parent.write_text(json.dumps(original))
        shifted = self.scan("\n" + WAIT, "--baseline", parent)
        self.assertFalse(shifted["delta"]["added"])
        fixed = self.scan(SEND + WAIT, "--baseline", parent)
        self.assertEqual(sum(fixed["delta"]["resolved"].values()), 1)
        self.assertNotEqual(fixed["source_digest"], original["source_digest"])
        self.assertEqual(self.invoke(self.source, "--scene", "other", "--baseline", parent).returncode, 2)

    def test_shipped_examples_via_cli(self):
        for filename, expected in [("missing_notify.asc", ["CAPI-SYNC-003"]), ("paired_notify.asc", [])]:
            with self.subTest(filename=filename):
                result = self.invoke(SKILL / "tests/fixtures" / filename)
                self.assertEqual(result.returncode, 0, result.stderr)
                report = json.loads(result.stdout)
                self.assertEqual([item["rule"] for item in report["findings"]], expected)
                if expected:
                    self.assertEqual(report["findings"][0]["line"], 13)
                    self.assertEqual(report["would_decide"], "block")

    def test_block_partition_tracks_nested_simt_and_deep_derived_offsets(self):
        fixtures = ["s38_nested_simt_block.asc", "s38_block_begin_simt.asc", "s60_grouped_derived_offsets.asc"]
        for filename in fixtures:
            with self.subTest(filename=filename):
                result = self.invoke(SKILL / "tests/fixtures" / filename, "--target", "950PR", "--mode", "gate")
                self.assertEqual(result.returncode, 0, result.stderr)
                report = json.loads(result.stdout)
                self.assertNotIn("CAPI-SYNC-015", {item["rule"] for item in report["findings"]}, report)
                self.assertTrue(report["static_checks"]["block_partition_ok"], report)

        missing = self.workspace / "missing_block_partition.asc"
        missing.write_text(
            "__global__ __vector__ void bad_kernel(__gm__ float* x, __gm__ float* y) {\n"
            "    y[0] = x[0];\n"
            "}\n"
            "void launch(float* x, float* y, uint32_t blocks) {\n"
            "    bad_kernel<<<blocks, nullptr, nullptr>>>(x, y);\n"
            "}\n",
            encoding="utf-8",
        )
        result = self.invoke(missing, "--target", "950PR", "--mode", "gate")
        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads(result.stdout)
        self.assertIn("CAPI-SYNC-015", {item["rule"] for item in report["findings"]}, report)

    def test_block_partition_helper_and_expression_boundaries(self):
        def run_source(source):
            self.source.write_text(source, encoding="utf-8")
            result = self.invoke(self.source, "--target", "950PR", "--mode", "gate")
            self.assertEqual(result.returncode, 0, result.stderr)
            return json.loads(result.stdout)

        thread_only_vf = """
        template <typename T>
        __simt_vf__ __aicore__ void vf(uint32_t count, __gm__ T* x, __gm__ T* y) {
            uint32_t i = GetThreadIdx();
            if (i < count) { y[i] = x[i]; }
        }
        template <typename T>
        __vector__ __global__ __aicore__ void kernel(__gm__ T* x, __gm__ T* y, uint32_t count) {
            AscendC::Simt::VF_CALL<vf<T>>(AscendC::Simt::Dim3(512), count, x, y);
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<float><<<blocks, nullptr, nullptr>>>(x, y, 4096);
        }
        """
        thread_only_report = run_source(thread_only_vf)
        self.assertIn("CAPI-SYNC-015", {item["rule"] for item in thread_only_report["findings"]})

        local_only_block_use = """
        __vector__ __global__ __aicore__ void kernel(__gm__ float* x, __gm__ float* y) {
            uint32_t block_idx = asc_get_block_idx();
            float tmp[4];
            y[0] = tmp[block_idx];
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<<<blocks, nullptr, nullptr>>>(x, y);
        }
        """
        local_only_report = run_source(local_only_block_use)
        self.assertIn("CAPI-SYNC-015", {item["rule"] for item in local_only_report["findings"]})

        nested_helpers = """
        __aicore__ inline void leaf(__gm__ float* y, uint32_t bid) { y[bid] = 1.0f; }
        __aicore__ inline void middle(__gm__ float* y, uint32_t bid) { leaf(y, bid); }
        __vector__ __global__ __aicore__ void kernel(__gm__ float* x, __gm__ float* y) {
            uint32_t bid = asc_get_block_idx();
            middle(y, bid);
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<<<blocks, nullptr, nullptr>>>(x, y);
        }
        """
        nested_report = run_source(nested_helpers)
        self.assertNotIn("CAPI-SYNC-015", {item["rule"] for item in nested_report["findings"]})

        overloads = """
        __aicore__ inline void store(__gm__ float* y) { y[0] = 1.0f; }
        __aicore__ inline void store(__gm__ float* y, uint32_t bid) { y[bid] = 1.0f; }
        __vector__ __global__ __aicore__ void kernel(__gm__ float* x, __gm__ float* y) {
            uint32_t bid = asc_get_block_idx();
            store(y);
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<<<blocks, nullptr, nullptr>>>(x, y);
        }
        """
        overload_report = run_source(overloads)
        self.assertIn("CAPI-SYNC-015", {item["rule"] for item in overload_report["findings"]})

        delegated = """
        class MyOp {
        public:
            __aicore__ inline void Init(__gm__ float* x, __gm__ float* y) {
                uint32_t bid = GetBlockIdx();
                gx = x + bid * 64;
                gy = y + bid * 64;
            }
            __aicore__ inline void Process() { gy[0] = gx[0]; }
            __gm__ float* gx;
            __gm__ float* gy;
        };
        __vector__ __global__ __aicore__ void kernel(__gm__ float* x, __gm__ float* y) {
            MyOp op;
            op.Init(x, y);
            op.Process();
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<<<blocks, nullptr, nullptr>>>(x, y);
        }
        """
        delegated_report = run_source(delegated)
        self.assertNotIn("CAPI-SYNC-015", {item["rule"] for item in delegated_report["findings"]})

        macro_gm = """
        #define GM_ADDR __gm__ float*
        __vector__ __global__ __aicore__ void kernel(GM_ADDR x, GM_ADDR y) {
            uint32_t bid = asc_get_block_idx();
            y[bid] = x[bid];
        }
        void launch(float* x, float* y, uint32_t blocks) {
            kernel<<<blocks, nullptr, nullptr>>>(x, y);
        }
        """
        macro_report = run_source(macro_gm)
        self.assertNotIn("CAPI-SYNC-015", {item["rule"] for item in macro_report["findings"]})

    def test_nonblocking_lock_preserves_missing_dependency(self):
        body = (
            "asc_lock(PIPE_MTE2,0);asc_copy_gm2ub_align(buf,src,n);asc_unlock(PIPE_MTE2,0);"
            "asc_lock(PIPE_MTE3,0,ASC_LOCK_NON_BLOCK);asc_copy_ub2gm_align(dst,buf,n);"
            "asc_unlock(PIPE_MTE3,0,ASC_LOCK_NON_BLOCK);"
        )
        self.assertEqual([item["rule"] for item in self.scan(body)["findings"]], ["CAPI-SYNC-005"])

    def test_rule_registry_is_contiguous_and_every_rule_has_a_regression_case(self):
        self.assertEqual(len(RULES), 16)
        self.assertEqual(RULE_IDS, tuple(f"CAPI-SYNC-{index:03d}" for index in range(1, 17)))
        self.assertFalse({f"CAPI-SYNC-{index:03d}" for index in (17, 18, 19, 20)} & set(RULE_IDS))
        documented = re.findall(
            r"^\| (\d{3}) \|", (SKILL / "references/rules.md").read_text(encoding="utf-8"), re.MULTILINE
        )
        self.assertEqual(documented, [f"{index:03d}" for index in range(1, 17)])

        cases = {
            "CAPI-SYNC-001": "asc_sync_wait(PIPE_ALL, PIPE_S, EVENT_ID0);",
            "CAPI-SYNC-002": SEND + SEND,
            "CAPI-SYNC-003": WAIT,
            "CAPI-SYNC-004": "asc_sync_subblock_wait(PIPE_V, 1);",
            "CAPI-SYNC-005": "asc_copy_gm2ub_align(buf, src, n);asc_copy_ub2gm_align(dst, buf, n);",
            "CAPI-SYNC-006": "for (;;) { asc_sync(); }",
            "CAPI-SYNC-007": SEND,
            "CAPI-SYNC-008": "asc_lock(PIPE_MTE2, 0);",
            "CAPI-SYNC-009": "uint32_t iteration; uint32_t slots; auto previous = (iteration - 1) % slots;",
            "CAPI-SYNC-010": "asc_copy_gm2ub_align(buf[i], src, n);asc_sync_notify(PIPE_MTE2, PIPE_S, evt[i + 1]);",
            "CAPI-SYNC-011": "MIX12_L0C2UB(token, l0c, ub);",
            "CAPI-SYNC-012": "MIX12_AIC_PUBLISH_READY(Mix12Token{0, 2, 0});",
            "CAPI-SYNC-013": "MIX12_AIC_PUBLISH_READY(Mix12Token{0, 0, 0});",
            "CAPI-SYNC-014": (
                "constexpr int SLOT_BYTES = 64;"
                "__ubuf__ int* slots[2] = {"
                "reinterpret_cast<__ubuf__ int*>(0),"
                "reinterpret_cast<__ubuf__ int*>(32)};"
            ),
            "CAPI-SYNC-016": "MIX12_AIC_PUBLISH_READY(Mix12Token{0, 0, channel});",
        }
        for rule, body in cases.items():
            with self.subTest(rule=rule):
                self.assertIn(rule, {item["rule"] for item in self.scan(body)["findings"]})

        source = (
            "__global__ __vector__ void partition(__gm__ float* x, __gm__ float* y) {\n"
            "  y[0] = x[0];\n"
            "}\n"
            "void launch(float* x, float* y, uint32_t blocks) {\n"
            "  partition<<<blocks, nullptr, nullptr>>>(x, y);\n"
            "}\n"
        )
        self.source.write_text(source, encoding="utf-8")
        result = self.invoke(self.source, "--entry", "partition", "--target", "950PR", "--out", self.out)
        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertIn("CAPI-SYNC-015", {item["rule"] for item in report["findings"]})

        all_cases = set(cases) | {"CAPI-SYNC-015"}
        self.assertEqual(all_cases, set(RULE_IDS))
        validate_rule_ids([{"rule": rule} for rule in RULE_IDS])
        with self.assertRaises(ValueError):
            validate_rule_ids([{"rule": "CAPI-SYNC-999"}])
