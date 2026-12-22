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

import header_index as hi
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


if __name__ == "__main__":
    unittest.main()
