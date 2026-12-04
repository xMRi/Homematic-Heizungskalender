"""Begrenzte Quelltextprüfungen, keine Ausführung von HomeMatic-Skripten."""

import hashlib
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
WEATHER = "HK-Außentemperatur-Open-Meteo.hsc"
INIT_COUNTS = {
    "HK-Init-Skript 1_ChurchTools.hsc": 7,
    "HK-Init-Skript 2+3.hsc": 14,
    "HK-Init-Variablen Logging.hsc": 11,
}
# Freigegebener Code nach den sieben Operatoränderungen und der optionalen
# ChurchTools-Sonderbefehlsperre. Kommentare und Header
# sind ausgenommen; Definitionen, Zugangswertvorrang und API-Befehle sind erfasst.
CODE_DIGESTS = {
    WEATHER: "429e893bbdf29d9df688d503d2f25a5c4af693d557132ed203d6337283030f36",
    "HK-Init-Skript 1_ChurchTools.hsc": "e32ef44b4ab3f5c9e2f1fbc06c9419ad54deda4f74ba6a73950fb8c90bd76e81",
    "HK-Init-Skript 2+3.hsc": "3566153dfffce7976fb894e812a35700e92d4e814d7cf1bdff56d764da1c2638",
    "HK-Init-Variablen Logging.hsc": "b92e3464cfb37088eeb00787f7f6a05a7dfe654460d5fba987abb52661c39d14",
}


def source(filename):
    return (ROOT / "Skripte" / filename).read_text(encoding="utf-8")


def code_only(text):
    # In diesen vier Quellen beginnen Kommentare mit !//. Die Zeichenfolge
    # kommt nicht in Stringliteralen vor. Inline-Kommentare ebenfalls entfernen.
    return "\n".join(
        line.split("!//", 1)[0].rstrip()
        for line in text.splitlines()
        if line.split("!//", 1)[0].strip()
    )


class CleanupTests(unittest.TestCase):
    def test_seven_string_concatenations(self):
        text = code_only(source(WEATHER))
        for name in ("HK-Log", "HK-Logging", "HK2-Aussentemperatur-Aktuell"):
            with self.subTest(variable=name):
                self.assertEqual(text.count('dom.GetObject(vrp#"' + name + '")'), 1)
        for filename in INIT_COUNTS:
            with self.subTest(file=filename):
                self.assertEqual(
                    code_only(source(filename)).count('string name=vrp#nm.StrValueByIndex(";",i);'),
                    1,
                )
        churchtools = code_only(source("HK-Init-Skript 1_ChurchTools.hsc"))
        self.assertEqual(churchtools.count("hkgListe = hkgListe#name;"), 1)
        self.assertNotIn("hkgListe+name", churchtools)
        for filename in CODE_DIGESTS:
            self.assertNotRegex(code_only(source(filename)), r"\bvrp\s*\+")

    def test_parallel_arrays(self):
        for filename, count in INIT_COUNTS.items():
            text = code_only(source(filename))
            for field in ("nm", "be", "tp", "vl", "vu", "wr", "pr"):
                with self.subTest(file=filename, field=field):
                    match = re.search(
                        r'\bstring\s+' + field + r'\s*=\s*((?:"[^"\n]*"\s*#\s*)*"[^"\n]*")\s*;',
                        text,
                    )
                    self.assertIsNotNone(match)
                    literals = re.findall(r'"([^"\n]*)"', match.group(1))
                    # Jede Literalzeile ist genau ein indexgleiches Feld. Nur
                    # Logging hat auch hinter dem letzten Feld einen Trenner.
                    self.assertEqual(len(literals), count)
                    for index, literal in enumerate(literals):
                        trailing = index < count - 1 or filename == "HK-Init-Variablen Logging.hsc"
                        self.assertEqual(literal.count(";"), int(trailing))
                        if trailing:
                            self.assertTrue(literal.endswith(";"))
                    values = "".join(literals).split(";")
                    if filename == "HK-Init-Variablen Logging.hsc":
                        self.assertEqual(values.pop(), "")
                    self.assertEqual(len(values), count)

    def test_approved_code_preserved(self):
        for filename, expected in CODE_DIGESTS.items():
            with self.subTest(file=filename):
                actual = hashlib.sha256(code_only(source(filename)).encode("utf-8")).hexdigest()
                self.assertEqual(actual, expected)


if __name__ == "__main__":
    unittest.main()
