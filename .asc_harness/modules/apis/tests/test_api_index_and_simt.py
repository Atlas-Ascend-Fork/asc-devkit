# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Regression tests for PR #8950 review findings in modules/apis and simt_scanner."""

from __future__ import annotations

import json
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True

APIS_DIR = Path(__file__).resolve().parents[1]
HARNESS_MODULES = APIS_DIR.parent
REPO_ROOT = HARNESS_MODULES.parents[1]
COMMENT_SCRIPTS = APIS_DIR / "comments" / "scripts"
QUERY_SKILL_SCRIPTS = HARNESS_MODULES / "skills" / "query" / "asc-harness-query-find-kernel-apis" / "scripts"

for _entry in (str(COMMENT_SCRIPTS), str(APIS_DIR), str(QUERY_SKILL_SCRIPTS)):
    if _entry not in sys.path:
        sys.path.insert(0, _entry)

import comment_schema as cs
import header_index as hi
import output_renderer as ordr
import simt_scanner as ss


def _read_overload_keys(index_dir: Path) -> list[tuple[str, str, str]]:
    conn = sqlite3.connect(str(index_dir / "overloads.sqlite"))
    try:
        return conn.execute(
            "SELECT header_relpath, api_name, override_id FROM overloads ORDER BY header_relpath, api_name, override_id"
        ).fetchall()
    finally:
        conn.close()


class Pr8950ReviewRegressionTest(unittest.TestCase):
    def test_legacy_fallback_toggle_incremental_matches_full_rebuild(self) -> None:
        """PR #8950 review #1: toggling allow_legacy_fallback must invalidate unchanged headers."""
        a_legacy = "#if __NPU_ARCH__ == 3510\n__simd_callee__ void asc_test_a(float x);\n#endif\n"
        b_legacy = "#if __NPU_ARCH__ == 3510\n__simd_callee__ void asc_test_b(float x);\n#endif\n"
        a_tagged = (
            "#if __NPU_ARCH__ == 3510\n"
            "/**\n"
            " * @ingroup simd_c_api.reg_compute.arith_basic\n"
            " * @override_id asc_test_a__f32\n"
            " * @archs 3510\n"
            " * @brief test a\n"
            " */\n"
            "__simd_callee__ void asc_test_a(float x);\n"
            "#endif\n"
        )

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            sdk = root / "sdk"
            capi = sdk / "include" / "c_api" / "reg_compute" / "compute"
            capi.mkdir(parents=True)
            idx_inc = root / "idx_inc"
            idx_full = root / "idx_full"

            (capi / "reg_arith.h").write_text(a_legacy, encoding="utf-8")
            (capi / "reg_fused.h").write_text(b_legacy, encoding="utf-8")

            r1 = hi.build_index(sdk, index_dir=idx_inc)
            self.assertEqual(r1["counts"]["total_declarations"], 2)

            # First @override_id added to reg_arith.h while reg_fused.h stays unchanged.
            (capi / "reg_arith.h").write_text(a_tagged, encoding="utf-8")
            st_add = hi.index_status(sdk, index_dir=idx_inc)
            self.assertEqual(st_add["status"], "stale")
            self.assertIn("allow_legacy_fallback", st_add["global_stale_keys"])

            r2_inc = hi.build_index(sdk, index_dir=idx_inc)
            r2_full = hi.build_index(sdk, index_dir=idx_full, force=True)
            self.assertEqual(r2_inc["counts"], r2_full["counts"])
            self.assertEqual(_read_overload_keys(idx_inc), _read_overload_keys(idx_full))
            self.assertEqual(r2_inc["counts"]["total_declarations"], 1)

            # Last @override_id removed from reg_arith.h while reg_fused.h stays unchanged.
            (capi / "reg_arith.h").write_text(a_legacy, encoding="utf-8")
            st_rem = hi.index_status(sdk, index_dir=idx_inc)
            self.assertEqual(st_rem["status"], "stale")
            self.assertIn("allow_legacy_fallback", st_rem["global_stale_keys"])

            r3_inc = hi.build_index(sdk, index_dir=idx_inc)
            r3_full = hi.build_index(sdk, index_dir=idx_full, force=True)
            self.assertEqual(r3_inc["counts"], r3_full["counts"])
            self.assertEqual(_read_overload_keys(idx_inc), _read_overload_keys(idx_full))
            self.assertEqual(r3_inc["counts"]["total_declarations"], 2)

    def test_simt_dtype_i32_excludes_unsigned_int_and_u32_matches(self) -> None:
        """PR #8950 review #2: i32 must not match unsigned int or _int_ identifier substrings."""
        res_i32 = ss.lookup_simt(REPO_ROOT, "__bfloat162uint_rn", dtype="i32")
        res_u32 = ss.lookup_simt(REPO_ROOT, "__bfloat162uint_rn", dtype="u32")
        self.assertEqual(res_i32["mode"], "not_found")
        self.assertEqual(res_u32["mode"], "symbol")
        self.assertEqual(len(res_u32["overloads"]), 1)

        signed_i32 = ss.lookup_simt(REPO_ROOT, "__bfloat162int_rn", dtype="i32")
        signed_u32 = ss.lookup_simt(REPO_ROOT, "__bfloat162int_rn", dtype="u32")
        self.assertEqual(signed_i32["mode"], "symbol")
        self.assertEqual(len(signed_i32["overloads"]), 1)
        self.assertEqual(signed_u32["mode"], "not_found")

        # Multi-word unsigned short / unsigned long long should not match signed i16/i32/i64.
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ushort_rn", dtype="i16")["mode"], "not_found")
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ushort_rn", dtype="i32")["mode"], "not_found")
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ushort_rn", dtype="u16")["mode"], "symbol")
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ull_rn", dtype="i64")["mode"], "not_found")
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ull_rn", dtype="i32")["mode"], "not_found")
        self.assertEqual(ss.lookup_simt(REPO_ROOT, "__bfloat162ull_rn", dtype="u64")["mode"], "symbol")

        # Macros referencing __internal_int_as_float must not false-match --dtype i32.
        nan_i32 = ss.lookup_simt(REPO_ROOT, "ASCRT_NAN_F", dtype="i32")
        self.assertEqual(nan_i32["mode"], "not_found")

    def test_read_rejects_removed_annotations_flag(self) -> None:
        """PR #8950 review #3: read must reject unsupported --annotations flag instead of ignoring it."""
        for script in (QUERY_SKILL_SCRIPTS / "api_query.py", APIS_DIR / "access.py"):
            proc = subprocess.run(
                [sys.executable, str(script), "read", "include/simt_api/asc_simt.h", "--annotations", "on"],
                cwd=REPO_ROOT,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(proc.returncode, 2, f"expected exit 2 for {script.name}, got {proc.returncode}")
            self.assertIn("unrecognized arguments: --annotations", proc.stderr)

    def test_readonly_cache_dir_allows_status_search_and_lookup(self) -> None:
        """Pre-built C API SQLite index must remain queryable in a read-only sandbox cache dir."""
        hdr = (
            "#if __NPU_ARCH__ == 3510\n"
            "/**\n"
            " * @ingroup simd_c_api.reg_compute.arith_basic\n"
            " * @override_id asc_ro_demo__f32\n"
            " * @archs 3510\n"
            " * @brief readonly sandbox demo\n"
            " */\n"
            "__simd_callee__ void asc_ro_demo(float x);\n"
            "#endif\n"
        )
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            sdk = root / "sdk"
            capi = sdk / "include" / "c_api" / "reg_compute" / "compute"
            capi.mkdir(parents=True)
            hfile = capi / "reg_arith.h"
            hfile.write_text(hdr, encoding="utf-8")
            idx = root / "idx_ro"
            hi.build_index(sdk, index_dir=idx)

            try:
                for p in idx.rglob("*"):
                    p.chmod(0o444 if p.is_file() else 0o555)
                idx.chmod(0o555)

                st = hi.index_status(sdk, index_dir=idx)
                self.assertEqual(st["status"], "up_to_date")
                ensured = hi.ensure_index(sdk, index_dir=idx)
                self.assertEqual(ensured, idx.resolve())
                res = hi.search_index(idx, query="asc_ro_demo")
                self.assertEqual(res["hit_count"], 1)
                lk = hi.lookup_symbol_or_override(idx, "asc_ro_demo", include_slice_from_sdk=sdk)
                self.assertEqual(lk["mode"], "symbol")

                # Even if a header changes while cache dir is read-only, ensure_index reuses existing index.
                hfile.write_text(hdr + "// edited\n", encoding="utf-8")
                self.assertEqual(hi.index_status(sdk, index_dir=idx)["status"], "stale")
                reused = hi.ensure_index(sdk, index_dir=idx)
                self.assertEqual(reused, idx.resolve())
            finally:
                idx.chmod(0o755)
                for p in idx.rglob("*"):
                    p.chmod(0o644 if p.is_file() else 0o755)

    def test_api_query_rules_surfaces_vf_language_hard_constraints(self) -> None:
        """api_query.py rules must surface uint16_t VF loop induction and address-space deref hard constraints."""
        proc = subprocess.run(
            [sys.executable, str(QUERY_SKILL_SCRIPTS / "api_query.py"), "rules"],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr)
        out = proc.stdout
        self.assertIn("Induction variable must have a type uint16_t", out)
        self.assertIn("for (uint16_t i = 0; i < repeat_times; ++i)", out)
        self.assertIn("only __ubuf__ and __gm__ and local memory pointer can be dereferenced", out)
        self.assertIn("__cbuf__", out)

        proc_cube = subprocess.run(
            [sys.executable, str(QUERY_SKILL_SCRIPTS / "api_query.py"), "rules", "--profile", "cube_dma"],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(proc_cube.returncode, 0, proc_cube.stderr)
        self.assertIn("Only __ubuf__, __gm__, and local memory pointers can be dereferenced", proc_cube.stdout)

        # VF profile views (including arith_basic with no leaf group contract) must inherit
        # the umbrella simd_c_api.reg_compute contract containing the uint16_t induction constraint.
        for vf_profile in ("vf_ub_mem", "arith_basic", "reg_convert"):
            with self.subTest(vf_profile=vf_profile):
                proc_vf = subprocess.run(
                    [sys.executable, str(QUERY_SKILL_SCRIPTS / "api_query.py"), "rules", "--profile", vf_profile],
                    cwd=REPO_ROOT,
                    capture_output=True,
                    text=True,
                    check=False,
                )
                self.assertEqual(proc_vf.returncode, 0, proc_vf.stderr)
                vf_data = json.loads(proc_vf.stdout)
                self.assertEqual(vf_data["profile"], vf_profile)
                group_ids = [g["group_id"] for g in vf_data["group_contracts"]]
                self.assertIn("simd_c_api.reg_compute", group_ids)
                self.assertIn("Induction variable must have a type uint16_t", proc_vf.stdout)


class ProgressiveLookupAndBudgetTest(unittest.TestCase):
    def _run_api_query(self, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-B", str(QUERY_SKILL_SCRIPTS / "api_query.py"), *args],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )

    def test_multi_overload_capi_lookup_auto_summarizes_and_stays_under_budget(self) -> None:
        """Multi-overload C API symbols (>3) auto-summarize with shared contract and fit <= 8000 chars."""
        for sym in ("asc_copy_ub2gm_align", "asc_copy_l0c2gm", "asc_mmad", "asc_cast", "asc_loadalign"):
            with self.subTest(symbol=sym):
                p_txt = self._run_api_query("lookup", sym, "--read")
                self.assertEqual(p_txt.returncode, 0, p_txt.stderr)
                out_txt = p_txt.stdout.rstrip("\n")
                self.assertLessEqual(len(out_txt), 8000, f"{sym} text len={len(out_txt)}")
                self.assertIn("overloads (override_id | signature | location):", out_txt)
                self.assertIn("next_step:", out_txt)

                p_json = self._run_api_query("lookup", sym, "--read", "--format", "json")
                self.assertEqual(p_json.returncode, 0, p_json.stderr)
                out_json = p_json.stdout.rstrip("\n")
                self.assertLessEqual(len(out_json), 8000, f"{sym} json len={len(out_json)}")
                data = json.loads(out_json)
                self.assertEqual(data["mode"], "symbol_summary")
                self.assertTrue(data["read_deferred"])
                self.assertGreater(data["total_overloads"], 3)
                self.assertIn("shared_fields", data)

    def test_small_family_and_dtype_alias_read_return_deduped_slices(self) -> None:
        """Small families (<=3) and --dtype aliases (fp16/bf16/int32) return real slices without param duplication."""
        p_fma = self._run_api_query("lookup", "asc_fma", "--read")
        self.assertEqual(p_fma.returncode, 0, p_fma.stderr)
        self.assertLessEqual(len(p_fma.stdout.rstrip("\n")), 8000)
        self.assertEqual(p_fma.stdout.count("@override_id asc_fma__"), 3)

        # --dtype fp16 maps to half; --dtype int32 excludes uint32_t.
        p_fp16 = self._run_api_query("lookup", "asc_copy_l0c2gm", "--dtype", "fp16", "--read", "--format", "json")
        self.assertEqual(p_fp16.returncode, 0, p_fp16.stderr)
        self.assertLessEqual(len(p_fp16.stdout.rstrip("\n")), 8000)
        d_fp16 = json.loads(p_fp16.stdout)
        self.assertEqual(d_fp16["mode"], "symbol")
        self.assertGreaterEqual(len(d_fp16["overloads"]), 1)
        self.assertIn("header_slice", d_fp16["overloads"][0])
        self.assertNotIn("params", d_fp16["overloads"][0])

        p_i32 = self._run_api_query("lookup", "asc_copy_ub2gm_align", "--dtype", "int32", "--format", "json")
        self.assertEqual(p_i32.returncode, 0, p_i32.stderr)
        d_i32 = json.loads(p_i32.stdout)
        self.assertEqual(d_i32["mode"], "symbol")
        self.assertTrue(all(ov["src_dtype"] == "int32_t" for ov in d_i32["overloads"]))

    def test_batch_override_id_lookup_across_api_query_and_access(self) -> None:
        """Repeatable and comma-separated --override-id batch-reads exact slices without positional target."""
        oid1 = "asc_copy_ub2gm_align__PGf16_PUf16_u32"
        oid2 = "asc_copy_ub2gm_align__PGf32_PUf32_u32"

        p_rep = self._run_api_query("lookup", "--override-id", oid1, "--override-id", oid2, "--read")
        self.assertEqual(p_rep.returncode, 0, p_rep.stderr)
        self.assertLessEqual(len(p_rep.stdout.rstrip("\n")), 8000)
        self.assertIn(f"=== {oid1}", p_rep.stdout)
        self.assertIn(f"=== {oid2}", p_rep.stdout)
        self.assertIn("half*", p_rep.stdout)
        self.assertIn("float*", p_rep.stdout)

        p_csv = self._run_api_query(
            "lookup", "--override-id", f"{oid1},{oid2},nonexistent_oid", "--read", "--format", "json"
        )
        self.assertEqual(p_csv.returncode, 0, p_csv.stderr)
        d_csv = json.loads(p_csv.stdout)
        self.assertEqual(d_csv["mode"], "override_ids")
        self.assertEqual(d_csv["matched_count"], 2)
        self.assertEqual(d_csv["missing_ids"], ["nonexistent_oid"])
        self.assertEqual([h["override_id"] for h in d_csv["hits"]], [oid1, oid2])
        self.assertTrue(all("header_slice" in h and "params" not in h for h in d_csv["hits"]))

        p_acc = subprocess.run(
            [sys.executable, "-B", str(APIS_DIR / "access.py"), "lookup", "--override-id", f"{oid1},{oid2}", "--read"],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_acc.returncode, 0, p_acc.stderr)
        d_acc = json.loads(p_acc.stdout)
        self.assertEqual(d_acc["mode"], "override_ids")
        self.assertEqual(d_acc["matched_count"], 2)

    def test_max_chars_budget_preserves_valid_json_and_allows_unlimited_zero(self) -> None:
        """--max-chars enforces strict caps in text & valid JSON; 0 disables truncation; tiny JSON budget exits 2."""
        for cap in (1200, 300, ordr.MIN_JSON_MAX_CHARS):
            with self.subTest(cap=cap):
                p_js = self._run_api_query(
                    "lookup",
                    "asc_copy_l0c2gm",
                    "--dtype",
                    "fp16",
                    "--read",
                    "--format",
                    "json",
                    "--max-chars",
                    str(cap),
                )
                self.assertEqual(p_js.returncode, 0, p_js.stderr)
                raw = p_js.stdout.rstrip("\n")
                self.assertLessEqual(len(raw), cap, f"json exceeded cap={cap}: len={len(raw)}")
                parsed = json.loads(raw)
                self.assertTrue(parsed["ok"])
                self.assertTrue(parsed["truncated"])

        # Tiny positive budgets unable to fit the minimal valid JSON envelope must be rejected cleanly.
        for too_small in (32, ordr.MIN_JSON_MAX_CHARS - 1):
            with self.subTest(too_small=too_small):
                p_small = self._run_api_query("lookup", "asc_fma", "--format", "json", "--max-chars", str(too_small))
                self.assertEqual(p_small.returncode, 2, p_small.stdout + p_small.stderr)
                self.assertEqual(p_small.stderr.strip(), "")
                err_doc = json.loads(p_small.stdout)
                self.assertFalse(err_doc["ok"])
                self.assertIn(str(ordr.MIN_JSON_MAX_CHARS), err_doc["error"]["message"])
                with self.assertRaises(ValueError):
                    ordr.apply_json_budget({"ok": True, "count": 0, "items": []}, max_chars=too_small)

        # Text mode still honors tiny positive budgets strictly.
        p_txt_small = self._run_api_query("lookup", "asc_fma", "--format", "text", "--max-chars", "32")
        self.assertEqual(p_txt_small.returncode, 0, p_txt_small.stderr)
        self.assertLessEqual(len(p_txt_small.stdout.rstrip("\n")), 32)

        p_txt = self._run_api_query("lookup", "asc_copy_l0c2gm", "--dtype", "fp16", "--read", "--max-chars", "1200")
        self.assertEqual(p_txt.returncode, 0, p_txt.stderr)
        self.assertLessEqual(len(p_txt.stdout.rstrip("\n")), 1200)
        self.assertIn("[truncated to <= 1200 chars", p_txt.stdout)

        p_unlim = self._run_api_query("lookup", "asc_copy_l0c2gm", "--dtype", "fp16", "--read", "--max-chars", "0")
        self.assertEqual(p_unlim.returncode, 0, p_unlim.stderr)
        self.assertGreater(len(p_unlim.stdout), 8000)
        self.assertNotIn("[truncated to <=", p_unlim.stdout)

        # CLI validation errors
        self.assertEqual(self._run_api_query("lookup").returncode, 2)
        self.assertEqual(self._run_api_query("lookup", "asc_fma", "--max-chars", "-1").returncode, 2)
        self.assertEqual(self._run_api_query("lookup", "--scope", "simt", "--override-id", "x").returncode, 2)

    def test_simt_multi_overload_auto_summarizes_and_renderer_is_standalone(self) -> None:
        """Multi-overload SIMT lookup summarizes cleanly and output_renderer works on pure dicts."""
        p_simt = self._run_api_query("lookup", "asc_stcg", "--scope", "simt", "--read")
        self.assertEqual(p_simt.returncode, 0, p_simt.stderr)
        self.assertLessEqual(len(p_simt.stdout.rstrip("\n")), 8000)
        self.assertIn("(summary mode)", p_simt.stdout)
        self.assertIn("next_step:", p_simt.stdout)

        p_simt_js = self._run_api_query("lookup", "asc_stcg", "--scope", "simt", "--read", "--format", "json")
        self.assertEqual(p_simt_js.returncode, 0, p_simt_js.stderr)
        d_simt = json.loads(p_simt_js.stdout)
        self.assertEqual(d_simt["mode"], "symbol_summary")
        self.assertGreater(d_simt["count"], 3)

        # Pure unit check of decoupled output_renderer without touching SQLite/files
        capped = ordr.apply_text_budget("line\n" * 500, max_chars=200, hint="use --dtype float")
        self.assertLessEqual(len(capped), 200)
        self.assertIn("use --dtype float", capped)


class ProfileDomainValidationAndCliGuidanceTest(unittest.TestCase):
    """Verify unified schema-driven --profile/--domain validation and CLI mistyped-flag guidance."""

    API_QUERY = QUERY_SKILL_SCRIPTS / "api_query.py"
    ACCESS_CLI = APIS_DIR / "access.py"
    HEADER_INDEX_CLI = COMMENT_SCRIPTS / "header_index.py"

    @classmethod
    def setUpClass(cls) -> None:
        cls._tmp = tempfile.TemporaryDirectory(prefix="asc-api-query-valid-")
        root = Path(cls._tmp.name)
        cls.sdk = root / "sdk"
        capi = cls.sdk / "include" / "c_api" / "reg_compute" / "compute"
        capi.mkdir(parents=True)
        (capi / "reg_arith.h").write_text(
            "#if __NPU_ARCH__ == 3510\n"
            "/**\n"
            " * @ingroup simd_c_api.reg_compute.reg_arith\n"
            " * @override_id asc_add__vf32\n"
            " * @archs 3510\n"
            " * @brief elementwise vector add\n"
            " */\n"
            "__simd_callee__ void asc_add(float x, float y);\n"
            "#endif\n",
            encoding="utf-8",
        )
        cls.idx = root / "idx"
        hi.build_index(cls.sdk, index_dir=cls.idx)
        cls.all_profiles = sorted(cs.load_schema()["profiles"].keys())
        cls.all_domains = ["AIC", "AIV", "Core", "Scalar", "VF"]

    @classmethod
    def tearDownClass(cls) -> None:
        cls._tmp.cleanup()

    def _run_cli(self, script: Path, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-B", str(script), *args], cwd=REPO_ROOT, capture_output=True, text=True, check=False
        )

    def test_arch_confused_with_profile_rejected_consistently(self) -> None:
        for bad_val in ("dav-3510", "dav3510", "d352-cube"):
            for cmd_args in (
                ("rules", "--profile", bad_val),
                ("search", "asc_add", "--index-dir", str(self.idx), "--profile", bad_val),
                ("catalog", "--index-dir", str(self.idx), "--profile", bad_val),
            ):
                with self.subTest(val=bad_val, cmd=cmd_args[0]):
                    proc = self._run_cli(self.API_QUERY, *cmd_args)
                    self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                    self.assertNotIn("Traceback", proc.stdout + proc.stderr)
                    self.assertNotIn("Found 0", proc.stdout)
                    self.assertIn("--arch", proc.stderr)
                    for pid in self.all_profiles:
                        self.assertIn(pid, proc.stderr)
                    if bad_val == "d352-cube":
                        self.assertIn("did you mean: cube_compute, cube_dma", proc.stderr)

    def test_domain_and_umbrella_groups_confused_with_profile(self) -> None:
        for cmd_args in (
            ("rules", "--profile", "VF"),
            ("search", "asc_add", "--index-dir", str(self.idx), "--profile", "VF"),
            ("catalog", "--index-dir", str(self.idx), "--profile", "VF"),
        ):
            with self.subTest(case="domain_VF", cmd=cmd_args[0]):
                proc = self._run_cli(self.API_QUERY, *cmd_args)
                self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                self.assertNotIn("Traceback", proc.stdout + proc.stderr)
                self.assertIn("--domain VF", proc.stderr)
                self.assertIn("did you mean:", proc.stderr)
                self.assertIn("arith_basic", proc.stderr)
                self.assertIn("vf_ub_mem", proc.stderr)

        umbrella_cases = (
            ("reg_compute", ("arith_basic", "fused_reduce", "vf_ub_mem")),
            ("regbase", ("arith_basic", "vf_ub_mem")),
            ("vector_datamove", ("vector_dma",)),
            ("simd_c_api.reg_compute", ("arith_basic", "reg_convert")),
        )
        for bad_val, expected_suggestions in umbrella_cases:
            for cmd_args in (
                ("rules", "--profile", bad_val),
                ("search", "asc_add", "--index-dir", str(self.idx), "--profile", bad_val),
            ):
                with self.subTest(val=bad_val, cmd=cmd_args[0]):
                    proc = self._run_cli(self.API_QUERY, *cmd_args)
                    self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                    self.assertNotIn("Traceback", proc.stdout + proc.stderr)
                    self.assertNotIn("Found 0", proc.stdout)
                    self.assertIn("did you mean:", proc.stderr)
                    for sugg in expected_suggestions:
                        self.assertIn(sugg, proc.stderr)

        p_simt = self._run_cli(self.API_QUERY, "search", "shfl", "--index-dir", str(self.idx), "--profile", "simt")
        self.assertEqual(p_simt.returncode, 2)
        self.assertIn("--scope simt", p_simt.stderr)

    def test_spelling_typo_empty_and_case_normalization_for_profile(self) -> None:
        p_typo = self._run_cli(
            self.API_QUERY, "search", "asc_add", "--index-dir", str(self.idx), "--profile", "arith_basc"
        )
        self.assertEqual(p_typo.returncode, 2)
        self.assertNotIn("Traceback", p_typo.stderr)
        self.assertIn("did you mean: arith_basic", p_typo.stderr)

        p_empty = self._run_cli(self.API_QUERY, "search", "asc_add", "--index-dir", str(self.idx), "--profile", "")
        self.assertEqual(p_empty.returncode, 2)
        self.assertNotIn("Traceback", p_empty.stderr)

        p_rules = self._run_cli(self.API_QUERY, "rules", "--profile", "ARITH_BASIC")
        self.assertEqual(p_rules.returncode, 0, p_rules.stderr)
        self.assertEqual(json.loads(p_rules.stdout)["profile"], "arith_basic")

        p_search = self._run_cli(
            self.API_QUERY,
            "search",
            "asc_add",
            "--index-dir",
            str(self.idx),
            "--profile",
            "ARITH_BASIC",
            "--format",
            "json",
        )
        self.assertEqual(p_search.returncode, 0, p_search.stderr)
        payload = json.loads(p_search.stdout)
        self.assertEqual(payload["hit_count"], 1)
        self.assertEqual(payload["filters"]["profile"], "arith_basic")

    def test_json_format_emits_structured_error_without_traceback(self) -> None:
        for cmd_args in (
            ("rules", "--profile", "dav-3510", "--format", "json"),
            ("search", "asc_add", "--index-dir", str(self.idx), "--profile", "reg_compute", "--format", "json"),
            ("catalog", "--index-dir", str(self.idx), "--domain", "arith_basic", "--format", "json"),
        ):
            with self.subTest(cmd=cmd_args[0]):
                proc = self._run_cli(self.API_QUERY, *cmd_args)
                self.assertEqual(proc.returncode, 2)
                self.assertEqual(proc.stderr.strip(), "")
                self.assertNotIn("Traceback", proc.stdout + proc.stderr)
                err_obj = json.loads(proc.stdout)
                self.assertFalse(err_obj["ok"])
                self.assertEqual(err_obj["command"], cmd_args[0])
                self.assertEqual(err_obj["count"], 0)
                self.assertEqual(err_obj["items"], [])
                err = err_obj["error"]
                self.assertIn("reason", err)
                self.assertIn("hint", err)
                self.assertTrue(err["valid_values"])

    def test_domain_validation_and_simt_catalog_filter_rejection(self) -> None:
        for bad_dom, expected_token in (
            ("dav-3510", "--arch"),
            ("arith_basic", "--profile arith_basic"),
            ("bogus_dom", "valid --domain values (5)"),
            ("", "valid --domain values (5)"),
        ):
            with self.subTest(domain=bad_dom):
                proc = self._run_cli(
                    self.API_QUERY, "search", "asc_add", "--index-dir", str(self.idx), "--domain", bad_dom
                )
                self.assertEqual(proc.returncode, 2)
                self.assertNotIn("Traceback", proc.stderr)
                self.assertIn(expected_token, proc.stderr)
                for dom in self.all_domains:
                    self.assertIn(dom, proc.stderr)

        p_ok = self._run_cli(
            self.API_QUERY, "search", "asc_add", "--index-dir", str(self.idx), "--domain", "vf", "--format", "json"
        )
        self.assertEqual(p_ok.returncode, 0, p_ok.stderr)
        self.assertEqual(json.loads(p_ok.stdout)["filters"]["domain"], "VF")

        p_simt_cat = self._run_cli(self.API_QUERY, "catalog", "--scope", "simt", "--profile", "dav-3510")
        self.assertEqual(p_simt_cat.returncode, 2)
        self.assertIn("--scope c_api", p_simt_cat.stderr)

    def test_cli_mistyped_flag_guidance_preserves_exit_2(self) -> None:
        cases = (
            (("lookup", "asc_fma", "--full"), "--full", "--override-id"),
            (("search", "exp", "--match", "literal"), "--match literal", "--api"),
            (("search", "--symbol", "asc_add"), "--symbol", "--api"),
            (("search", "--query", "exp"), "--query", "positional"),
            (("search", "--grep", "exp"), "--grep", "positional"),
            (("search", "asc_add", "--read"), "--read", "lookup"),
            (("lookup", "asc_fma", "--profile", "arith_basic"), "--profile", "search"),
            (("rules", "--domain", "VF"), "--domain", "--profile"),
            (("search", "exp", "--product", "Ascend950DT"), "--product", "--arch"),
        )
        for cli_args, expected_unrec, expected_hint in cases:
            with self.subTest(args=cli_args):
                proc = self._run_cli(self.API_QUERY, *cli_args)
                self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                self.assertNotIn("Traceback", proc.stderr)
                self.assertIn(f"unrecognized arguments: {expected_unrec}", proc.stderr)
                self.assertIn("hint:", proc.stderr)
                self.assertIn(expected_hint, proc.stderr)

    def test_access_and_header_index_cli_share_validation_without_traceback(self) -> None:
        for script, cli_args, expect_json_stdout in (
            (self.ACCESS_CLI, ("rules", "--profile", "dav-3510"), False),
            (self.ACCESS_CLI, ("search", "asc_add", "--index-dir", str(self.idx), "--profile", "reg_compute"), True),
            (self.ACCESS_CLI, ("catalog", "--index-dir", str(self.idx), "--domain", "invalid_dom"), False),
            (self.HEADER_INDEX_CLI, ("rules", "--profile", "VF"), False),
            (
                self.HEADER_INDEX_CLI,
                ("search", "asc_add", "--index-dir", str(self.idx), "--profile", "reg_compute", "--format", "json"),
                True,
            ),
        ):
            with self.subTest(script=script.name, cmd=cli_args[0]):
                proc = self._run_cli(script, *cli_args)
                self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                self.assertNotIn("Traceback", proc.stdout + proc.stderr)
                if expect_json_stdout:
                    self.assertEqual(proc.stderr.strip(), "")
                    err_obj = json.loads(proc.stdout)
                    self.assertFalse(err_obj["ok"])
                    self.assertEqual(err_obj["count"], 0)
                    self.assertEqual(err_obj["items"], [])
                    self.assertEqual(err_obj["error"]["reason"], "umbrella_group_not_profile")


class UnifiedJsonContractAndHardeningTest(unittest.TestCase):
    """Verify unified ok/command/count/items JSON schema, zero JSONDecodeError, and arch/bounds validation."""

    API_QUERY = QUERY_SKILL_SCRIPTS / "api_query.py"
    ACCESS_CLI = APIS_DIR / "access.py"

    def _run_cli(self, script: Path, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-B", str(script), *args], cwd=REPO_ROOT, capture_output=True, text=True, check=False
        )

    def _assert_unified_envelope(self, payload: dict, *, command: str, ok: bool = True) -> None:
        self.assertEqual(payload.get("ok"), ok)
        self.assertEqual(payload.get("command"), command)
        self.assertIsInstance(payload.get("items"), list)
        self.assertEqual(payload.get("count"), len(payload["items"]))

    def test_all_api_query_subcommands_emit_unified_json_envelope(self) -> None:
        # 1. search --format json (c_api, simt, all)
        p_search = self._run_cli(self.API_QUERY, "search", "asc_fma", "--limit", "3", "--format", "json")
        self.assertEqual(p_search.returncode, 0, p_search.stderr)
        d_search = json.loads(p_search.stdout)
        self._assert_unified_envelope(d_search, command="search")
        self.assertGreater(d_search["count"], 0)
        self.assertEqual(d_search["items"], d_search["hits"])

        p_simt_s = self._run_cli(
            self.API_QUERY, "search", "shfl", "--scope", "simt", "--limit", "3", "--format", "json"
        )
        self.assertEqual(p_simt_s.returncode, 0, p_simt_s.stderr)
        d_simt_s = json.loads(p_simt_s.stdout)
        self._assert_unified_envelope(d_simt_s, command="search")
        self.assertEqual(d_simt_s["items"], d_simt_s["hits"])

        p_all_s = self._run_cli(
            self.API_QUERY, "search", "asc_fma", "--scope", "all", "--limit", "2", "--format", "json"
        )
        self.assertEqual(p_all_s.returncode, 0, p_all_s.stderr)
        d_all_s = json.loads(p_all_s.stdout)
        self._assert_unified_envelope(d_all_s, command="search")
        self.assertGreater(d_all_s["count"], 0)

        # 2. lookup <symbol> (small family default cap & unlimited, >3 summary), lookup <override_id>, batch, not_found
        p_sym_cap = self._run_cli(self.API_QUERY, "lookup", "asc_fma", "--format", "json")
        self.assertEqual(p_sym_cap.returncode, 0, p_sym_cap.stderr)
        self.assertLessEqual(len(p_sym_cap.stdout.rstrip("\n")), 8000)
        d_sym_cap = json.loads(p_sym_cap.stdout)
        self._assert_unified_envelope(d_sym_cap, command="lookup")
        self.assertEqual(d_sym_cap["items"], d_sym_cap["overloads"])

        p_sym = self._run_cli(self.API_QUERY, "lookup", "asc_fma", "--format", "json", "--max-chars", "0")
        self.assertEqual(p_sym.returncode, 0, p_sym.stderr)
        d_sym = json.loads(p_sym.stdout)
        self._assert_unified_envelope(d_sym, command="lookup")
        self.assertEqual(d_sym["count"], 3)
        self.assertEqual(d_sym["items"], d_sym["overloads"])
        oid = d_sym["items"][0]["override_id"]

        p_sym_read = self._run_cli(
            self.API_QUERY, "lookup", "asc_fma", "--read", "--format", "json", "--max-chars", "0"
        )
        self.assertEqual(p_sym_read.returncode, 0, p_sym_read.stderr)
        d_sym_read = json.loads(p_sym_read.stdout)
        self._assert_unified_envelope(d_sym_read, command="lookup")
        self.assertEqual(d_sym_read["count"], 3)
        self.assertTrue(all("header_slice" in it for it in d_sym_read["items"]))

        p_sum = self._run_cli(self.API_QUERY, "lookup", "asc_copy_ub2gm_align", "--read", "--format", "json")
        self.assertEqual(p_sum.returncode, 0, p_sum.stderr)
        self.assertLessEqual(len(p_sum.stdout.rstrip("\n")), 8000)
        d_sum = json.loads(p_sum.stdout)
        self._assert_unified_envelope(d_sum, command="lookup")
        self.assertEqual(d_sum["mode"], "symbol_summary")
        self.assertEqual(d_sum["items"], d_sum["overloads"])

        # Exact override_id lookup MUST expose items, overloads, AND hit (prevents KeyError: 'overloads')
        p_oid = self._run_cli(self.API_QUERY, "lookup", oid, "--read", "--format", "json")
        self.assertEqual(p_oid.returncode, 0, p_oid.stderr)
        self.assertLessEqual(len(p_oid.stdout.rstrip("\n")), 8000)
        d_oid = json.loads(p_oid.stdout)
        self._assert_unified_envelope(d_oid, command="lookup")
        self.assertEqual(d_oid["mode"], "override_id")
        self.assertEqual(d_oid["count"], 1)
        self.assertEqual(d_oid["items"][0]["override_id"], oid)
        self.assertEqual(d_oid["overloads"][0]["override_id"], oid)
        self.assertEqual(d_oid["hit"]["override_id"], oid)
        self.assertIn("header_slice", d_oid["items"][0])

        # Batch --override-id lookup exposes items and hits in lockstep within default 8000 budget
        p_batch = self._run_cli(
            self.API_QUERY,
            "lookup",
            "--override-id",
            "asc_copy_ub2gm_align__PGf16_PUf16_u32,asc_copy_ub2gm_align__PGf32_PUf32_u32",
            "--read",
            "--format",
            "json",
        )
        self.assertEqual(p_batch.returncode, 0, p_batch.stderr)
        self.assertLessEqual(len(p_batch.stdout.rstrip("\n")), 8000)
        d_batch = json.loads(p_batch.stdout)
        self._assert_unified_envelope(d_batch, command="lookup")
        self.assertEqual(d_batch["count"], 2)
        self.assertEqual(d_batch["items"], d_batch["hits"])

        # Missing symbol lookup is ok=True, count=0, items=[]
        p_nf = self._run_cli(self.API_QUERY, "lookup", "asc_definitely_nonexistent_xyz", "--format", "json")
        self.assertEqual(p_nf.returncode, 0, p_nf.stderr)
        d_nf = json.loads(p_nf.stdout)
        self._assert_unified_envelope(d_nf, command="lookup")
        self.assertEqual(d_nf["mode"], "not_found")
        self.assertEqual(d_nf["count"], 0)
        self.assertEqual(d_nf["overloads"], [])

        # 3. catalog, rules, read, discover, status
        for cmd_args, expected_cmd in (
            (("catalog", "--profile", "arith_basic", "--format", "json"), "catalog"),
            (("catalog", "--scope", "simt", "--format", "json"), "catalog"),
            (("rules", "--format", "json"), "rules"),
            (("rules", "--profile", "vf_ub_mem", "--format", "json"), "rules"),
            (("read", "include/simt_api/asc_simt.h", "--offset", "0", "--limit", "5", "--format", "json"), "read"),
            (("discover", "--format", "json"), "discover"),
            (("status", "--format", "json"), "status"),
        ):
            with self.subTest(cmd=cmd_args):
                proc = self._run_cli(self.API_QUERY, *cmd_args)
                self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
                parsed = json.loads(proc.stdout)
                self._assert_unified_envelope(parsed, command=expected_cmd)

    def test_json_mode_errors_never_cause_json_decode_error(self) -> None:
        error_cases = (
            # Bounds error on read (default json)
            ("read", "include/simt_api/asc_simt.h", "--offset", "0", "--limit", "10000"),
            # Allowlist rejection on read (default json)
            ("read", "../outside.h", "--offset", "0", "--limit", "10"),
            # Argparse unrecognized flag WITH --format json
            ("search", "exp", "--match", "literal", "--format", "json"),
            ("lookup", "asc_fma", "--full", "--format", "json"),
            # Invalid --arch / --limit / --arity / SIMT filter WITH --format json
            ("rules", "--arch", "arith_basic", "--format", "json"),
            ("rules", "--arch", "Ascend950DT", "--format", "json"),
            ("rules", "--arch", "", "--format", "json"),
            ("search", "exp", "--limit", "0", "--format", "json"),
            ("search", "exp", "--arity", "-1", "--format", "json"),
            ("lookup", "--format", "json"),
            ("catalog", "--scope", "simt", "--profile", "dav-3510", "--format", "json"),
            ("build", "--format", "json"),
        )
        for cli_args in error_cases:
            with self.subTest(args=cli_args):
                proc = self._run_cli(self.API_QUERY, *cli_args)
                self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
                self.assertEqual(proc.stderr.strip(), "", f"unexpected stderr in JSON mode: {proc.stderr!r}")
                parsed = json.loads(proc.stdout)
                self._assert_unified_envelope(parsed, command=cli_args[0], ok=False)
                self.assertEqual(parsed["count"], 0)
                self.assertEqual(parsed["items"], [])
                self.assertIn("error", parsed)
                self.assertTrue(parsed["error"].get("message"))

    def test_json_budget_keeps_items_and_aliases_synchronized(self) -> None:
        for cap in (1500, 300):
            with self.subTest(cap=cap):
                proc = self._run_cli(
                    self.API_QUERY,
                    "lookup",
                    "asc_copy_l0c2gm",
                    "--dtype",
                    "fp16",
                    "--read",
                    "--format",
                    "json",
                    "--max-chars",
                    str(cap),
                )
                self.assertEqual(proc.returncode, 0, proc.stderr)
                raw = proc.stdout.rstrip("\n")
                self.assertLessEqual(len(raw), cap)
                parsed = json.loads(raw)
                self._assert_unified_envelope(parsed, command="lookup", ok=True)
                self.assertTrue(parsed["truncated"])
                if "overloads" in parsed:
                    self.assertEqual(parsed["items"], parsed["overloads"])

    def test_access_cli_unified_json_envelope_and_errors(self) -> None:
        p_oid = self._run_cli(self.ACCESS_CLI, "lookup", "asc_fma__vf32_vf32_vf32_vb", "--read")
        self.assertEqual(p_oid.returncode, 0, p_oid.stderr)
        d_oid = json.loads(p_oid.stdout)
        self._assert_unified_envelope(d_oid, command="lookup")
        self.assertEqual(d_oid["count"], 1)
        self.assertEqual(d_oid["overloads"][0]["override_id"], "asc_fma__vf32_vf32_vf32_vb")
        self.assertEqual(d_oid["hit"]["override_id"], "asc_fma__vf32_vf32_vf32_vb")

        p_bad_read = self._run_cli(
            self.ACCESS_CLI, "read", "include/simt_api/asc_simt.h", "--offset", "0", "--limit", "10000"
        )
        self.assertEqual(p_bad_read.returncode, 2)
        self.assertEqual(p_bad_read.stderr.strip(), "")
        d_err = json.loads(p_bad_read.stdout)
        self._assert_unified_envelope(d_err, command="read", ok=False)

        p_bad_arch = self._run_cli(self.ACCESS_CLI, "search", "asc_fma", "--arch", "VF")
        self.assertEqual(p_bad_arch.returncode, 2)
        self.assertEqual(p_bad_arch.stderr.strip(), "")
        d_arch_err = json.loads(p_bad_arch.stdout)
        self._assert_unified_envelope(d_arch_err, command="search", ok=False)
        self.assertEqual(d_arch_err["error"]["reason"], "domain_confused_with_arch")


class SearchRecallAndDtypeNormalizationTest(unittest.TestCase):
    """Verify two-stage strict-AND -> relaxed-OR/BM25 recall and complete --dtype alias normalization."""

    API_QUERY = QUERY_SKILL_SCRIPTS / "api_query.py"

    def _run_search_json(self, *args: str) -> dict:
        proc = subprocess.run(
            [sys.executable, "-B", str(self.API_QUERY), "search", *args, "--format", "json"],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        self.assertEqual(proc.stderr.strip(), "")
        return json.loads(proc.stdout)

    def test_multi_word_natural_language_queries_relax_to_bm25_or_with_flag(self) -> None:
        # Strict single/exact query does NOT trigger relaxed_match
        d_strict = self._run_search_json("subnormal exp", "--dtype", "float", "--limit", "5")
        self.assertTrue(d_strict["ok"])
        self.assertGreater(d_strict["count"], 0)
        self.assertFalse(d_strict["relaxed_match"])

        # Replay historical multi-word 0-hit queries across C API and SIMT
        replay_cases = (
            (
                ("reduce sum max add multiply", "--limit", "5"),
                {"asc_reduce_sum", "asc_reduce_max", "asc_add", "asc_madd", "asc_mula"},
            ),
            (
                ("load store float half bfloat16 int8", "--limit", "5"),
                {"asc_loadalign", "asc_storealign", "asc_storealign_pack", "asc_loadunalign"},
            ),
            (
                ("round convert float to int8 half bfloat16", "--limit", "5"),
                {
                    "asc_half2bfloat16_rn",
                    "asc_bfloat162half_rn",
                    "asc_float2half_rn",
                    "asc_float2int32_rn",
                    "asc_float2bfloat16_rn",
                },
            ),
            (
                ("syncthreads barrier shared ubuf", "--scope", "simt", "--limit", "5"),
                {"ThreadBarrier", "SyncBlock", "WarpAllSync", "WarpAnySync"},
            ),
            (
                ("vexp vmax reduction", "--limit", "5"),
                {"asc_reduce_max", "asc_reduce_max_datablock", "asc_exp", "asc_exp_sub"},
            ),
            (
                ("asc_ldcg asc_ldca asc_stcg load cache", "--scope", "simt", "--limit", "5"),
                {"asc_ldcg", "asc_ldca", "asc_stcg"},
            ),
            (("shift lane slide extract", "--limit", "5"), {"asc_shiftleft", "asc_shiftright"}),
        )
        for cli_args, expected_any_apis in replay_cases:
            with self.subTest(query=cli_args[0]):
                d = self._run_search_json(*cli_args)
                self.assertTrue(d["ok"])
                self.assertEqual(d["command"], "search")
                self.assertGreater(d["count"], 0, f"expected relaxed hits for {cli_args}")
                self.assertTrue(d["relaxed_match"], f"expected relaxed_match=True for {cli_args}")
                got_apis = {item.get("api_name") for item in d["items"]}
                self.assertTrue(
                    got_apis & expected_any_apis, f"expected overlap with {expected_any_apis}, got {got_apis}"
                )

        # Text output also surfaces relaxed_match marker clearly
        p_txt = subprocess.run(
            [sys.executable, "-B", str(self.API_QUERY), "search", "reduce sum max add multiply", "--limit", "3"],
            cwd=REPO_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(p_txt.returncode, 0, p_txt.stderr)
        self.assertIn("relaxed_match=true", p_txt.stdout)

    def test_dtype_alias_normalization_across_capi_and_simt_search(self) -> None:
        # C API search with float32/fp32, float16/fp16, bf16, s8/i8, s32/i32 (and int32 excludes uint32_t)
        capi_cases = (
            ("asc_copy_l0c2ub", "float32", {"float"}),
            ("asc_copy_l0c2ub", "fp32", {"float"}),
            ("asc_copy_l0c2ub", "float16", {"half"}),
            ("asc_copy_l0c2ub", "bf16", {"bfloat16_t"}),
            ("asc_copy_l0c2ub", "s32", {"int32_t"}),
            ("asc_copy_l0c2ub", "i32", {"int32_t"}),
            ("asc_copy_gm2l1", "s8", {"int8_t"}),
            ("asc_copy_gm2l1", "i8", {"int8_t"}),
        )
        for q, dtype_alias, expected_dtypes in capi_cases:
            with self.subTest(scope="c_api", query=q, dtype=dtype_alias):
                d = self._run_search_json(q, "--dtype", dtype_alias, "--limit", "5")
                self.assertTrue(d["ok"])
                self.assertGreater(d["count"], 0, f"0 hits for {q} --dtype {dtype_alias}")
                for item in d["items"]:
                    dtypes_present = {item.get("src_dtype"), item.get("dst_dtype")}
                    sig_low = (item.get("signature") or "").lower()
                    self.assertTrue(
                        bool(dtypes_present & expected_dtypes) or any(t in sig_low for t in expected_dtypes),
                        f"unexpected dtype for {dtype_alias}: {item.get('override_id')} ({dtypes_present})",
                    )

        # Word-boundary guard: search --dtype s32 must not false-match uint32_t-only overloads
        d_s32 = self._run_search_json("asc_copy_ub2gm_align", "--dtype", "s32", "--limit", "5")
        self.assertGreater(d_s32["count"], 0)
        self.assertTrue(all(it.get("src_dtype") == "int32_t" for it in d_s32["items"]))

        # SIMT search with float32 / float16 / s32 aliases
        for q, dtype_alias in (("shfl", "float32"), ("atomic", "s32"), ("half", "float16")):
            with self.subTest(scope="simt", query=q, dtype=dtype_alias):
                d = self._run_search_json(q, "--scope", "simt", "--dtype", dtype_alias, "--limit", "5")
                self.assertTrue(d["ok"])
                self.assertGreater(d["count"], 0, f"0 SIMT hits for {q} --dtype {dtype_alias}")


if __name__ == "__main__":
    unittest.main()
