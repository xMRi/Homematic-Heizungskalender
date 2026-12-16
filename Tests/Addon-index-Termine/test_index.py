"""Echte CGI-Ausgabe mit lokalem Tcl und kontrollierten ReGa-Daten."""
import os
import re
import subprocess
import unittest
from html.parser import HTMLParser


class Node:
    def __init__(self, tag, attrs=()):
        self.tag, self.attrs, self.children = tag, dict(attrs), []

    def text(self):
        return "".join(c.text() if isinstance(c, Node) else c for c in self.children)

    def find(self, tag=None, id=None):
        found = []
        if (tag is None or self.tag == tag) and (id is None or self.attrs.get("id") == id):
            found.append(self)
        for child in self.children:
            if isinstance(child, Node):
                found.extend(child.find(tag, id))
        return found


class HTML(HTMLParser):
    def __init__(self, source):
        super().__init__(convert_charrefs=True)
        self.root = Node("root")
        self.stack = [self.root]
        self.feed(source)

    def handle_starttag(self, tag, attrs):
        node = Node(tag, attrs)
        self.stack[-1].children.append(node)
        if tag not in {"meta", "link", "img", "col", "input", "br", "hr"}:
            self.stack.append(node)

    def handle_endtag(self, tag):
        for i in range(len(self.stack) - 1, 0, -1):
            if self.stack[i].tag == tag:
                del self.stack[i:]
                break

    def handle_data(self, text):
        self.stack[-1].children.append(text)


class Termine(unittest.TestCase):
    def render_body(self, body):
        result = subprocess.run(
            ["tclsh", "Tests/Addon-index-Termine/harness.tcl", "Addon/src/heizkalender/www/index.cgi"],
            input=body, text=True, capture_output=True, env={**os.environ, "TZ": "UTC"}, check=True)
        self.assertEqual(result.stderr, "")
        return HTML(result.stdout).root

    def test_hk2_rooms_and_current_values(self):
        names = ["EG-Saal", "UG-Saal", "Foyer", "WC-D", "WC-H"]
        rooms = ["HKG-Raum-" + n for n in names]
        tail = ("5\t6\t-2\n===AT===\n" + "".join(
            r + f"\t{i % 4};HS;IP;{20+i}/12;60;0;Sensor{i}\n" for i, r in enumerate(rooms))
            + "===TEMPS===\n" + "".join(
                r + f"\tT\t{16+i}.5\n" + r + f"\tH\t{40+i}\n" for i, r in enumerate(rooms))
            + "\n===ABRUF===\n")
        hk1 = "1;2026-11-25 23:00:00;2026-11-25 23:30:00;20;H;"
        hk2 = "".join(
            r + f";2026-11-25 {hour}:00:00;2026-11-25 {hour}:30:00;0;"
            f"2026-11-25 {heat}:00:00;2026-11-25 {hour}:30:00;-99;-88#"
            for r in rooms for hour, heat in [("18", "05"), ("08", "07"), ("11", "09")])
        for source in [hk2, "", "???"]:
            for calendar in [hk1, ""]:
                with self.subTest(hk2=bool(source), hk1=bool(calendar)):
                    root = self.render_body("===MOCK==" + "\x1e".join([calendar, source, tail]))
                    rows = root.find("table")[0].find("tr")[1:]
                    self.assertEqual(len(rows), 5)
                    for i, name in enumerate(names):
                        cells = next(row.find("td") for row in rows if row.find("td")[1].text() == name)
                        self.assertIn(["Aus", "Ein", "Dauer-Aus", "Dauer-Ein"][i % 4], cells[0].text())
                        self.assertEqual(cells[2].text(), f"{16+i}.5 °C")
                        self.assertEqual(cells[3].text(), f"{40+i} %")
                        self.assertEqual(cells[7].text(), f"{20+i}.0 °C")
                        self.assertEqual(cells[8].text(), "Heizen+Schalten")
                        if source == hk2:
                            self.assertEqual(cells[4].text(), "60\u00a0min")
                            self.assertEqual(cells[5].text(), "25.11.2026 07:00")
                            self.assertEqual(re.findall(r"2026 (\d\d:\d\d)", cells[6].text())[::2],
                                             ["08:00", "11:00", "18:00"])
                        else:
                            self.assertEqual([c.text() for c in cells[4:7]], ["", "", ""])
                        self.assertNotIn("23:00", cells[6].text())
                    self.assertIn("5.0 °C", root.text())
                    self.assertNotIn("-99", root.text())
                    self.assertNotIn("-88", root.find("table")[0].text())

    def test_invalid_and_equal_termin_times(self):
        room = "HKG-Raum-Test"
        valid = room + ";2026-11-25 08:00:00;2026-11-25 10:00:00;0;"
        tail = "\n===SL===\n\n===AT===\n" + room + "\t0;H;IP;20;60;0\n===TEMPS===\n"
        records = (room + ";unvollstaendig#" + room + ";ungueltig;auch;0;auch;x;5;18#"
                   + room + ";2026-02-30 08:00:00;2026-11-25 10:00:00;0;x;x;5;18#"
                   + valid + "2026-11-25 07:00:00;2026-11-25 09:00:00;5;18#"
                   + valid.replace(";0;", ";21;") + "2026-11-25 06:00:00;2026-11-25 09:30:00;6;19#")
        root = self.render_body(records + tail)
        details = root.find("details")
        self.assertEqual(len(details), 1)
        self.assertEqual(details[0].text().count("25.11.2026 08:00"), 2)
        self.assertNotIn("1970", root.text())
        root = self.render_body(valid + "ungueltig;x;5;18#" + tail)
        cells = root.find("table")[0].find("tr")[1].find("td")
        self.assertEqual([c.text() for c in cells[4:6]], ["", ""])
        self.assertIn("25.11.2026 08:00", cells[6].text())

    def test_whole_minutes_and_day_boundary(self):
        room = "HKG-Raum-Test"
        tail = "\n===SL===\n\n===AT===\n" + room + "\t0;H;IP;20;60;0\n===TEMPS===\n"
        for heat, expected, display in [
            ("2026-11-25 07:54:45", "155\u00a0min", "25.11.2026 07:54"),
            ("2026-11-24 23:54:45", "635\u00a0min", "24.11.2026 23:54"),
            ("2026-11-25 10:29:45", "", "25.11.2026 10:29"),
        ]:
            with self.subTest(heizbeginn=heat):
                record = (room + ";2026-11-25 10:30:00;2026-11-25 12:00:00;0;"
                          + heat + ";2026-11-25 12:00:00;5;18#")
                root = self.render_body(record + tail)
                cells = root.find("table")[0].find("tr")[1].find("td")
                self.assertEqual(cells[4].text(), expected)
                self.assertEqual(cells[5].text(), display)

    def render(self, counts, weather=True, abruf=True):
        # Absichtlich Zukunft, Vergangenheit, aktiver Termin statt Sortierreihenfolge.
        starts = ["18:00", "08:00", "11:00"]
        ends = ["19:00", "10:00", "13:00"]
        sl = "".join(
            f"HKG-Raum-Test{rid};2026-11-25 {starts[i]}:00;2026-11-25 {ends[i]}:00;0;"
            f"2026-11-25 07:00:00;2026-11-25 {ends[i]}:00;5;17#"
            for rid, count in enumerate(counts, 1) for i in range(count)
        )
        names = [f"HKG-Raum-Test{rid}" for rid in range(1, len(counts) + 1)]
        body = (sl + "\n===SL===\n" + ("5" if weather else "") + "\n===AT===\n"
                + "".join(n + "\t1;H;IP;20/12;60;0\n" for n in names)
                + "\n===TEMPS===\n")
        body += "\n===ABRUF===\n" + ("2026-11-25 12:00:00" if abruf else "")
        result = subprocess.run(
            ["tclsh", "Tests/Addon-index-Termine/harness.tcl", "Addon/src/heizkalender/www/index.cgi"],
            input=body, text=True, capture_output=True, env={**os.environ, "TZ": "UTC"}, check=True)
        self.assertEqual(result.stderr, "")
        return HTML(result.stdout).root

    def assert_layout(self, root, counts, hint):
        self.assertEqual(root.find(id="hk-index-controls"), [])
        tables = root.find("table", "hk-termine-tabelle")
        self.assertEqual(len(tables), int(bool(counts)))
        empty = [p for p in root.find("p") if "hk-empty" in p.attrs.get("class", "").split()]
        self.assertEqual(len(empty), int(not counts))
        self.assertEqual(root.find(id="hk-termine-filter"), [])
        self.assertEqual(root.find("fieldset"), [])
        # Beide Hinweise verwenden dieselbe Vorlage mit einem eigenen Textbereich.
        notes = [div for div in root.find("div") if "hk-alert-hint" in div.attrs.get("class", "").split()]
        self.assertEqual(len(notes), int(hint) + int(bool(counts)))
        for note in notes:
            self.assertEqual(note.attrs.get("role"), "note")
            bodies = [div for div in note.find("div") if "hk-alert-body" in div.attrs.get("class", "").split()]
            self.assertEqual(len(bodies), 1)
        temperatures = notes[:int(hint)]
        explanations = notes[int(hint):]
        # Tiefensuche bewahrt Dokumentreihenfolge trotz Scrollhülle der Tabelle.
        document_nodes = root.find()
        preceding = (tables or empty)[0]
        for block in temperatures + explanations:
            self.assertEqual(block.find("table"), [])
        for block in explanations:
            self.assertGreater(document_nodes.index(block), document_nodes.index(preceding))
        if temperatures:
            self.assertLess(document_nodes.index(temperatures[0]), document_nodes.index(preceding))
            self.assertIn("Außentemperatur", temperatures[0].text())
            self.assertNotIn("Die Spalten", temperatures[0].text())
            self.assertEqual(temperatures[0].find("p"), [])
        if explanations:
            self.assertIn("Die Spalten", explanations[0].text())
            self.assertIn("Vorlauf", explanations[0].text())
            self.assertIn("Heizen ab", explanations[0].text())
            self.assertNotIn("Außentemperatur", explanations[0].text())
            self.assertEqual(explanations[0].find("p"), [])
            if temperatures:
                self.assertGreater(document_nodes.index(explanations[0]), document_nodes.index(temperatures[0]))

    def test_layout_variants(self):
        for counts, weather, abruf in [
            ((), False, False), ((0,), False, False), ((3, 2), False, False),
            ((1,), True, True), ((), True, True), ((1,), False, True),
        ]:
            with self.subTest(counts=counts, weather=weather, abruf=abruf):
                root = self.render(counts, weather=weather, abruf=abruf)
                self.assert_layout(root, counts, weather or abruf)

    def test_cgi_matrix(self):
        for counts in [(0,), (1,), (3,), (3, 2), (1, 1), ()]:
            for weather in [False, True]:
                with self.subTest(counts=counts, wetter=weather):
                    root = self.render(counts, weather=weather)
                    self.assert_layout(root, counts, True)
                    scripts = root.find("script")
                    self.assertEqual(len(scripts), 1)
                    self.assertEqual(scripts[0].attrs.get("src"), "index.js")
                    self.assertIn("defer", scripts[0].attrs)
                    tables = root.find("table", "hk-termine-tabelle")
                    self.assertEqual(len(tables), int(bool(counts)))
                    details = tables[0].find("details") if tables else []
                    self.assertEqual(len(details), sum(c > 1 for c in counts))
                    for detail, count in zip(details, [c for c in counts if c > 1]):
                        self.assertIn("hk-termin-details", detail.attrs.get("class", "").split())
                        self.assertIn("open", detail.attrs)
                        times = re.findall(r"25\.11\.2026 (\d\d:\d\d)", detail.text())[::2]
                        self.assertEqual(times, ["08:00", "18:00"] if count == 2 else ["08:00", "11:00", "18:00"])
                    controls = root.find(id="hk-termine-control")
                    inputs = root.find("input", "hk-termine-toggle")
                    self.assertEqual(len(controls), int(bool(details)))
                    self.assertEqual(len(inputs), int(bool(details)))
                    if tables:
                        termin_headers = [th for th in tables[0].find("th")
                                          if "col-sl-termin" in th.attrs.get("class", "").split()]
                        self.assertEqual(len(termin_headers), 1)
                        self.assertIn("Termin", termin_headers[0].text())
                        self.assertEqual(termin_headers[0].find(id="hk-termine-control"), controls)
                        self.assertEqual(termin_headers[0].find("input"), inputs)
                        for row in tables[0].find("tr")[1:]:
                            self.assertEqual(row.find("input"), [])
                    if controls:
                        self.assertEqual(controls[0].tag, "label")
                        self.assertIn("hidden", controls[0].attrs)
                        self.assertEqual(controls[0].find("button"), [])
                        self.assertEqual(controls[0].find("input"), inputs)
                        attrs = inputs[0].attrs
                        self.assertEqual(attrs["type"], "checkbox")
                        self.assertIn("checked", attrs)
                        self.assertEqual(attrs["aria-controls"], "hk-termine-tabelle")
                        labels = [label for label in controls[0].find("label")
                                  if label.attrs.get("for") == "hk-termine-toggle"
                                  or inputs[0] in label.find("input")]
                        self.assertEqual(len(labels), 1)
                        self.assertEqual(labels[0].text().strip(), "Alle aufklappen")
                        self.assertNotIn("data-label-open", attrs)
                        self.assertNotIn("data-label-close", attrs)
                        self.assertNotIn("data-state", attrs)
                    if tables:
                        headers = [n.text() for n in tables[0].find("th")]
                        self.assertIn("Vorlauf", headers)
                        self.assertIn("Heizen ab", headers)
                        self.assertEqual(len(tables[0].find("tr")), len(counts) + 1)
                        if counts == (1,):
                            self.assertIn("25.11.2026 18:00", tables[0].text())


if __name__ == "__main__":
    unittest.main(verbosity=2)
