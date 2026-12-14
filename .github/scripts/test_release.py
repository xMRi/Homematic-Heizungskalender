"""Paketierung ohne Compiler mit Testdateien und dem echten Add-on prüfen."""

import os
import shutil
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

import release


class ReleaseTest(unittest.TestCase):
    def test_pakete_und_changelog(self):
        root = Path.cwd()
        with tempfile.TemporaryDirectory() as work:
            try:
                os.chdir(work)
                self.pruefe_pakete(root)
            finally:
                os.chdir(root)

    def pruefe_pakete(self, root):
        version = (root / "Addon/src/VERSION").read_text().strip()
        addon = Path(f"Addon/build/heizkalender-addon-{version}.tar.gz")
        shutil.copytree(root / "Addon/src", "Addon/src")
        addon.parent.mkdir()
        shutil.copyfile(root / addon, addon)
        shutil.copyfile(root / "LICENSE", "LICENSE")
        shutil.copytree(root / "Skripte", "Skripte", ignore=shutil.ignore_patterns("*.exe", "*.tar.gz"))

        windows = ["HeizkalenderInstallation.exe", "HeizkalenderInstallationQT.exe"]
        for folder, name in zip(("mfc", "qt"), windows):
            target = Path("build", folder, name)
            target.parent.mkdir(parents=True)
            target.write_bytes(name.encode())
        image = Path("HeizkalenderInstallationQT-x86_64.AppImage")
        image.write_bytes(b"Test")
        Path("build/linux").mkdir()
        with tarfile.open("build/linux/HeizkalenderInstallationQT-Linux-x86_64.tar.gz", "w:gz") as archive:
            archive.add(image, filter=self.ausfuehrbar)

        # Feste Daten machen den Test unabhängig von Tags und früheren Releases.
        old = "## [2026-12-10]\nAlter Eintrag"
        Path("CHANGELOG.md").write_text(
            "## [Unveröffentlicht]\n\n## [2026-12-14] Testtitel\n\nKurzfassung\n\nDetails\n\n" + old,
            encoding="utf-8")
        with patch.dict(os.environ, GITHUB_REF_TYPE="tag", GITHUB_REF_NAME="v2026-12-14"), \
                patch.object(release, "git", side_effect=["v2026-12-10", old]):
            release.package()

        out = Path("build/release")
        self.assertEqual((out / "title.txt").read_text(encoding="utf-8").strip(), "Testtitel")
        notes = (out / "release.md").read_text(encoding="utf-8")
        self.assertIn("Kurzfassung", notes)
        self.assertIn("## Änderungen vom 2026-12-14", notes)
        self.assertIn("Details", notes)
        self.assertNotIn("Alter Eintrag", notes)
        common = {addon.name, "Readme.md", "LICENSE", *(p.name for p in Path("Skripte").glob("*.hsc"))}
        with zipfile.ZipFile(out / "Heizkalender-MRi-2026-12-14.zip") as archive:
            self.assertEqual(set(archive.namelist()), common | set(windows))
        with tarfile.open(out / "Heizkalender-MRi-Linux-2026-12-14.tar.gz") as archive:
            self.assertEqual(set(archive.getnames()), common | {image.name})

        description = Path(".github/releases/v2026-12-14.md")
        description.parent.mkdir(parents=True)
        description.write_text("# Pre-Release: Installer\n\nKurzfassung\n\nSkript 3 aktivieren.", encoding="utf-8")
        with patch.object(release, "git", side_effect=["v2026-12-10", old]):
            title, notes = release.release_notes("v2026-12-14", version)
        self.assertEqual(title, "Pre-Release: Installer")
        self.assertIn("Skript 3 aktivieren.", notes)
        self.assertIn("Heizkalender-MRi-2026-12-14.zip", notes)
        self.assertIn("CHANGELOG.md", notes)

    @staticmethod
    def ausfuehrbar(info):
        info.mode = 0o755
        return info


if __name__ == "__main__":
    unittest.main()
