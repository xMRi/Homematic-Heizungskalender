"""Pfadregeln und echte Git-Differenzen ohne Compiler, Netzwerk oder Commits prüfen."""

import os
import subprocess
import tempfile
import unittest
from pathlib import Path

from scope import FULL, INSTALLERS, QT, scope, targets


class ScopeTest(unittest.TestCase):
    def test_pfade(self):
        cases = {
            "Addon/build.sh": {"addon"},
            "Addon/src/heizkalender/www/index.cgi": {"addon"},
            "Tests/Addon-Installation/test_installation.py": {"addon"},
            "docs/assets/logo.png": {"docs"},
            "mkdocs.yml": {"docs"},
            "CHANGELOG.md": {"docs"},
            "HeizkalenderInstallation/res/Readme.txt": {"docs"},
            "HeizkalenderInstallationQT/README.md": {"docs"},
            "HeizkalenderInstallation/Data.cpp": {"mfc"},
            "HeizkalenderInstallation/res/Create_HK-Skript 1.hsc": INSTALLERS,
            "Skripte/HK-Skript 3.hsc": INSTALLERS,
            "HeizkalenderInstallationQT/res/logo.png": QT,
            "HeizkalenderInstallationQT/app.rc": QT,
            "HeizkalenderInstallationQT/SetupQt.cmake": {"qt-windows"},
            "HeizkalenderInstallationQT/WindowsPng.cpp": {"qt-windows"},
            "HeizkalenderInstallationQT/Build-Linux.sh": {"qt-linux"},
            ".github/scripts/release.py": {"release"},
            ".github/scripts/test_release.py": {"release"},
            ".github/workflows/installer.yml": FULL,
            ".gitignore": set(),
        }
        for path, expected in cases.items():
            with self.subTest(path=path):
                self.assertEqual(targets(path), expected)

    def test_git_diff(self):
        def git(*args):
            return subprocess.check_output(["git", *args], text=True).strip()

        def tree():
            git("add", "-A")
            return git("write-tree")

        cwd = Path.cwd()
        with tempfile.TemporaryDirectory() as work:
            try:
                os.chdir(work)
                git("init", "-q")
                source = Path("HeizkalenderInstallation/Änderung 1.cpp")
                source.parent.mkdir()
                source.write_text("Test")
                start = tree()
                self.assertEqual(scope(start, start), set())
                target = Path("HeizkalenderInstallationQT/Build-Linux.sh")
                target.parent.mkdir()
                source.rename(target)
                moved = tree()
                self.assertEqual(scope(start, moved), {"mfc", "qt-linux"})
                target.unlink()
                Path("README.md").touch()
                Path("Addon").mkdir()
                Path("Addon/build.sh").touch()
                end = tree()
                self.assertEqual(scope(moved, end), {"qt-linux", "docs", "addon"})
                Path(".github/scripts").mkdir(parents=True)
                Path(".github/scripts/release.py").touch()
                Path("README.md").write_text("Doku")
                self.assertEqual(scope(end, tree()), {"docs", "release"})
                self.assertEqual(scope("", end), FULL)
                self.assertEqual(scope("0" * 40, end), FULL)
            finally:
                os.chdir(cwd)


if __name__ == "__main__":
    unittest.main()
