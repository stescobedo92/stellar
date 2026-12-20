"""Local release checks. These tests require no remote access or credentials."""

import io
from pathlib import Path
import subprocess
import tarfile
import tempfile
import unittest

import packages


class PackagingTest(unittest.TestCase):
    def test_rejects_malformed_versions(self):
        for value in ("", "v1.2.3", "1.0", "01.0.0", "0.1.0\n", "1.0.0-alpha", "65536.0.0"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                packages.check_version(value)

    def test_rejects_bad_digests_and_duplicate_versions_before_writing(self):
        version = packages.read(packages.ROOT / packages.PORT / "vcpkg.json")["version"]
        for digest in ("", "f" * 127, "x" * 128, "0" * 128):
            with self.subTest(digest=digest), self.assertRaises(ValueError):
                packages.update_port(packages.ROOT, version, "a" * 40, digest)

    def test_archive_matches_checked_out_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            archive = Path(tmp) / "source.tar.gz"
            sha = packages.git("rev-parse", "HEAD")
            subprocess.run(["git", "-c", "core.autocrlf=false", "archive", "--format=tar.gz",
                            "--prefix=stellar/", "-o", archive, sha], cwd=packages.ROOT, check=True)
            packages.check_archive(archive, sha)
            with self.assertRaises(ValueError):
                packages.check_archive(archive, "0" * 40)
            with tarfile.open(archive, "w:gz") as output:
                item = tarfile.TarInfo("stellar/README.md")
                item.size = 1
                output.addfile(item, io.BytesIO(b"?"))
            with self.assertRaises(ValueError):
                packages.check_archive(archive, sha)

    def test_workflow_dependencies_and_credentials(self):
        for path in (packages.ROOT / ".github/workflows").glob("*.yml"):
            with self.subTest(workflow=path):
                text = path.read_text(encoding="utf-8")
                self.assertNotIn("x-access-token:", text)
                self.assertNotIn("|| true", text)
                self.assertNotIn("push --force", text)
                lines = text.splitlines()
                for index, line in enumerate(lines):
                    if "uses:" in line and "./" not in line:
                        self.assertRegex(line, r"@[a-f0-9]{40}(?:\s|$)")
                    if "uses: actions/checkout@" in line:
                        options = "\n".join(lines[index + 1:]).split("\n      - ", 1)[0]
                        self.assertIn("persist-credentials: false", options)


if __name__ == "__main__":
    unittest.main()
