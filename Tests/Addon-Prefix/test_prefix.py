"""Lokale CGI-/Query-Vertragsprüfung, kein ReGa-Interpreter oder CCU-Test."""
from pathlib import Path
import re
import json
from html import unescape
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
WWW = ROOT / "Addon/src/heizkalender/www"


class PrefixTests(unittest.TestCase):
    def render(self, page, prefix, bodies):
        (ROOT / "build").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / "build", prefix="addon-prefix-") as temp:
            fixture = Path(temp) / "fixture"
            fixture.write_text("\x1e".join(bodies))
            # Tcl liest sonst CRLF automatisch als LF und verdeckt den Parserfehler.
            harness = Path(temp) / "harness.tcl"
            harness.write_text((HERE / "harness.tcl").read_text().replace(
                'set f [open $fixture r]',
                'set f [open $fixture r]\nfconfigure $f -translation binary') +
                '\nif {[info exists hkk_src]} { puts "===HKK_SRC===$hkk_src" }\n')
            querylog = Path(temp) / "queries"
            result = subprocess.run(["tclsh", str(harness), str(WWW / page),
                                     str(fixture), str(querylog)], capture_output=True,
                                     cwd=temp, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, b"")
            query = querylog.read_text()
            self.assertNotIn(prefix, query) if prefix else None
            self.assertIn('addonPrefix = addonSelection.Value()', query)
            self.assertNotRegex(query, r'\.(State|Value)\([^)]')
            return result.stdout.decode(), query

    def test_pages(self):
        # Die aktuelle Query emittiert auch bei fehlender Auswahl leere Metadaten.
        for selection, newline in ((s, n) for s in (None, "", "Test-", 'A[.*]$&"{x}')
                                   for n in ("\n", "\r\n")):
            prefix = selection or ""
            metadata = f"===PREFIX==={prefix}{newline}"
            global_row = "" if selection is None else f"HK-Addon-Prefix\t{prefix}\tAuswahl\n"
            room = prefix + "HKG-Raum-Saal-HKG-Raum-Ende"
            value = "1;H;IP;20/12;60;0"
            with self.subTest(selection=selection, newline=repr(newline)):
                out, query = self.render("sysvars.cgi", prefix, [metadata +
                    global_row + f"{prefix}HK2-Aussentemperatur\t5\tWetter\n"
                    f"{prefix}HK2-VorzeitAus\t30\tZeit\n{prefix}HK1-CT-Token\tGEHEIM\tToken\n"
                    f"{prefix}HK1-R-Liste\t1=Ressource\tListe\n{room}\t{value}\tRaum\n"])
                self.assertIn("5.0 &deg;C", out)
                self.assertIn("30 min", out)
                self.assertNotIn("GEHEIM", out)
                if selection is None:
                    self.assertNotIn("#hk-addon-prefix", out)
                    self.assertNotIn("HK-Addon-Prefix", out)
                else:
                    self.assertIn("#hk-addon-prefix", out)
                self.assertIn("Ressource", out)
                self.assertIn(f"<td>{room}</td>", unescape(out))
                self.assertIn('name.StartsWith(addonPrefix # "HK2-")', query)
                index_body = (f"===PREFIX==={prefix}\n" +
                    f"{room};2026-11-25 08:00:00;2026-11-25 10:00:00;0;"
                    "2026-11-25 07:00:00;2026-11-25 10:00:00;-99;-88#"
                    f"\n===SL===\n5\n===AT===\n{room}\t{value}\n===TEMPS===\n"
                    f"{room}\tT\t17.5\n\n===ABRUF===\n")
                out, query = self.render("index.cgi", prefix, [index_body.replace("\n", newline)])
                self.assertIn("<td>Saal-HKG-Raum-Ende</td>", out)
                self.assertIn("60&nbsp;min", out)
                self.assertIn("25.11.2026 07:00", out)
                self.assertIn("25.11.2026 08:00", out)
                self.assertIn("17.5 &deg;C", out)
                self.assertIn('addonPrefix # "HK2-Schaltliste"', query)
                for sensor in ('ch.DPByHssDP("ACTUAL_TEMPERATURE")', 'ch.DPByHssDP("TEMPERATURE")',
                               'ch.DPByHssDP("HUMIDITY")', 'dpTemp.State()', 'dpHum.State()'):
                    self.assertIn(sensor, query)
                for unused in ("HK1-Schaltliste", "HK1-R-Liste", "HK2-HKG-Liste", "HK2-Schaltzeiten"):
                    self.assertNotIn(unused, query)
                out, query = self.render("hkkurve.cgi", prefix, [metadata + room + "\nZS:-45;-20;5;15\n"])
                options = re.findall(r'<option[^>]*>(.*?)</option>', out, re.S)
                self.assertIn("Saal-HKG-Raum-Ende", [unescape(o) for o in options])
                self.assertIn(f"===HKK_SRC==={prefix}HK-LogHeizkurvenkontrolle\n", out)
                self.assertNotIn("\r", out)
                out, query = self.render("hkrechner.cgi", prefix, ["AT:5\nGT:12\n", metadata +
                    f"{room}={value}\n===TEMPS===\n"])
                names = re.findall(r'"name":("(?:[^"\\]|\\.)*")', out)
                self.assertIn("Saal-HKG-Raum-Ende", [json.loads(n) for n in names])
                out, query = self.render("hkconfig.cgi", prefix, [metadata +
                    "KAL\tHK1-CT-Gemeindename\tGemeinde\n===KAL===\n"
                    "EINST\tHK2-VorzeitAus\t30\n===EINST===\n"
                    f"PROG\t{prefix}HK-Skript 2\t1\n===PROG===\nRAUM\t{room}\t{value}\n"
                    f"===RAUM===\nRLISTE\t1=Ressource\nHKGLISTE\t{room}\n===KALZUO===\n"])
                self.assertIn("Gemeinde", out)
                self.assertIn("<td>Saal-HKG-Raum-Ende</td>", out)
                self.assertIn('pname.StartsWith(addonPrefix # "Tool-")', query)

    def test_vorlaufrechner_bietet_nur_heizraeume_an(self):
        prefix = "A[.*]$"
        metadata = f"===PREFIX==={prefix}\n"
        rooms = (
            f"{prefix}HKG-Raum-Heizraum=0;H;IP;21/12;60;0;Thermostat\n"
            f"{prefix}HKG-Raum-HeizenUndSchalten=0;HS;SW;21/12;60;0;Sensor;Aktor\n"
            f"{prefix}HKG-Raum-Schaltraum=0;S;SW;21/12;60;0;Schaltvariable\n"
        )
        out, query = self.render("hkrechner.cgi", prefix, ["AT:5\nGT:12\n",
            metadata + rooms + "===TEMPS===\n"])
        names = re.findall(r'"name":("(?:[^"\\]|\\.)*")', out)
        self.assertCountEqual([json.loads(name) for name in names],
                              ["HeizenUndSchalten", "Heizraum"])
        self.assertLess(query.index('if ((modus != "H") && (modus != "HS"))'),
                        query.index('string sensor = val.StrValueByIndex(";", 6);'))

    def test_log_and_javascript_contract(self):
        text = (WWW / "hkkurve.cgi").read_text()
        self.assertIn('set hkk_src "${addon_prefix}HK-LogHeizkurvenkontrolle"', text)
        self.assertIn('grep -h -F --', text)
        self.assertNotIn('${addon_prefix}HK-Log_', text)
        self.assertIn('var label = r.name;', (WWW / "hkrechner.js").read_text())

    def test_index_literal_group_mapping_and_vorlauf(self):
        prefix = "A[.*]$"
        rooms = [prefix + "HKG-Raum-" + n for n in ("Saal", "Nebenraum", "Allein")]
        start, end = "2026-11-25 08:00:00", "2026-11-25 10:00:00"
        body = (f"===PREFIX==={prefix}\n" + "".join(
                r + f";{start if i < 2 else '2026-11-25 14:00:00'};"
                f"{end if i < 2 else '2026-11-25 15:00:00'};0;"
                f"2026-11-25 07:0{i}:00;{end if i < 2 else '2026-11-25 15:00:00'};-99;-88#"
                for i, r in enumerate(rooms))
                + "\n===SL===\n5\n===AT===\n"
                + "".join(r + "\t1;H;IP;20/12;60;0\n" for r in rooms)
                + "===TEMPS===\n" + "".join(r + f"\tT\t{17+i}\n" for i, r in enumerate(rooms))
                + "\n===ABRUF===\n")
        out, _ = self.render("index.cgi", prefix, [body])
        rows = re.findall(r'<tr[^>]*>(.*?)</tr>', out, re.S)
        for i, label in enumerate(("Saal", "Nebenraum", "Allein")):
            row = next(r for r in rows if f"<td>{label}</td>" in r)
            cells = re.findall(r'<td[^>]*>(.*?)</td>', row, re.S)
            self.assertIn(f"{17+i}.0", cells[2])
            self.assertEqual(unescape(cells[4]), f"{60-i if i < 2 else 418}\u00a0min")
            self.assertIn(f"07:0{i}", cells[5])
            expected, excluded = (("08:00", "14:00") if i < 2 else ("14:00", "08:00"))
            self.assertIn(expected, cells[6])
            self.assertNotIn(excluded, cells[6])

    def test_sysvars_prefixed_special_tables_and_links(self):
        prefix = "A[.*]$"
        room = prefix + "HKG-Raum-Saal"
        start, end = "2026-11-25 08:00:00", "2026-11-25 10:00:00"
        cases = [
            ("HK1-Schaltliste", f"1;{start};{end};20;H;", "<th>ID</th>", "#hk1-schaltliste"),
            ("HK2-Schaltliste", f"{room};{start};{end};0;{start};{end};5;18#", "<th>SDFlag</th>", "#hk2-schaltliste"),
            ("HK2-HKG-Liste", room, "<th>Raum-Systemvariable(n)</th>", "#hk2-hkg-liste"),
            ("HK2-Schaltzeiten", f"{room};61;{start};{start};{end};0", "<th>Vorlauf (min)</th>", "#hk2-schaltzeiten"),
            ("HK-RäumeHeizkurvenkontrolle", f"{room};3;18#", "<th>Ist-Temperatur (&deg;C)</th>", "#hk-raumeheizkurvenkontrolle"),
        ]
        for base, val, header, anchor in cases:
            with self.subTest(base=base):
                out, _ = self.render("sysvars.cgi", prefix, [f"===PREFIX==={prefix}\n"
                    f"HK-Addon-Prefix\t{prefix}\tAuswahl\n{prefix}{base}\t{val}\tSonderwert\n"
                    f"{prefix}HK1-CT-Token\tGEHEIM\tToken\n"])
                self.assertIn(header, out)
                self.assertIn(anchor, out)
                self.assertIn("#hk-addon-prefix", out)
                self.assertNotIn("GEHEIM", out)
                self.assertIn("hk-table-inline", out)

    def test_sysvars_sonderbefehle_sperren_link(self):
        url = ("https://xmri.github.io/Homematic-Heizungskalender/"
               "heizkalender/entwickler/#hk1-sonderbefehle-sperren")
        for prefix in ("", "Test-", "A[.*]$"):
            for value in ("0", "1"):
                with self.subTest(prefix=prefix, value=value):
                    name = prefix + "HK1-Sonderbefehle-Sperren"
                    out, _ = self.render("sysvars.cgi", prefix, [
                        f"===PREFIX==={prefix}\n{name}\t{value}\tSonderbefehle\n"])
                    rows = re.findall(r"<tr>(.*?)</tr>", out, re.S)
                    matching = [row for row in rows
                                if unescape(row).startswith(f"<td>{name} <a ")]
                    self.assertEqual(len(matching), 1)
                    self.assertIn(f'href="{url}"', matching[0])
                    self.assertIn(f"</td><td>{value}</td><td>Sonderbefehle</td>",
                                  matching[0])

    def test_parallel_namespace_predicates(self):
        # Wertet genau die StartsWith-Prädikate aus den echten Query-Quellen aus.
        # ReGa-Ausführung bleibt explizit außerhalb dieses lokalen Modells.
        for prefix in ("", "Test-", "A[.*]$"):
            for page, symbol, bases in (
                ("sysvars.cgi", "name", ["HK2-Kurve", "HKG-Raum-Saal"]),
                ("index.cgi", "name", ["HKG-Raum-Saal"]),
                ("hkkurve.cgi", "name", ["HKG-Raum-Saal"]),
                ("hkrechner.cgi", "name", ["HKG-Raum-Saal"]),
                ("hkconfig.cgi", "pname", ["HK-Skript 2", "Tool-Test"]),
            ):
                with self.subTest(prefix=prefix, page=page):
                    source = (WWW / page).read_text()
                    suffixes = re.findall(symbol + r'\.StartsWith\(addonPrefix # "([^"]+)"\)', source)
                    self.assertTrue(suffixes)
                    candidates = [p + b for p in ("", "Test-", "A[.*]$", "Fremd-") for b in bases]
                    selected = [n for n in candidates if any(n.startswith(prefix + s) for s in suffixes)]
                    self.assertEqual(selected, [prefix + b for b in bases])

    def test_parallel_log_sources(self):
        prefix = "A[.*]$"
        (ROOT / "build").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / "build", prefix="addon-prefix-log-") as temp:
            fixture = Path(temp) / "log"
            fixture.write_text("\n".join(
                f"2026-11-23 08:00:00\t{p}HK-LogHeizkurvenkontrolle\tSaal - Fehler: {label}"
                for p, label in (("", "UNPRAEFIGIERT"), ("Fremd-", "FREMD"), (prefix, "AUSGEWAEHLT"))))
            result = subprocess.run(["tclsh", str(ROOT / "Tests/Addon-Heizkurven-Raumtemperatur/harness.tcl"),
                str(WWW / "hkkurve.cgi"), str(fixture), "tage=1", prefix],
                cwd=temp, capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            self.assertIn("AUSGEWAEHLT", result.stdout)
            self.assertNotIn("UNPRAEFIGIERT", result.stdout)
            self.assertNotIn("FREMD", result.stdout)


if __name__ == "__main__":
    unittest.main()
