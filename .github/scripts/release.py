"""Aus den drei Release-Builds und dem frisch gebauten Add-on zwei Pakete erstellen."""

import hashlib
import os
import re
import shutil
import subprocess
import tarfile
import zipfile
from datetime import date
from pathlib import Path


def git(*args):
    return subprocess.check_output(["git", *args], encoding="utf-8").strip()


def release_notes(tag, version):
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
    # Die erste Datumszeile kann den Titel und der Absatz darunter die Zusammenfassung liefern.
    title = f"Heizkalender {tag[1:]}"
    summary = "Die Änderungen an diesem Stand finden Sie in der folgenden Übersicht."
    first = heading.match(changes)
    if first:
        line, _, body = changes[first.end():].partition("\n")
        if line.strip() not in ("", "Release"):
            title = line.strip()
        paragraph, _, rest = body.strip().partition("\n\n")
        if paragraph and not paragraph.startswith(("#", "-", "*", ">")):
            summary = paragraph
            # Das Datum der übrigen Änderungen auch nach Übernahme der Zusammenfassung behalten.
            changes = rest
            if rest.strip() and not heading.match(rest.lstrip()):
                changes = first[0] + "\n\n" + rest.lstrip()
        else:
            changes = changes[:first.end()] + "\n" + body

    # Ein eigener Release-Text lässt den datierten Changelog kompakt.
    description = Path(".github/releases") / f"{tag}.md"
    if description.is_file():
        heading_line, _, body = description.read_text(encoding="utf-8").partition("\n")
        title = heading_line.removeprefix("# ").strip()
        summary, _, changes = body.strip().partition("\n\n")
        if not heading_line.startswith("# ") or not title or not summary or not changes:
            raise SystemExit(f"Titel, Zusammenfassung oder Beschreibung fehlt in {description}.")

    repo = "https://github.com/" + os.environ.get("GITHUB_REPOSITORY", "xMRi/Homematic-Heizungskalender")
    changes = changes.replace("](docs/", f"]({repo}/blob/{tag}/docs/")
    changes = re.sub(r"^## \[(\d{4}-\d{2}-\d{2})\][^\n]*", r"## Änderungen vom \1", changes, flags=re.MULTILINE)
    notes = f"""## Zusammenfassung

{summary}

## Installationspakete und Addon {version}

- **Windows x64** – `Heizkalender-MRi-{tag[1:]}.zip` enthält den MFC- und den Qt-Installer.
- **Linux x86_64** – `Heizkalender-MRi-Linux-{tag[1:]}.tar.gz` enthält das Qt-AppImage.
- **CCU-Addon** – `heizkalender-addon-{version}.tar.gz` ist in beiden Paketen enthalten und separat verfügbar.

{changes.strip()}

## Allgemeine Update-Hinweise

Sichern Sie vor dem Update die CCU-Konfiguration und notieren Sie individuelle Einstellungen. **Aktualisieren Sie alle eingesetzten Heizkalender-Skripte gemeinsam auf den Stand dieses Releases.** Hinweise zum manuellen Update und zum Umstieg von älteren Versionen finden Sie im [Handbuch](https://xmri.github.io/Homematic-Heizungskalender/heizkalender/updates/).

[Alle Änderungen seit {previous}]({repo}/compare/{previous}...{tag})

[Detailliertes Änderungsprotokoll]({repo}/blob/{tag}/CHANGELOG.md)
"""
    return title, notes


def check_addon(addon, version):
    """Die Nutzdateien, das SHA-256-Manifest und die Startrechte direkt im Archiv prüfen."""
    manifest = "heizkalender-addon.sha256"
    root = Path("Addon/src")
    expected = {"VERSION", "update_script"}
    for folder in ("rc.d", "heizkalender/www"):
        expected.update(p.relative_to(root).as_posix() for p in (root / folder).rglob("*")
                        if p.is_file() and p.name != ".DS_Store" and not p.name.startswith("._"))
    with tarfile.open(addon) as archive:
        files = [item.name for item in archive if not item.isdir()]
        if len(files) != len(expected) + 1 or set(files) != expected | {manifest}:
            raise SystemExit("Unerwartete oder fehlende Dateien im Add-on.")
        if archive.extractfile("VERSION").read().decode().strip() != version:
            raise SystemExit("Falsche Add-on-Version.")
        hashes = {}
        for line in archive.extractfile(manifest).read().decode().splitlines():
            match = re.fullmatch(r"([0-9a-f]{64}) [ *](.+)", line)
            if not match or match[2] in hashes:
                raise SystemExit("Fehlerhafte oder doppelte Zeile im SHA-256-Manifest.")
            hashes[match[2]] = match[1]
        if hashes.keys() != expected:
            raise SystemExit("Unvollständiges SHA-256-Manifest im Add-on.")
        for name in expected:
            item = archive.getmember(name)
            if not item.isfile() or item.uid or item.gid:
                raise SystemExit(f"Ungültiger Add-on-Eintrag: {name}")
            if name in ("update_script", "rc.d/heizkalender") or name.endswith(".cgi"):
                if item.mode & 0o777 != 0o755:
                    raise SystemExit(f"Ausführungsrechte im Add-on prüfen: {name}")
            data = archive.extractfile(item).read()
            if data != (root / name).read_bytes() or hashlib.sha256(data).hexdigest() != hashes[name]:
                raise SystemExit(f"Ungültiger Dateiinhalt im Add-on: {name}")
    print(f"Add-on {version}: {len(expected)} Dateien einschließlich Prüfsummen und Rechten geprüft.")


def package():
    # Bei Branches und Pull Requests den Paketbau ohne Release und ohne Tag prüfen.
    tagged = os.getenv("GITHUB_REF_TYPE") == "tag"
    stamp = date.today().isoformat()
    if tagged:
        stamp = date.fromisoformat(os.environ["GITHUB_REF_NAME"].removeprefix("v")).isoformat()
    out = Path("build/release")
    out.mkdir(parents=True, exist_ok=True)
    version = Path("Addon/src/VERSION").read_text().strip()
    addon = Path("Addon/build") / f"heizkalender-addon-{version}.tar.gz"
    check_addon(addon, version)
    addon = Path(shutil.copyfile(addon, out / addon.name))
    if tagged:
        title, notes = release_notes("v" + stamp, version)
        (out / "title.txt").write_text(title, encoding="utf-8")
        (out / "release.md").write_text(notes, encoding="utf-8")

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
        if archive.testzip() is not None or archive.read(addon.name) != addon.read_bytes():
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
        if archive.extractfile(addon.name).read() != addon.read_bytes():
            raise SystemExit("Abweichendes Add-on im Linux-Archiv.")
    print(f"{win} und {linux} mit je {len(scripts)} Skripten und Add-on {version}")


if __name__ == "__main__":
    package()
