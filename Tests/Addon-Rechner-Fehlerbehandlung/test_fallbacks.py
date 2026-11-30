"""Gezielte lokale Ausführung des echten CGI-Parameterblocks, ohne CCU-Zugriff."""

from pathlib import Path
import re
import shutil
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[2]
CGI = ROOT / "Addon/src/heizkalender/www/hkrechner.cgi"
PARAMETERS = (
    ("KV", "ccu_kv", "%g"),
    ("AT", "ccu_at", "%.1f"),
    ("KA", "ccu_ka", "%g"),
    ("GT", "ccu_grundtemp", "%.1f"),
    ("ATG", "ccu_atg", "%.1f"),
)


def parameter_block(source):
    start = source.index('    foreach line [split $raw "\\n"] {')
    end = source.index("\n}\n", start)
    return source[start:end]


def run_block(block, value):
    raw = "\n".join(f"{prefix}:{value}" for prefix, _, _ in PARAMETERS)
    # Hexadezimale Datenübergabe verhindert Tcl-Interpretation der Testwerte.
    script = f'set raw [binary format H* {raw.encode().hex()}]\n'
    script += "set fallback_executed 0\n"
    script += "\n".join(f'set {variable} "DEFAULT"' for _, variable, _ in PARAMETERS)
    script += "\n" + block + "\n"
    for _, variable, _ in PARAMETERS:
        script += f'binary scan ${variable} H* encoded\nputs "VALUE:$encoded"\n'
    script += 'puts "EXECUTED:$fallback_executed"\n'
    result = subprocess.run(
        [shutil.which("tclsh")], input=script, text=True, capture_output=True,
        cwd=ROOT, check=True,
    )
    if result.stderr:
        raise AssertionError(result.stderr)
    lines = result.stdout.splitlines()
    values = [bytes.fromhex(line[6:]).decode() for line in lines[:5]]
    if len(values) != 5 or lines[5:] != ["EXECUTED:0"]:
        raise AssertionError(result.stdout)
    return values


class FallbackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which("tclsh"):
            raise RuntimeError("tclsh fehlt, gezielte Prüfung nicht ausführbar")
        cls.block = parameter_block(CGI.read_text())

    def test_valid_numbers(self):
        for value, general, decimal in (
            ("12.25", "12.25", "12.2"),
            ("-3.75", "-3.75", "-3.8"),
            ("0", "0", "0.0"),
        ):
            with self.subTest(value=value):
                expected = [general if fmt == "%g" else decimal
                            for _, _, fmt in PARAMETERS]
                self.assertEqual(run_block(self.block, value), expected)

    def test_invalid_raw_text(self):
        for value in ("ungueltig", "", '< > " [set fallback_executed 1] $raw; {text}'):
            with self.subTest(value=value):
                self.assertEqual(run_block(self.block, value), [value] * 5)

    def test_old_second_catch_argument_is_rejected(self):
        # Rückmutation ausschließlich im Speicher, keine Änderung der CGI-Datei.
        old, count = re.subn(
            r'if \{\[catch (\{ set ccu_\w+ \[format [^\n]+? \})\]\} \{\n'
            r'\s+(set ccu_\w+ \[string range \$line \d+ end\])\n\s+\}',
            r'catch \1 { \2 }', self.block,
        )
        self.assertEqual(count, 5)
        self.assertEqual(run_block(old, "ungueltig"), ["DEFAULT"] * 5)
        self.assertNotEqual(run_block(old, "ungueltig"), ["ungueltig"] * 5)

    def test_unused_current_temperature_is_not_queried(self):
        source = CGI.read_text()
        self.assertNotIn("ccu_at_akt", source)
        self.assertNotIn("ATAKT:", source)
        self.assertNotIn('addonPrefix # "HK2-Aussentemperatur-Aktuell"', source)
        for name in ("HK2-Kurvenversatz", "HK2-Aussentemperatur",
                     "HK2-Kurvenanpassung", "HK2-Grundtemperatur", "HK2-A.Temp.Grenze"):
            self.assertIn(f'addonPrefix # "{name}"', source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
