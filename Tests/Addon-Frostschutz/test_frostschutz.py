"""Echte lokale CGI-Ausgaben mit ReGa-Fixtures, kein CCU-Laufzeittest."""
from datetime import date
from html import unescape
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
WWW = ROOT / "Addon/src/heizkalender/www"
PREFIXES = ("", "X-", "A[.*]$", 'Q"<&>-')
LOG_HARNESS = r"""
# Lokale Dateiumleitung: /media/usb0 und /var/log/messages zeigen ins Testverzeichnis.
set cgi [lindex $argv 0]
set dir [lindex $argv 1]
set env(QUERY_STRING) [lindex $argv 2]
clock format [clock seconds]
set map [list /media/usb0 $dir/usb /var/log/messages $dir/messages]
rename load real_load
proc load {args} {}
proc rega_script {q} { return "STDOUT \{HKALERTS_V1\nHKALERTS_END\n\} result \{\}" }
foreach cmd {file open glob} {
    rename $cmd real_$cmd
    proc $cmd {args} "global map; set a {}; foreach x \$args {lappend a \[string map \$map \$x\]}; return \[uplevel 1 \[linsert \$a 0 real_$cmd\]\]"
}
source $cgi
"""


def room_row(name, value):
    return next(row for row in re.findall(r"<tr\b[^>]*>(.*?)</tr>", value, re.S) if name in row)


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
            result = subprocess.run(["tclsh", str(script), str(WWW / page), str(fixture), str(querylog)],
                cwd=temp, capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, b"")
            self.query = querylog.read_text()
            if prefix:
                self.assertNotIn(prefix, self.query)
            return result.stdout.decode("utf-8")

    def render_log(self, page, query, usb_files=None, messages=None):
        (ROOT / "build").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / "build", prefix="addon-frostschutz-log-") as temp:
            temp = Path(temp)
            (temp / "usb").mkdir()
            for name, text in (usb_files or {}).items():
                (temp / "usb" / name).write_text(text, encoding="iso-8859-1")
            if messages is not None:
                (temp / "messages").write_text(messages, encoding="iso-8859-1")
            (temp / "harness.tcl").write_text(LOG_HARNESS)
            result = subprocess.run(["tclsh", str(temp / "harness.tcl"), str(WWW / page), str(temp), query],
                cwd=temp, capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, b"")
            return result.stdout.decode("utf-8")

    @staticmethod
    def index_body(prefix, rooms, requests, entries="", temps=""):
        """rooms: Namen ohne Präfix und ohne HKG-Raum-; requests: vollständiger Listentext."""
        lines = "".join(f"{prefix}HKG-Raum-{r}\t{s};HS;SW;20/12;60;0\n" for r, s in rooms)
        frost = "" if requests is None else f"\n===FROST===\n{requests}"
        return (f"===PREFIX==={prefix}\n{entries}\n===SL===\n5\n===AT===\n{lines}"
                f"===TEMPS===\n{temps}\n===ABRUF==={frost}")

    def request_cells(self, out):
        return {m[0]: m[1] for m in (
            (re.sub("<.*?>", "", re.findall(r"<td[^>]*>(.*?)</td>", row, re.S)[1]),
             re.search(r'<td class="col-sl-termin">(.*?)</td>', row, re.S)[1])
            for row in re.findall(r"<tr\b[^>]*>(.*?)</tr>", out, re.S) if "<td" in row and "col-sl-termin" in row)}

    # ---------------------------------------------------------------- Systemvariablen
    def test_hk4_group_links_and_values(self):
        names = ("HK4-Frostschutz", "HK-Alarm-Frostschutz", "HK4-Log", "HK4-Logging")
        anchors = ("#hk4-frostschutz", "#hk-alarm-frostschutz", "#hk4-log", "#hk4-logging")
        for prefix in PREFIXES:
            with self.subTest(prefix=prefix):
                body = (f"===PREFIX==={prefix}\n"
                        f"{prefix}HK3-Log\t\tx\n"
                        f"{prefix}HK4-Frostschutz\t{prefix}HKG-Raum-Saal;{prefix}HKG-Raum-<B>&;\tListe\n"
                        f"{prefix}HK-Alarm-Frostschutz\tfalse\tRaum <Saal> & Kälte\n"
                        f"{prefix}HK4-Log\t\tLog\n{prefix}HK4-Logging\ttrue\tLogging\n"
                        f"{prefix}HK2-Log\t\tLog2\n")
                out = self.render("sysvars.cgi", prefix, body)
                self.assertIn("Frostschutz (HK4-*)", out)
                self.assertLess(out.index("Schalten (HK3-*)"), out.index("Frostschutz (HK4-*)"))
                self.assertLess(out.index("Frostschutz (HK4-*)"), out.index("R&auml;ume (HKG-Raum-*)"))
                for name, anchor in zip(names, anchors):
                    row = room_row(prefix.replace("&", "&amp;").replace("<", "&lt;")
                                   .replace(">", "&gt;").replace('"', "&quot;") + name, out)
                    self.assertIn(f'#{anchor[1:]}" target="_blank"', row)
                self.assertEqual(out.count("#hk4-"), 3)
                self.assertEqual(out.count("#hk-alarm-frostschutz"), 1)
                self.assertIn("Raum &lt;Saal&gt; &amp; Kälte", out)
                self.assertNotIn("Raum <Saal>", out)
                self.assertIn("<td>false</td>", out)
                self.assertIn("<td>true</td>", out)
                self.assertNotIn("quittiert", out)
                # Liste: unveränderte Namen, HTML-maskiert, leerer Eintrag übersprungen.
                self.assertIn("<th>Angeforderte Raum-Systemvariable(n)</th>", out)
                self.assertIn("HKG-Raum-&lt;B&gt;&amp;</td>", out)
                self.assertNotIn("keine Raumzuordnung", out)
                self.assertIn('addonPrefix # "HK4-"', self.query)
                self.assertNotIn("hk2-frostschutz", out)
                self.assertNotIn("hk2-alarm-frostschutz", out)

    def test_hk4_list_empty_and_no_group(self):
        out = self.render("sysvars.cgi", "", "===PREFIX===\nHK4-Frostschutz\t\tListe\n")
        self.assertIn("<em>(leer)</em>", out)
        out = self.render("sysvars.cgi", "", "===PREFIX===\nHK4-Frostschutz\t;;\tListe\n")
        self.assertIn("<em>(leer)</em>", out)
        out = self.render("sysvars.cgi", "", "===PREFIX===\nHK2-Log\t\tx\n")
        self.assertNotIn("HK4-*", out)

    def test_hk2_frost_names_have_no_alias(self):
        out = self.render("sysvars.cgi", "", "===PREFIX===\nHK2-Frostschutz-Aktiv\t1\tAlt\n"
                          "HK2-Alarm-Frostschutz\t1\tAlt\n")
        self.assertNotIn("hk2-frostschutz-aktiv", out)
        self.assertNotIn("hk2-alarm-frostschutz", out)
        self.assertNotIn("hk4-", out)

    def test_schaltliste_has_no_frost_phase_label(self):
        for control in ("-4", "-4.0", "0", "-1", "-2", "-3"):
            row = ("X-HKG-Raum-Saal;2026-11-25 03:00:00;2026-11-25 04:00:00;"
                   f"{control};2026-11-25 03:00:00;2026-11-25 04:00:00;-4.0;4.9#")
            out = self.render("sysvars.cgi", "X-", f"===PREFIX===X-\nX-HK2-Schaltliste\t{row}\tSchaltliste\n")
            self.assertNotIn("Schutzheizphase", out)
        out = self.render("sysvars.cgi", "", "===PREFIX===\nHK2-Schaltliste\t"
                          "HKG-Raum-S;2026-11-25 03:00:00;2026-11-25 04:00:00;0;"
                          "2026-11-25 03:00:00;2026-11-25 04:00:00;0.0;4.9#\tx\n")
        self.assertIn("Normal (0)", out)

    def test_namespace_predicates_include_exact_hk4_only(self):
        for page, symbol in (("sysvars.cgi", "name"), ("hkalerts-data.tcl", "alertName")):
            source = (WWW / page).read_text()
            suffixes = re.findall(symbol + r'\.StartsWith\(addonPrefix # "([^"]+)"\)', source)
            self.assertIn("HK4-", suffixes)
            for prefix in ("", "Test-", "A[.*]$"):
                bases = ["HK4-Frostschutz", "HK4-Log", "HK5-X", "HKX4-Log"]
                candidates = [p + b for p in ("", "Test-", "A[.*]$", "Fremd-") for b in bases]
                selected = [n for n in candidates if any(n.startswith(prefix + s) for s in suffixes)]
                self.assertEqual(selected, [prefix + "HK4-Frostschutz", prefix + "HK4-Log"])

    # ---------------------------------------------------------------- Alarmtitel
    def test_hk4_alarm_title_and_old_name(self):
        out = subprocess.run(["tclsh"], input=(
            f"source {WWW}/hkalerts.tcl\n"
            "puts [hk_alerts_html [list {HK-Alarm-Frostschutz {Raum <Saal> & Kaelte}} "
            "{HK2-Alarm-Frostschutz x} {HK4-Fremd<>&\"\" y}]]\n"),
            text=True, capture_output=True, timeout=10, cwd=ROOT)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertEqual(out.stderr, "")
        self.assertIn('aria-label="Alarm Frostschutz"', out.stdout)
        self.assertEqual(out.stdout.count("Alarm Frostschutz"), 2)  # aria-label + Titel
        self.assertIn("HK2-Alarm-Frostschutz", out.stdout)  # kein Alias
        self.assertIn("HK4-Fremd&lt;&gt;&amp;&quot;&quot;", out.stdout)
        self.assertIn("Raum &lt;Saal&gt; &amp; Kaelte", out.stdout)

    # ---------------------------------------------------------------- Raumübersicht
    def test_index_without_or_empty_list(self):
        for prefix in PREFIXES:
            for requests in (None, "", " ; ;", ";"):
                with self.subTest(prefix=prefix, requests=requests):
                    out = self.render("index.cgi", prefix, self.index_body(
                        prefix, [("Saal", 1)], requests, temps=f"{prefix}HKG-Raum-Saal\tT\t4.9\n"))
                    self.assertNotIn("Frostschutz", out)
                    self.assertIn("Saal", out)
                    self.assertIn('addonPrefix # "HK4-Frostschutz"', self.query)

    def test_index_cold_room_without_calendar(self):
        for prefix in PREFIXES:
            for status, label in ((0, "Aus"), (1, "Ein"), (2, "Dauer-Aus"), (3, "Dauer-Ein")):
                with self.subTest(prefix=prefix, status=status):
                    out = self.render("index.cgi", prefix, self.index_body(
                        prefix, [("Saal", status), ("Bistro", status)],
                        f"{prefix}HKG-Raum-Saal;"))
                    cells = self.request_cells(out)
                    self.assertEqual(out.count('class="hk-frost-mark"'), 1)
                    self.assertTrue(cells["Saal"].startswith('<div class="hk-frost-request"><span class="hk-frost-mark" role="img" aria-label="Frostschutz angefordert"'))
                    self.assertTrue(cells["Saal"].endswith("</svg></span></div>"))
                    self.assertNotIn("<strong>", cells["Saal"])
                    self.assertEqual(re.sub("<.*?>", "", cells["Saal"]), "")
                    self.assertEqual(cells["Bistro"], "")
                    self.assertIn(label, room_row("Saal", out))
                    # Anforderung, keine Ende-, Dauer- oder Aktorzusage.
                    for text in ("bis", "Ende", "4 Stunden", "4&nbsp;Stunden", "eingeschaltet", "aktiv"):
                        self.assertNotIn(text, cells["Saal"])

    def test_index_calendar_entries_stay_with_request(self):
        for prefix in PREFIXES:
            room = prefix + "HKG-Raum-Saal"
            normal = (f"{room};2026-11-25 08:00:00;2026-11-25 10:00:00;0;"
                      "2026-11-25 07:00:00;2026-11-25 10:00:00;0.0;4.9#")
            later = (f"{room};2026-11-26 08:00:00;2026-11-26 10:00:00;0;"
                     "2026-11-26 07:00:00;2026-11-26 10:00:00;0.0;4.9#")
            for entries in (normal, later + normal):
                with self.subTest(prefix=prefix, entries=len(entries)):
                    out = self.render("index.cgi", prefix, self.index_body(
                        prefix, [("Saal", 0)], room, entries))
                    cell = self.request_cells(out)["Saal"]
                    self.assertTrue(cell.startswith('<div class="hk-frost-request">'))
                    self.assertNotIn("<strong>", cell)
                    if entries == normal:
                        self.assertRegex(cell, r'</svg></span><span[^>]*>25\.11\.2026|</svg></span>25\.11\.2026')
                    self.assertIn("25.11.2026", cell)
                    self.assertIn("08:00", cell)
                    self.assertIn("60&nbsp;min", out)
                    if entries == later + normal:
                        self.assertIn('<details class="hk-termin-details" open>', cell)
                        self.assertLess(cell.index("08:00"), cell.index("26.11.2026"))
                    self.assertNotIn("Frostschutz:", out)
                    self.assertEqual(out.count('class="hk-frost-mark"'), 1)

    def test_index_exact_matching_and_prefix(self):
        for prefix in PREFIXES:
            for request, expected in (
                    (f"{prefix}HKG-Raum-RaumA", {"RaumA"}),
                    (f"{prefix}HKG-Raum-RaumAA", {"RaumAA"}),
                    (f"{prefix}HKG-Raum-RaumA;{prefix}HKG-Raum-RaumAA", {"RaumA", "RaumAA"}),
                    (f" {prefix}HKG-Raum-RaumA ; ;{prefix}HKG-Raum-RaumAA", {"RaumAA"}),
                    (f"{prefix}HKG-Raum-Raum", {"Raum"}),
                    # Fremdes oder fehlendes Präfix, Klein-/Großschreibung und Verbundnamen treffen nicht.
                    (f"Fremd-{prefix}HKG-Raum-RaumA", set()),
                    (f"{prefix}hkg-raum-RaumA;{prefix}HKG-Raum-RaumA+{prefix}HKG-Raum-RaumAA", set()),
                    (f"{prefix}HKG-Raum-RaumA ", set()),
                    (f"{prefix}HKG-Raum-Rau", set())):
                with self.subTest(prefix=prefix, request=request):
                    out = self.render("index.cgi", prefix, self.index_body(
                        prefix, [("RaumA", 0), ("RaumAA", 0), ("Raum", 0)], request))
                    found = {n for n, c in self.request_cells(out).items() if "angefordert" in c}
                    self.assertEqual(found, expected)

    def test_names_with_spaces_and_metacharacters_stay_unchanged(self):
        # Randleerzeichen und Metazeichen im Präfix, Leerzeichen im Raumnamen (kein Semikolon).
        # Führende Leerzeichen im Präfix scheiden aus: bestehende Raumzeilen werden getrimmt.
        prefix = 'A B [.*]$ '
        room = f"{prefix}HKG-Raum-Saal "
        other = f"{prefix}HKG-Raum-Saal"
        body = self.index_body(prefix, [("Saal ", 0), ("Saal", 0)], room)
        out = self.render("index.cgi", prefix, body)
        cells = self.request_cells(out)
        self.assertEqual(sum("angefordert" in c for c in cells.values()), 1)
        self.assertEqual(len(cells), 2)
        # Echter ReGa-Abschnitt: WriteLine hängt CRLF an den letzten Listennamen.
        crlf = self.render("index.cgi", prefix, body.replace("\n", "\r\n") + "\r\n")
        crlf_cells = self.request_cells(crlf)
        self.assertEqual(sum("angefordert" in c for c in crlf_cells.values()), 1)
        # Alle Leerzeichen-Varianten: nur der volle, unveränderte Name trifft.
        for request in (other + " ", other, " " + other + " ", other + "  "):
            out = self.render("index.cgi", prefix, self.index_body(prefix, [("Saal ", 0), ("Saal", 0)], request))
            found = sum("angefordert" in c for c in self.request_cells(out).values())
            self.assertEqual(found, 1 if request in (room, other) else 0, request)
        self.assertIn('addonPrefix # "HK4-Frostschutz"', self.query)
        # Systemvariablen: Vollname bleibt erhalten, kein Trim, HTML-maskiert.
        list_value = f"{room};{prefix}HKG-Raum-<b> x</b>;;{other}"
        out = self.render("sysvars.cgi", prefix, f"===PREFIX==={prefix}\n{prefix}HK4-Frostschutz\t{list_value}\tListe\n")
        self.assertIn(f"<td>{prefix}HKG-Raum-Saal </td>", out)
        self.assertIn(f"<td>{prefix}HKG-Raum-Saal</td>", out)
        self.assertIn(f"<td>{prefix}HKG-Raum-&lt;b&gt; x&lt;/b&gt;</td>", out)
        self.assertEqual(out.count("<td>" + prefix + "HKG-Raum-"), 3)

    def test_index_html_is_safe_for_hostile_names(self):
        prefix = 'Q"<&>-'
        hostile = f"{prefix}HKG-Raum-<b>x</b>"
        out = self.render("index.cgi", prefix, self.index_body(
            prefix, [("<b>x</b>", 0)], hostile + ";<script>alert(1)</script>"))
        self.assertIn("&lt;b&gt;x&lt;/b&gt;", out)
        self.assertNotIn("<script>alert", out)
        self.assertEqual(out.count('class="hk-frost-mark"'), 1)
        self.assertNotIn("&amp;amp;", out)

    def test_index_requested_room_with_other_remaining_rooms(self):
        out = self.render("index.cgi", "", self.index_body(
            "", [("Saal", 1), ("Bistro", 0)], "HKG-Raum-Bistro",
            temps="HKG-Raum-Saal\tT\t4.9\nHKG-Raum-Bistro\tT\t4.2\n"))
        cells = self.request_cells(out)
        self.assertEqual((cells["Saal"], "angefordert" in cells["Bistro"]), ("", True))
        self.assertIn("4.9", out)
        self.assertIn("4.2", out)

    # ---------------------------------------------------------------- Logseiten
    def test_hklog_hk4_filter_and_rows(self):
        today = date.today().isoformat()
        name = f"HK-Log_{today}.log"
        lines = "\n".join([
            "2026-12-05 08:00:00\tHK4-Log\tFrost <ein> & aus",
            "2026-12-05 08:01:00\tXHK4-Log\tPraefix-Treffer",
            "2026-12-05 08:02:00\tHK3-Log\tSchalten",
            "2026-12-05 08:03:00\tHK2-Log\tBeginn Nachtabschaltung",
            "2026-12-05 08:04:00\tHK4-Log\tNacht-HK4",
            "2026-12-05 08:05:00\tHK2-Log\tEnde Nachtabschaltung",
            "2026-12-05 08:06:00\tHK1-Log\tKalender", "2026-12-05 08:07:00\tHK-Log\tSystem",
            "2026-12-05 08:08:00\tHK-Frost\tFremd", ""])
        files = {name: lines}
        def table(page):
            return page.split("<th>Meldung</th>")[1].split("</table>")[0]

        out = self.render_log("hklog.cgi", "filter=hk4", files)
        self.assertIn('<option value="hk4" selected>Nur HK4 (Frostschutz)</option>', out)
        rows = table(out)
        self.assertIn("Frost &lt;ein&gt; &amp; aus", rows)
        self.assertIn("Nacht-HK4", rows)
        # Wie bei HK1 bis HK3 trifft das Teilmuster *HK4-Log*, auch mit Installationspräfix.
        self.assertIn("Praefix-Treffer", rows)
        self.assertNotIn("Frost <ein>", out)
        for fremd in ("Schalten", "Kalender", "System", "Fremd", "Nachtabschaltung"):
            self.assertNotIn(fremd, rows)
        out = self.render_log("hklog.cgi", "filter=hk4&file=" + name, files)
        self.assertEqual(out.count('<tr class="hk-log-hk4">'), 3)
        # Bestehende Filter bleiben unberührt, unbekannte Werte fallen auf Alle zurück.
        for flt, want, nope in (("hk3", "Schalten", "Frost &lt;ein"), ("hk1", "Kalender", "Schalten")):
            rows = table(self.render_log("hklog.cgi", "filter=" + flt, files))
            self.assertIn(want, rows)
            self.assertNotIn(nope, rows)
        out = self.render_log("hklog.cgi", "filter=hk5", files)
        self.assertIn("Kalender", table(out))
        self.assertIn('<option value="alle" selected>Alle</option>', out)
        # Nachtfilter bleibt auf HK2/HK3 begrenzt: HK4 nur als Inhalt im Block.
        out = self.render_log("hklog.cgi", "filter=nacht", files)
        rows = table(out)
        self.assertIn("Beginn Nachtabschaltung", rows)
        self.assertIn("Nacht-HK4", rows)  # nur als Inhalt des HK2-Nachtblocks
        self.assertNotIn("Frost &lt;ein", rows)
        self.assertNotIn("Praefix", rows)
        # Dropdown enthält alle bisherigen Einträge plus HK4.
        for label in ("Nur HK1 (Kalender)", "Nur HK2 (Schaltzeiten)", "Nur HK3 (Schalten)",
                      "Nur HK4 (Frostschutz)", "Nur Nachtabschaltung"):
            self.assertIn(label, out)

    def test_syslog_hk4_highlight(self):
        messages = "\n".join([
            "Dec  5 08:00:00 ccu x: HK4-Frostschutz angefordert <x>",
            "Dec  5 08:01:00 ccu x: HK4-Logging an",
            "Dec  5 08:02:00 ccu x: HK5-Frost fremd",
            "Dec  5 08:03:00 ccu x: HK2-Log alt", ""])
        out = self.render_log("syslog.cgi", "", messages=messages)
        classes = {}
        for tr in re.findall(r"<tr\b([^>]*)>(.*?)</tr>", out, re.S):
            m = re.search(r"HK\d-\w+", tr[1])
            if m:
                classes.setdefault(m[0], []).append('class="hk-log-hk"' in tr[0])
        self.assertEqual(classes["HK4-Frostschutz"], [True])
        self.assertEqual(classes["HK4-Logging"], [True])
        self.assertEqual(classes["HK2-Log"], [True])
        self.assertEqual(classes["HK5-Frost"], [False])
        self.assertIn("angefordert &lt;x&gt;", out)


if __name__ == "__main__":
    unittest.main()
