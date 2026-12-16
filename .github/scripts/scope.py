"""Build-Auswahl für Pushes und Pull Requests, ohne externe Python-Pakete."""

import os
import subprocess
from pathlib import PurePosixPath

QT = {"qt-windows", "qt-linux"}
INSTALLERS = QT | {"mfc"}
FULL = INSTALLERS | {"addon", "release", "docs"}


def targets(path):
    name = PurePosixPath(path)
    if path in {".github/workflows/installer.yml", ".github/scripts/scope.py"}:
        return FULL
    if path in {".github/scripts/release.py", ".github/scripts/test_release.py", "LICENSE"}:
        return {"release"}
    if path.startswith("Addon/src/") or path == "Addon/build.sh":
        return {"addon"}
    if (path.startswith("docs/") or path in {"mkdocs.yml", ".github/workflows/mkdocs.yml"}
            or name.suffix.lower() in {".md", ".rst"} or name.stem.lower() == "readme"):
        return {"docs"}
    if path.startswith("Tests/Addon-") or path == "Tests/HS-Frostschutz/hsc_mock.py":
        return {"addon"}
    if name.parent == PurePosixPath("Skripte") and name.suffix == ".hsc":
        return INSTALLERS
    if path.startswith("HeizkalenderInstallation/"):
        # SyncResources.ps1 übernimmt diese Vorlagen, Bilder und Startwerte auch für Qt.
        if path.startswith("HeizkalenderInstallation/res/") and (
                name.match("Create_*.hsc") or name.name in {
                    "HeizkalenderInstallation.ico", "logo.png", "SYSVARS-InitValues.txt"}):
            return INSTALLERS
        return {"mfc"}
    if path.startswith("HeizkalenderInstallationQT/"):
        if name.name in {"Build-Linux.sh", "HeizkalenderInstallationQT.desktop"}:
            return {"qt-linux"}
        if (path.startswith("HeizkalenderInstallationQT/static/")
                or name.suffix in {".cmd", ".slnx", ".vcxproj", ".filters"}
                or name.name in {"SetupQt.cmake", "vcpkg.json", "CMakePresets.json",
                                 "WindowsPng.cpp", "WindowsPng.json"}):
            return {"qt-windows"}
        # Auch Linux liest die Versionsnummer aus app.rc.
        return QT
    return set()


def scope(before, head, base=""):
    try:
        if base:
            before = subprocess.check_output(["git", "merge-base", base, head], text=True).strip()
        if not before or before == "0" * 40:
            return FULL
        # Umbenennungen als Löschung und Neuanlage behandeln, auch über Projektgrenzen.
        paths = subprocess.check_output(["git", "diff", "--name-only", "--no-renames",
                                         "-z", before, head, "--"])
    except subprocess.CalledProcessError:
        print("::warning::Git-Vergleich nicht möglich, alle Prüfungen ausführen.")
        return FULL
    result = set()
    for path in os.fsdecode(paths).split("\0"):
        if path:
            result.update(targets(path))
    return result


if __name__ == "__main__":
    selected = scope(os.getenv("BEFORE"), os.environ["HEAD_SHA"], os.getenv("BASE_SHA"))
    with open(os.environ["GITHUB_OUTPUT"], "a") as output:
        for job in sorted(FULL):
            print(f"{job}={str(job in selected).lower()}", file=output)
    print("Ausgewählte Prüfungen:", ", ".join(sorted(selected)) or "keine")
