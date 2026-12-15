# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
"""Run the actual batch CLI and read copied gzip/tar attachment contents."""

import io
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
import zipfile


SCRIPTS = Path(__file__).resolve().parents[1]


class CompressedStaticAssetTests(unittest.TestCase):
    def check_archive(self, name, should_copy=True):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "docs"
            target = root / "rendered"
            source.mkdir()
            (source / "index.md").write_text("# Attachments\n\n[Download](" + name + ")\n")
            (source / "guide.md").write_text("# Another page\n")
            payload = b"actual documentation attachment\n"
            archive = source / name
            if name.endswith(".zip"):
                with zipfile.ZipFile(archive, "w") as package:
                    package.writestr("payload.txt", payload)
            else:
                info = tarfile.TarInfo("payload.txt")
                info.size = len(payload)
                mode = "w:bz2" if name.endswith(".bz2") else "w:gz"
                with tarfile.open(archive, mode) as package:
                    package.addfile(info, io.BytesIO(payload))
            command = [sys.executable, "-c", "from mdparser.cli import main; main()", str(source), "-o", str(target)]
            result = subprocess.run(command, cwd=SCRIPTS, capture_output=True, text=True, check=False, timeout=10)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn('href="' + name + '"', (target / "index.html").read_text())
            copied = target / name
            if not should_copy:
                self.assertFalse(copied.exists(), "batch conversion copied an attachment outside the whitelist")
                return
            self.assertTrue(copied.is_file(), "batch conversion omitted a whitelisted attachment")
            self.assertEqual(copied.read_bytes(), archive.read_bytes())
            if name.endswith(".zip"):
                with zipfile.ZipFile(copied) as package:
                    self.assertEqual(package.read("payload.txt"), payload)
            else:
                with tarfile.open(copied, "r:gz") as package:
                    member = package.extractfile("payload.txt")
                    self.assertIsNotNone(member)
                    self.assertEqual(member.read(), payload)

    def test_directory_with_nested_pages_keeps_root_relative_assets(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "docs"
            chapter = source / "chapter"
            assets = source / "assets"
            output = root / "site"
            chapter.mkdir(parents=True)
            assets.mkdir()
            (chapter / "start.md").write_text("![chart](../assets/chart.svg)\n")
            (chapter / "next.md").write_text("# Next\n")
            image = b'<svg xmlns="http://www.w3.org/2000/svg"><title>chart</title></svg>'
            (assets / "chart.svg").write_bytes(image)
            command = [
                sys.executable,
                "-c",
                "from mdparser.cli import main; main()",
                "-r",
                str(source),
                "-o",
                str(output),
            ]
            subprocess.run(command, cwd=SCRIPTS, check=True, capture_output=True)
            page = output / "chapter" / "start.html"
            self.assertIn('src="../assets/chart.svg"', page.read_text())
            self.assertEqual((page.parent / "../assets/chart.svg").read_bytes(), image)
            self.assertTrue((output / "chapter" / "next.html").is_file())

    def test_nested_output_is_not_rescanned(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "docs"
            chapter = source / "chapter"
            output = source / "site"
            chapter.mkdir(parents=True)
            output.mkdir()
            (chapter / "start.md").write_text("# Start\n")
            (chapter / "next.md").write_text("# Next\n")
            (chapter / "chart.svg").write_text("<svg/>")
            (output / "output-only.md").write_text("# Existing output\n")
            cmd = [sys.executable, "-c", "from mdparser.cli import main; main()", "-r", str(source), "-o"]
            for _ in range(3):
                subprocess.run(cmd + [str(output)], cwd=SCRIPTS, check=True, capture_output=True)
                self.assertEqual(list(output.rglob("*.svg")), [output / "chapter/chart.svg"])
                self.assertFalse((output / "site").exists())
                self.assertTrue((output / "chapter/next.html").is_file())

    def test_recursive_in_place_conversion_keeps_sources(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary)
            (source / "a.md").write_text("# A\n")
            (source / "b.md").write_text("# B\n")
            (source / "chart.svg").write_text("<svg/>")
            cmd = [sys.executable, "-c", "from mdparser.cli import main; main()", "-r", str(source), "-o", str(source)]
            subprocess.run(cmd, cwd=SCRIPTS, check=True, capture_output=True)
            self.assertTrue((source / "a.html").is_file())
            self.assertTrue((source / "b.html").is_file())
            self.assertEqual((source / "chart.svg").read_text(), "<svg/>")

    def test_tar_gzip_attachment_is_copied(self):
        self.check_archive("sample.tar.gz")

    def test_uppercase_tar_gzip_attachment_is_copied(self):
        self.check_archive("sample.TAR.GZ")

    def test_tar_gzip_with_additional_filename_suffix_is_copied(self):
        self.check_archive("sample.v1.tar.gz")

    def test_non_whitelisted_compressed_attachments_are_not_copied(self):
        for name in ("sample.tar.bz2", "notes.txt.gz"):
            with self.subTest(name=name):
                self.check_archive(name, should_copy=False)

    def test_single_suffix_zip_attachment_remains_supported(self):
        self.check_archive("sample.zip")


if __name__ == "__main__":
    unittest.main()
