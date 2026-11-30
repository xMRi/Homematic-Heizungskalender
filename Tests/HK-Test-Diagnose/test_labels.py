#!/usr/bin/env python3
"""Enge Quelltextprüfungen und Ausgabemocks, kein HSC-Interpreter."""

from pathlib import Path
import re
import unittest


SOURCE = Path(__file__).resolve().parents[2] / "Skripte/HK-Test-Skript.hsc"


def match(source, pattern):
    result = re.search(pattern, source, re.DOTALL)
    if result is None:
        raise AssertionError("Erwarteter HSC-Ausgabeblock fehlt: " + pattern)
    return result


def status_labels(source):
    block = match(source, r'!// Wert #0 Raumstatus\s+'
                  r'stemp = RaumDef.StrValueByIndex\(";",0\);\s+'
                  r'stext = "Raum Status: \\t" # stemp;(.*?)WriteLine\(stext\);').group(1)
    labels = dict(re.findall(r'(?:if|elseif)\(stemp=="([0-3])"\)\{\s+'
                             r'stext = stext # "([^"]+)";\s*\}', block))
    assert labels.get("0") == " ausgeschaltet", labels
    assert labels.get("1") == " eingeschaltet", labels
    assert labels.get("2") in (" generell ausgeschaltet", " dauerhaft ausgeschaltet"), labels
    assert labels.get("3") in (" generell eingeschaltet", " dauerhaft eingeschaltet"), labels
    return labels


def hk1_label(source):
    return match(source, r'elseif\s*\(\(i%5\)==3\)\s*\{\s*'
                 r'(?:!//[^\n]*\n\s*)*'
                 r'WriteLine\("(Steuerungswert=(?:\\t)+)" # stemp\);\s*\}').group(1)


def hk2_labels(source):
    block = match(source, r'foreach\(SLEintrag,SListe.Split\("#"\)\)\{(.*?)\n\}').group(1)
    labels = {}
    for index, label in ((3, "Steuerungswert="), (6, "Außentemperatur="),
                         (7, "Isttemperatur=")):
        labels[index] = match(block, r'WriteLine\("(' + label + r'(?:\\t)+)" # '
                              r'SLEintrag.StrValueByIndex\(";",' + str(index)
                              + r'\)\);').group(1)
    return labels


def vorzeit_label(source):
    return match(source, r'!// Wert #5 VorzeitAus[^\n]*\n\s*'
                 r'WriteLine\("(VorzeitAus: \\t)" # '
                 r'RaumDef.StrValueByIndex\(";",5\).ToInteger\(\).ToString\(\)\);').group(1)


def output(label, value):
    # Nur das bereits gebundene Stringliteral und den unveränderten Wert verketten.
    return label.replace(r"\t", "\t") + value


class LabelTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8-sig")

    def test_status_0_bis_3(self):
        labels = status_labels(self.source)
        for status in ("0", "1", "2", "3"):
            with self.subTest(status=status):
                rendered = "Raum Status: \t" + status + labels[status]
                self.assertTrue(rendered.startswith("Raum Status: \t" + status + " "))

    def test_hk1_steuerungswerte_unveraendert(self):
        label = hk1_label(self.source)
        for value in ("0", "-1", "-2", "-3", "21.5"):
            with self.subTest(value=value):
                self.assertEqual(output(label, value).split("\t")[-1], value)
                self.assertTrue(output(label, value).startswith("Steuerungswert="))

    def test_hk2_indices_und_werte(self):
        labels = hk2_labels(self.source)
        for value in ("0", "-1", "-2", "-3", "21.5"):
            fields = ["Raum", "TerminStart", "TerminEnde", value,
                      "Start", "Ende", "8.1", "18.4"]
            with self.subTest(value=value):
                for index, expected_label, expected_value in (
                    (3, "Steuerungswert=", value),
                    (6, "Außentemperatur=", "8.1"),
                    (7, "Isttemperatur=", "18.4"),
                ):
                    rendered = output(labels[index], fields[index])
                    self.assertTrue(rendered.startswith(expected_label))
                    self.assertEqual(rendered.split("\t")[-1], expected_value)

    def test_vorzeit_aus_unveraendert(self):
        label = vorzeit_label(self.source)
        for value in ("30", "-30", "0"):
            with self.subTest(value=value):
                fields = ["0", "H", "IP", "21", "60", value]
                self.assertEqual(output(label, str(int(fields[5]))), "VorzeitAus: \t" + value)

    def test_alte_beschriftungen_werden_abgewiesen(self):
        # Einzelne Rückmutationen im Speicher müssen jeweils am passenden Guard scheitern.
        mutations = (
            (status_labels, '" generell ausgeschaltet"', '" generell eingeschaltet"'),
            (status_labels, '" generell eingeschaltet"', '" generell ausgeschaltet"'),
            (status_labels, '" dauerhaft ausgeschaltet"', '" dauerhaft eingeschaltet"'),
            (status_labels, '" dauerhaft eingeschaltet"', '" dauerhaft ausgeschaltet"'),
            (hk1_label, "Steuerungswert=", "Temperatur="),
            (hk2_labels, "Steuerungswert=", "Temperatur="),
            (hk2_labels, "Außentemperatur=", "Temperatur="),
            (hk2_labels, "Isttemperatur=", "Außentemperatur="),
            (vorzeit_label, "VorzeitAus", "Nachlaufzeit"),
        )
        for guard, new, old in mutations:
            if new not in self.source:
                continue  # Die alternative Dauerzustandsformulierung ist nicht vorhanden.
            with self.subTest(guard=guard.__name__, label=new):
                with self.assertRaises(AssertionError):
                    guard(self.source.replace(new, old))


if __name__ == "__main__":
    unittest.main(verbosity=2)
