"""Aus den drei Release-Builds und dem frisch gebauten Add-on zwei Pakete erstellen."""

import os
import re
import subprocess
import tarfile
import zipfile
from datetime import date
from pathlib import Path


def git(*args):
    return subprocess.check_output(["git", *args], encoding="utf-8").strip()


def release_notes():
    # Der Tag kann später als der letzte Eintrag gesetzt werden. Auch das Verschieben
    # der Überschrift [Veröffentlicht] darf die neuen Einträge nicht abschneiden.
    previous = git("describe", "--tags", "--abbrev=0", "--match", "v????-??-??", "HEAD^")
    heading = re.compile(r"^## \[(\d{4}-\d{2}-\d{2})\]", re.MULTILINE)
    old_dates = set(heading.findall(git("show", previous + ":CHANGELOG.md")))
    current = Path("CHANGELOG.md").read_text(encoding="utf-8")
    changes = current.split("## [Unveröffentlicht]", 1)[1]
    for entry in heading.finditer(changes):
        if entry[1] in old_dates:
            changes = changes[:entry.start()]
            break
    changes = changes.replace("## [Veröffentlicht]", "").strip()
    if not changes:
        raise SystemExit(f"Kein neuer Changelog-Eintrag seit {previous}.")
    print(f"Änderungen seit {previous}: {heading.findall(changes)}")
    return changes + "\n"


def package():
    # Bei Branches und Pull Requests den Paketbau ohne Release und ohne Tag prüfen.
    tagged = os.getenv("GITHUB_REF_TYPE") == "tag"
    stamp = date.today().isoformat()
    if tagged:
        stamp = date.fromisoformat(os.environ["GITHUB_REF_NAME"].removeprefix("v")).isoformat()
    out = Path("build/release")
    out.mkdir(parents=True, exist_ok=True)
    if tagged:
        (out / "release.md").write_text(release_notes(), encoding="utf-8")

    version = Path("Addon/src/VERSION").read_text().strip()
    addon = Path("Addon/build") / f"heizkalender-addon-{version}.tar.gz"
    with tarfile.open(addon) as archive:
        if archive.extractfile("VERSION").read().decode().strip() != version:
            raise SystemExit("Falsche Add-on-Version.")

    # Keine alten EXE- oder Add-on-Dateien aus Skripte übernehmen.
    scripts = sorted(Path("Skripte").glob("*.hsc"))
    common = [*scripts, Path("Skripte/Readme.md"), Path("LICENSE"), addon]
    windows = [Path("build/mfc/HeizkalenderInstallation.exe"),
               Path("build/qt/HeizkalenderInstallationQT.exe")]
    if not scripts or any(not item.stat().st_size for item in common + windows):
        raise SystemExit("Leere oder fehlende Paketdateien.")

    win = out / f"Heizkalender-MRi-{stamp}.zip"
    with zipfile.ZipFile(win, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for item in common + windows:
            archive.write(item, item.name)
    with zipfile.ZipFile(win) as archive:
        if archive.testzip() is not None:
            raise SystemExit("Fehler im Windows-Archiv.")

    linux = out / f"Heizkalender-MRi-Linux-{stamp}.tar.gz"
    image = "HeizkalenderInstallationQT-x86_64.AppImage"
    with tarfile.open("build/linux/HeizkalenderInstallationQT-Linux-x86_64.tar.gz") as source:
        info = source.getmember(image)
        if not info.isfile() or not info.size or not info.mode & 0o111:
            raise SystemExit("AppImage fehlt oder ist nicht ausführbar.")
        with tarfile.open(linux, "w:gz") as archive:
            archive.addfile(info, source.extractfile(info))
            for item in common:
                archive.add(item, item.name)
    with tarfile.open(linux) as archive:
        if set(archive.getnames()) != {image, *(item.name for item in common)}:
            raise SystemExit("Unvollständiges Linux-Archiv.")
    print(f"{win} und {linux} mit je {len(scripts)} Skripten und Add-on {version}")


if __name__ == "__main__":
    package()
