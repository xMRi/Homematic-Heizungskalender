"""Sieben lokale CGI-Seiten mit Alarmfixtures, keine CCU oder Browserprüfung."""
from pathlib import Path
import html
import re
import subprocess
import unittest

ROOT = Path.cwd()
OUT = ROOT / "build/alarmmeldungen-ui"
OUT.mkdir(parents=True, exist_ok=True)
PAGES = ["index", "hkkurve", "hkrechner", "hkconfig", "hklog", "syslog", "sysvars"]


class PageTests(unittest.TestCase):
    def render(self, page, body, page_body=None):
        fixture = OUT / "fixture"
        bodies = ["===PREFIX===\n"] * 4
        if page == "index":
            bodies[0] = ("===PREFIX===\n\n===SL===\n5\n===AT===\n"
                         "HKG-Raum-Saal\t0;H;IP;20/12;60;0\n===TEMPS===\n\n===ABRUF===\n")
        if page_body is not None:
            bodies[0] = page_body
        fixture.write_text("\x1e".join(bodies))
        alarm = OUT / "alarm"
        alarm.write_text(body)
        harness = (ROOT / "Tests/Addon-Prefix/harness.tcl").read_text()
        harness = harness.replace(
            'return "STDOUT \\{HKALERTS_V1\\nHKALERTS_END\\n\\} result \\{\\}"',
            f'set af [open {{{alarm}}} r]; set ab [read $af]; close $af\n'
            '        if {[string equal $ab FAIL]} {error SECRET-QUERY-ERROR}\n'
            '        return "STDOUT \\{$ab\\} result \\{\\}"')
        path = OUT / "harness.tcl"
        path.write_text(harness)
        result = subprocess.run(["tclsh", str(path),
                                 str(ROOT / f"Addon/src/heizkalender/www/{page}.cgi"),
                                 str(fixture), str(OUT / "queries")],
                                cwd=OUT, capture_output=True, text=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        (OUT / f"{page}.html").write_text(result.stdout)
        return result.stdout

    def test_seven_pages(self):
        records = [
            ('HK-Alarm-Protokollsicherung', 'Alarm Protokollsicherung',
             'Protokollsicherung: Schreibfehler beim Dateiwechsel in Datei=HK-Log_2026-11-30.log'),
            ('HK-Alarm-Aussentemperatur', 'Alarm Au&szlig;entemperatur',
             'Außentemperatur: Wetterabruf fehlgeschlagen'),
            ('HK-Alarm-Termineinlesen', 'Alarm Termineinlesen', 'ChurchTools: Abruf fehlgeschlagen'),
            ('HK2-Unbekannt<>&"', 'HK2-Unbekannt&lt;&gt;&amp;&quot;',
             'Langer Text ' + 'äüé ' * 80 + 'A%7B <>&" %250A%0AZeile2')]
        for page in PAGES:
            for count in [0, 1, 2, 4]:
                rows = ''.join(name + '\t1\t' + text + '\n' for name, title, text in records[:count])
                with self.subTest(page=page, count=count):
                    html = self.render(page, "HKALERTS_V1\n" + rows + "HKALERTS_END\n")
                    self.assertNotIn("Technische Abfrage", html)
                    hints = {"index": "Au&szlig;entemperatur", "hkkurve": "Terminbeginn -15min",
                             "hkconfig": "Alle Werte werden direkt", "hkrechner": "Simuliert die Vorheizzeit",
                             "hklog": "Eintr&auml;ge der letzten 60 Tage"}
                    if page in hints:
                        self.assertIn(hints[page], html)
                        self.assertIn("hk-alert-hint", html)
                        self.assertIn('aria-hidden="true"', html)
                    blocks = re.findall(r'<div class="hk-alert hk-alert-warning"[^>]*>(.*?)</div>', html, re.S)
                    self.assertEqual(len(blocks), count)
                    if count:
                        self.assertLess(html.index("</nav>"), html.index('class="hk-alert hk-alert-warning"'))
                    selected = sorted(records[:count], key=lambda record: record[0])
                    by_name = dict(zip((record[0] for record in selected), blocks))
                    for block, record in zip(blocks, selected):
                        self.assertIn('<span>' + record[1] + '</span>', block)
                        self.assertNotIn('<span>Warnung</span>', block)
                        self.assertIn('class="hk-alert-icon"', block)
                        self.assertNotIn("<button", block)
                        self.assertNotIn("<script", block)
                        self.assertNotIn("quitt", block.lower())
                    if count:
                        self.assertIn('Datei=HK-Log_2026-11-30.log', by_name['HK-Alarm-Protokollsicherung'])
                    if count >= 2:
                        self.assertIn('Au&szlig;entemperatur: Wetterabruf fehlgeschlagen', by_name['HK-Alarm-Aussentemperatur'])
                    if count == 4:
                        self.assertIn('&auml;&uuml;é ' * 80, blocks[3])
                        self.assertIn('A{ &lt;&gt;&amp;&quot; %0A\nZeile2', blocks[3])
            with self.subTest(page=page, failure=True):
                html = self.render(page, "FAIL")
                self.assertIn("Technische Abfrage", html)
                self.assertIn('class="hk-alert hk-alert-note"', html)
                self.assertNotIn("SECRET-QUERY-ERROR", html)
                self.assertNotIn('class="hk-alert hk-alert-warning"', html)

    def test_renderer_umlauts_and_raw_html(self):
        description = 'bis zur nächsten Prüfung: äöüÄÖÜß &:<>"\' &auml;'
        renderer = ROOT / "Addon/src/heizkalender/www/hkalerts.tcl"
        script = (f'source {{{renderer}}}\n'
                  'set desc [encoding convertfrom utf-8 [binary format H* '
                  + description.encode('utf-8').hex() + ']]\n'
                  'puts [hk_alerts_html [list [list HK4-Alarm-Frostschutz $desc]]]\n')
        # Hex transportiert den Rohwert ohne Tcl-Quelltextinterpretation.
        result = subprocess.run(
            ["tclsh"],
            input=script.encode('ascii'), capture_output=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, b"")
        rendered = result.stdout.decode('ascii')
        match = re.search(r'<p class="hk-alert-text">(.*?)</p>', rendered, re.S)
        self.assertIsNotNone(match)
        rendered_description = match.group(1)
        self.assertEqual(rendered_description,
                         'bis zur n&auml;chsten Pr&uuml;fung: '
                         '&auml;&ouml;&uuml;&Auml;&Ouml;&Uuml;&szlig; '
                         '&amp;:&lt;&gt;&quot;\' &amp;auml;')
        self.assertEqual(html.unescape(rendered_description), description)
        self.assertNotIn('<script', rendered)

    def test_hk4_frost_alarm_title_on_all_pages(self):
        for page in PAGES:
            with self.subTest(page=page):
                html = self.render(page, "HKALERTS_V1\nHK4-Alarm-Frostschutz\t1\tKalt <Saal>\nHKALERTS_END\n")
                blocks = re.findall(r'<div class="hk-alert hk-alert-warning"[^>]*>(.*?)</div>', html, re.S)
                self.assertEqual(len(blocks), 1)
                self.assertIn("<span>Alarm Frostschutz</span>", blocks[0])
                self.assertIn("Kalt &lt;Saal&gt;", blocks[0])
                self.assertNotIn("quitt", blocks[0].lower())

    def test_standard_alarm_titles_on_all_pages(self):
        for page in PAGES:
            with self.subTest(page=page):
                rendered = self.render(page, "HKALERTS_V1\nHK-Alarm-Termineinlesen\t1\tKalender\n"
                                       "HK-Alarm-Temperaturabfrage\t1\tSensor\n"
                                       "WatchDog: no-internet\t1\tNetz\nHKALERTS_END\n")
                self.assertIn("<span>Alarm Termineinlesen</span>", rendered)
                self.assertIn("<span>Alarm Temperaturabfrage</span>", rendered)
                self.assertIn("<span>WatchDog: no-internet</span>", rendered)
                self.assertNotIn("Technische Abfrage", rendered)

    def test_linebreak_css(self):
        css = (ROOT / "Addon/src/heizkalender/www/heizkalender.css").read_text()
        self.assertRegex(css, r"\.hk-alert-text\s*\{[^}]*white-space:\s*pre-line")
        base = re.search(r'\.hk-alert\s*\{([^}]*)\}', css).group(1)
        note = re.search(r'\.hk-alert-note\s*\{([^}]*)\}', css).group(1)
        warning = re.search(r'\.hk-alert-warning\s*\{([^}]*)\}', css).group(1)
        self.assertIn('border-radius: 4px;', base)
        self.assertIn('border-radius: 4px;', note)
        self.assertIn('padding: 0.5em 0.8em;', base)
        self.assertIn('padding: 0.5em 0.8em;', note)
        self.assertIn('border-left-color: #bf8700;', warning)

    def test_sysvars_alarm_info_links(self):
        prefix = 'Test[.*]-'
        alarms = [("HK-Alarm-Protokollsicherung", "hk-alarm-protokollsicherung"),
                  ("HK-Alarm-Aussentemperatur", "hk-alarm-aussentemperatur"),
                  ("HK-Alarm-Termineinlesen", "hk-alarm-termineinlesen"),
                  ("HK-Alarm-Temperaturabfrage", "hk-alarm-temperaturabfrage"),
                  ("HK4-Alarm-Frostschutz", "hk4-alarm-frostschutz")]
        description = 'Text <>&" sicher'
        body = "===PREFIX===" + prefix + "\n" + "".join(
            prefix + name + "\ttrue\t" + description + "\n" for name, anchor in alarms)
        html = self.render("sysvars", "HKALERTS_V1\nHKALERTS_END\n", body)
        for name, anchor in alarms:
            with self.subTest(name=name):
                self.assertRegex(html, re.escape(prefix + name) + r' <a href="[^"]+#' + anchor
                                 + r'" target="_blank" class="hk-doc-link"')
        self.assertEqual(html.count('Text &lt;&gt;&amp;&quot; sicher'), len(alarms))
        self.assertNotIn(description, html)
        self.assertNotIn('class="hk-alert hk-alert-warning"', html)


if __name__ == "__main__":
    unittest.main()
