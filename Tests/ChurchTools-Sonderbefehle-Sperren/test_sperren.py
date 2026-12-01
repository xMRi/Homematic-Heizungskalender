"""Quelltextnachweise und getrennte Python-Modelle, kein HSC-Interpreter."""

from datetime import datetime
from pathlib import Path
import re
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = "Skripte/HK-Skript 1_ChurchTools.hsc"
INIT = "Skripte/HK-Init-Skript 1_ChurchTools.hsc"
# Unveränderliche Ausgangsbasis des Branches feat/frostschutz, upstream/main.
BASE = "f37fcab4e06f7205cd6a8ab49f6ebccbd12efeb5"
START = "    !// Sonderbefehl suchen\n"
END = "    !// Verhindern, dass doppelte Einträge erzeugt werden.\n"
GUARD = "    if(!sonderbefehleSperren){\n"
READ = '''boolean sonderbefehleSperren=false;
object objSonderbefehleSperren=dom.GetObject(vrp#"HK1-Sonderbefehle-Sperren");
if(objSonderbefehleSperren){
  sonderbefehleSperren=objSonderbefehleSperren.State();
}
'''


def source(path):
    return (ROOT / path).read_text(encoding="utf-8")


def baseline(path):
    return subprocess.check_output(
        ["git", "show", BASE + ":" + path], cwd=ROOT
    ).decode("utf-8")


def parser_lines(text):
    # Nur Einrückung und Leerzeilen ignorieren, niemals Abstände in Literalen.
    return [line.lstrip(" \t") for line in text.splitlines() if line.strip()]


def arrays(text):
    result = {}
    for field in ("nm", "be", "tp", "vl", "vu", "wr", "pr"):
        match = re.search(
            r'\bstring\s+' + field + r'\s*=\s*((?:"[^"\n]*"\s*#\s*)*"[^"\n]*")\s*;',
            text,
        )
        result[field] = "".join(re.findall(r'"([^"\n]*)"', match[1])).split(";")
    return result


class SourceTests(unittest.TestCase):
    def test_original_parser_only_wrapped(self):
        old, new = baseline(SCRIPT), source(SCRIPT)
        parser = old[old.index(START):old.index(END)]
        guarded = new.split(GUARD, 1)[1].split(END, 1)[0]
        lines = parser_lines(guarded)
        # Die letzte Programmzeile vor dem unveränderten Listenaufbau schließt
        # den Guard. Der gesamte übrige Körper muss dem Original entsprechen,
        # einschließlich aller inneren Blockgrenzen und Kommentare.
        self.assertEqual(lines[-1], "}")
        self.assertEqual(lines[:-1], parser_lines(parser))
        between = new.split('    string cap="0";\n', 1)[1].split(GUARD, 1)[0]
        self.assertTrue(all(line.strip().startswith("!//") for line in between.splitlines()))
        self.assertLess(new.index('    string cap="0";\n'), new.index(GUARD))
        self.assertEqual(new.count(GUARD), 1)
        # Listenaufbau und Logging ab dem bisherigen Marker vollständig gleich.
        self.assertEqual(new[new.index(END):], old[old.index(END):])

    def test_parser_comparison_detects_literal_mutation(self):
        old = baseline(SCRIPT)
        parser = old[old.index(START):old.index(END)]
        self.assertIn('cap = "-2";', parser)
        mutated = parser.replace('cap = "-2";', 'cap = "-1";', 1)
        self.assertNotEqual(parser_lines(parser), parser_lines(mutated))

    def test_optional_read_once_outside_booking_loop(self):
        text = source(SCRIPT)
        self.assertIn(READ, text)
        self.assertEqual(text.count('dom.GetObject(vrp#"HK1-Sonderbefehle-Sperren")'), 1)
        self.assertEqual(text.count("objSonderbefehleSperren.State()"), 1)
        self.assertEqual(text.count("boolean sonderbefehleSperren="), 1)
        self.assertEqual(text.count("object objSonderbefehleSperren="), 1)
        self.assertLess(text.index(READ), text.index("foreach(termin,termine)"))

    def test_init_parallel_arrays_and_old_entries(self):
        old, new = arrays(baseline(INIT)), arrays(source(INIT))
        expected = {
            "nm": "HK1-Sonderbefehle-Sperren",
            "be": "Sperrt die Auswertung von Kalender-Sonderbefehlen. Bei aktiver Sperre werden alle Termine als normale Buchungen behandelt.",
            "tp": "boolean", "vl": "1", "vu": "", "wr": "Erlaubt+Gesperrt", "pr": "1",
        }
        for field in expected:
            with self.subTest(field=field):
                self.assertEqual(len(old[field]), 6)
                self.assertEqual(len(new[field]), 7)
                self.assertEqual(new[field][:6], old[field])
                self.assertEqual(new[field][6], expected[field])

    def test_init_existing_objects_and_remaining_code_unchanged(self):
        marker = "!// Ab hier Standard Code zum erzeugen von Variablen\n"
        old, new = baseline(INIT), source(INIT)
        self.assertEqual(new[new.index(marker):], old[old.index(marker):])
        self.assertIn('object  svObj  = dom.GetObject(name);\n  if (!svObj){', new)

    def test_headers(self):
        for path in (SCRIPT, INIT):
            text = source(path)
            stand = re.search(r"^!// Stand:\s+(\d{2}\.\d{2}\.\d{4})$", text, re.MULTILINE)
            self.assertIsNotNone(stand)
            stand_date = datetime.strptime(stand[1], "%d.%m.%Y").date()
            entries = re.findall(r"^!// [A-Za-z]+:\s+(\d{4}-\d{2}-\d{2})\b", text, re.MULTILINE)
            dates = [datetime.strptime(entry, "%Y-%m-%d").date() for entry in entries]
            self.assertEqual(dates, sorted(dates, reverse=True))
            self.assertEqual(stand_date, dates[0])
            self.assertEqual(text.count("!// TT:  2026-12-01"), 1)


def legacy_model(description, ground="16.0"):
    """Nur Tokenentscheidungen modellieren, keine ReGa-Konvertierung nachbilden."""
    parts = description.split("#", 2)
    if len(parts) != 3:
        return "0"
    token = parts[1].upper()
    commands = {"EIN": "-2", "AUS": "-1", "RESET": "-3", "NORMAL": "-3",
                "GT": ground, "NH": "", "NS": ""}
    if token in commands:
        return commands[token]
    # Absichtlich kein Dezimalkomma-Fix: Replace im Original bleibt unverändert.
    match = re.match(r"^[+-]?(?:\d+(?:\.\d*)?|\.\d+)", token)
    value = float(match[0]) if match else 0
    return f"{value:.1f}" if 0 < value < 30 else "0"


def booking_model(description, variable=None):
    cap = "0" if variable is True else legacy_model(description)
    entry = f"1;Start;Ende;{cap};H;" if cap != "" else None
    return cap, entry


class ModelTests(unittest.TestCase):
    def test_all_commands_locked_are_normal_bookings(self):
        for token in ("EIN", "AUS", "RESET", "NORMAL", "GT", "NH", "NS", "21"):
            with self.subTest(token=token):
                self.assertEqual(booking_model(f"#{token}#", True), ("0", "1;Start;Ende;0;H;"))

    def test_false_and_missing_keep_legacy_commands(self):
        expected = {"EIN": "-2", "AUS": "-1", "RESET": "-3", "NORMAL": "-3",
                    "GT": "16.0", "NH": "", "NS": "", "21": "21.0"}
        for token, cap in expected.items():
            for variable in (False, None):
                with self.subTest(token=token, variable=variable):
                    actual, entry = booking_model(f"#{token}#", variable)
                    self.assertEqual(actual, cap)
                    self.assertEqual(entry is None, cap == "")
                    self.assertEqual(actual, legacy_model(f"#{token}#"))

    def test_lowercase_normal_invalid_and_unclosed(self):
        for variable in (False, None):
            self.assertEqual(booking_model("#ein#", variable)[0], "-2")
        self.assertEqual(booking_model("#ein#", True)[0], "0")
        for text in ("Normale Buchung", "#ungueltig#", "#31#", "#0#", "#-1#", "#EIN"):
            for variable in (True, False, None):
                with self.subTest(text=text, variable=variable):
                    self.assertEqual(booking_model(text, variable), ("0", "1;Start;Ende;0;H;"))


if __name__ == "__main__":
    unittest.main()
