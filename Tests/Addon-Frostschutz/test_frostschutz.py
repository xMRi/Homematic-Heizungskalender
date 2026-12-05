"""Echte lokale CGI-Ausgaben mit ReGa-Fixtures, kein CCU-Laufzeittest."""
from html import unescape
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
class FrostschutzAddonTests(unittest.TestCase):
    def render(self, page, prefix, body):
        (ROOT / "build").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / "build", prefix="addon-frostschutz-") as temp:
            temp = Path(temp)
            fixture = temp / "fixture"
            # ReGa liefert ISO-8859-1, keine UTF-8-Bytes als Temperatur-/Alarmdaten.
            fixture.write_bytes(body.encode("iso-8859-1"))
            script = temp / "harness.tcl"
            text = (ROOT / "Tests/Addon-Prefix/harness.tcl").read_text()
            script.write_text(text.replace(
                "set f [open $fixture r]",
                "set f [open $fixture r]\nfconfigure $f -translation binary"))
            querylog = temp / "queries"
            result = subprocess.run(["tclsh", str(script),
                str(ROOT / "Addon/src/heizkalender/www" / page), str(fixture), str(querylog)],
                cwd=temp, capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, b"")
            if prefix:
                self.assertNotIn(prefix, querylog.read_text())
            return result.stdout.decode("utf-8")

    def test_flags_links_and_html_escaping(self):
        for prefix in ("", "X-", "A[.*]$"):
            for value in ("", "0", "1", "false", "true"):
                with self.subTest(prefix=prefix, value=value):
                    out = self.render("sysvars.cgi", prefix,
                        f"===PREFIX==={prefix}\n"
                        f"{prefix}HK2-Frostschutz-Aktiv\t{value}\tFreigabe\n"
                        f"{prefix}HK2-Alarm-Frostschutz\t{value}\tRaum <Saal> & Kälte\n")
                    for name in ("HK2-Frostschutz-Aktiv", "HK2-Alarm-Frostschutz"):
                        row = next(row for row in re.findall(r"<tr\b[^>]*>(.*?)</tr>", out, re.S)
                                   if prefix + name in row)
                        self.assertIn(f"</td><td>{value}</td>", row)
                    self.assertIn("#hk2-frostschutz-aktiv", out)
                    self.assertIn("#hk2-alarm-frostschutz", out)
                    self.assertIn("Raum &lt;Saal&gt; &amp; Kälte", out)
                    self.assertNotIn("Raum <Saal>", out)
                    self.assertNotIn("quittiert", out)
                    self.assertNotIn("FALSE (nicht gesetzt)", out)
                    self.assertNotIn("TRUE (Ein)", out)

    def test_schaltliste_control_labels(self):
        for control, expected in (("-4", "Schutzheizphase (-4)"),
                                  ("-4.0", "Schutzheizphase (-4)"),
                                  ("0", "Normal (0)"), ("-1", "AUS (-1)"),
                                  ("-2", "EIN (-2)"), ("-3", "RESET (-3)")):
            with self.subTest(control=control):
                row = ("X-HKG-Raum-Saal;2026-11-25 03:00:00;2026-11-25 04:00:00;"
                       f"{control};2026-11-25 03:00:00;2026-11-25 04:00:00;-4.0;4.9#")
                self.assertEqual(len(row.rstrip("#").split(";")), 8)
                out = self.render("sysvars.cgi", "X-",
                    f"===PREFIX===X-\nX-HK2-Schaltliste\t{row}\tSchaltliste\n")
                self.assertIn(expected, out)
                self.assertIn("#hk2-schaltliste", out)
        out = self.render("sysvars.cgi", "",
            "===PREFIX===\nHK2-Schaltliste\t"
            "HKG-Raum-Saal;2026-11-25 03:00:00;2026-11-25 04:00:00;-4.5;"
            "2026-11-25 03:00:00;2026-11-25 04:00:00;0.0;4.9#\tSchaltliste\n")
        self.assertNotIn("Schutzheizphase (-4)", out)

    def test_index_independent_room_phases(self):
        for prefix in ("", "X-"):
            with self.subTest(prefix=prefix):
                saal = prefix + "HKG-Raum-Saal"
                bistro = prefix + "HKG-Raum-Bistro"
                entries = (
                    f"{saal};2026-12-02 03:00:00;2026-12-02 04:00:00;-4;"
                    "2026-12-02 03:00:00;2026-12-02 04:00:00;0.0;4.9#"
                    f"{bistro};2026-12-02 03:30:00;2026-12-02 04:30:00;-4;"
                    "2026-12-02 03:30:00;2026-12-02 04:30:00;0.0;4.2#")
                out = self.render("index.cgi", prefix,
                    f"===PREFIX==={prefix}\n{entries}\n===SL===\n5\n===AT===\n"
                    f"{saal}\t1;HS;SW;20/12;60;0\n"
                    f"{bistro}\t1;HS;SW;20/12;60;0\n===TEMPS===\n"
                    f"{saal}\tT\t4.9\n{bistro}\tT\t4.2\n\n===ABRUF===\n")
                self.assertEqual(out.count("Frostschutz:"), 2)
                rows = re.findall(r"<tr\b[^>]*>(.*?)</tr>", out, re.S)
                for name, start, end, other_start in (
                        ("Saal", "03:00", "04:00", "03:30"),
                        ("Bistro", "03:30", "04:30", "03:00")):
                    row = next(row for row in rows if name in row)
                    cell = re.search(r'<td class="col-sl-termin">(.*?)</td>', row, re.S)[1]
                    self.assertIn("Frostschutz:", cell)
                    self.assertIn(start, cell)
                    self.assertIn(end, cell)
                    self.assertNotIn(other_start, cell)

    def test_index_single_and_mixed_phases(self):
        for prefix in ("", "X-", "A[.*]$"):
            room = prefix + "HKG-Raum-Saal"
            frost = (f"{room};2026-11-25 03:00:00;2026-11-25 04:00:00;-4;"
                     "2026-11-25 03:00:00;2026-11-25 04:00:00;0.0;4.9#")
            normal = (f"{room};2026-11-25 08:00:00;2026-11-25 10:00:00;0;"
                      "2026-11-25 07:00:00;2026-11-25 10:00:00;0.0;4.9#")
            for entries in (frost, frost + normal, normal):
                with self.subTest(prefix=prefix, entries=entries):
                    out = self.render("index.cgi", prefix,
                        f"===PREFIX==={prefix}\n{entries}\n===SL===\n5\n===AT===\n"
                        f"{room}\t1;HS;SW;20/12;60;0\n===TEMPS===\n"
                        f"{room}\tT\t4.9\n\n===ABRUF===\n")
                    self.assertEqual(out.count("Frostschutz:"), int(entries != normal))
                    self.assertIn("25.11.2026", out)
                    if entries == frost + normal:
                        self.assertIn('<details class="hk-termin-details" open>', out)
                        self.assertLess(out.index("03:00"), out.index("08:00"))
                    if entries == normal:
                        self.assertIn("60&nbsp;min", out)
                    cells = re.findall(r'<td class="col-sl-termin">(.*?)</td>', out, re.S)
                    self.assertEqual(len(cells), 1)
                    self.assertNotIn("&lt;strong&gt;", cells[0])
                    self.assertIn("Saal", unescape(out))


if __name__ == "__main__":
    unittest.main()
