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


if __name__ == "__main__":
    unittest.main(verbosity=2)
