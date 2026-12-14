"""Gezielte Prüfung der echten HKG-Listenformatierung mit lokalem Tcl, ohne CCU."""

from pathlib import Path
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "Addon/src/heizkalender/www/sysvars.cgi").read_text()


def procedure(name):
    start = SOURCE.index(f"proc {name} ")
    return SOURCE[start:SOURCE.index("\n}", start) + 2]


def render(value):
    script = procedure("htmlquote") + "\n" + procedure("render_hkgliste")
    script += f"\nputs [render_hkgliste [binary format H* {{{value.encode().hex()}}}]]\n"
    result = subprocess.run(
        ["tclsh"], input=script, capture_output=True, text=True,
        cwd=ROOT, check=True,
    )
    if result.stderr:
        raise AssertionError(result.stderr)
    return result.stdout.strip()


class EmptyHkgEntriesTests(unittest.TestCase):
    def test_empty_positions_and_order(self):
        for value in (";RaumA;;;;;RaumB", "RaumA;", ";;", "RaumA;RaumB"):
            with self.subTest(value=value):
                rows = "".join(
                    f"  <tr><td>{entry or '(keine Raumzuordnung)'}</td></tr>\n"
                    for entry in value.split(";")
                )
                self.assertEqual(
                    render(value),
                    '<table class="hk-table hk-table-inline">\n'
                    '  <tr><th>Raum-Systemvariable(n)</th></tr>\n'
                    + rows + '</table>',
                )

    def test_empty_value(self):
        self.assertEqual(render(""), "<em>(leer)</em>")

    def test_html_escaping(self):
        self.assertIn("<td>&lt;Raum&gt;&amp;</td>", render(";<Raum>&"))


class RoomTargetColumnsTests(unittest.TestCase):
    def test_mode_specific_columns_in_both_pages(self):
        cases = (
            ("S", ["HK3-Weg-und-Gartenbeleuchtung"], "", "HK3-Weg-und-Gartenbeleuchtung"),
            ("S", ["Aktor1", "Aktor2"], "", "Aktor1;Aktor2"),
            ("S", [], "", ""),
            ("H", ["Thermostat"], "Thermostat", ""),
            ("HS", ["Sensor", "Aktor1", "Aktor2"], "Sensor", "Aktor1;Aktor2"),
            ("HS", ["", "Aktor"], "", "Aktor"),
        )
        for page, fieldname, end_marker in (
            ("sysvars.cgi", "fields", "\n        # Wohlfühltemp"),
            ("hkconfig.cgi", "felder", "\n    set slashpos"),
        ):
            source = (ROOT / "Addon/src/heizkalender/www" / page).read_text()
            start = source.index("set thermostat ")
            block = source[start:source.index(end_marker, start)]
            for mode, targets, thermostat, actuators in cases:
                with self.subTest(page=page, mode=mode, targets=targets):
                    value = ";".join(["0", mode, "0", "0", "30", "-30"] + targets)
                    script = f'set {fieldname} [split "{value}" ";"]\nset modus "{mode}"\n'
                    script += block + '\nputs "$thermostat|$schaltaktor"\n'
                    result = subprocess.run(
                        ["tclsh"], input=script, capture_output=True, text=True,
                        cwd=ROOT, check=True,
                    )
                    self.assertEqual(result.stderr, "")
                    self.assertEqual(result.stdout.strip(), f"{thermostat}|{actuators}")


if __name__ == "__main__":
    unittest.main(verbosity=2)
