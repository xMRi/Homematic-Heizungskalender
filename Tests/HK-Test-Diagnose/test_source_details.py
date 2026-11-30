#!/usr/bin/env python3
"""Quelltextregressionen für die begrenzten Diagnosekorrekturen 5 bis 8."""

from pathlib import Path
import re
import unittest


SOURCE = Path(__file__).resolve().parents[2] / "Skripte/HK-Test-Skript.hsc"


class SourceDetailTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8-sig")

    def test_ungenutzte_deklarationen_entfernt(self):
        for suffix in ("IP", "RT", "TC", "IT", "SW"):
            with self.subTest(suffix=suffix):
                self.assertNotIn("AGFParam" + suffix, self.source)

    def test_kanal_und_listenkommentare(self):
        for device in ("TC", "IT"):
            self.assertIn("!// " + device
                          + "- Kennung Kanal Klassik-Thermostate-Aktoren-Gerätetyp (Kanal 2)",
                          self.source)
        self.assertIn("!// Aktorenlisten-Aufbau wie in HK-Skript 3.hsc; im Modus HS "
                      "die Temperaturquelle überspringen.", self.source)
        self.assertNotIn("DUP: AktorenListe-Block", self.source)
        self.assertNotIn("spätere Schaltvorgänge", self.source)

    def test_log_und_ressourcenbeschriftungen(self):
        self.assertRegex(self.source, re.compile(
            r'if \(dom.GetObject\(vrp # "HK-LogHeizkurvenkontrolle"\)\)\{\s*'
            r'WriteLine\("HK-LogHeizkurvenkontrolle: Log-Variable für Heizkurvenkontrolle existiert"\);\s*'
            r'\}else\{\s*WriteLine\("HK-LogHeizkurvenkontrolle: Log-Variable für Heizkurvenkontrolle '
            r'existiert nicht"\);\s*\}'))
        self.assertIn('string hk1RaumListeNamen=hk2RaumListe.Replace(vrp # "HKG-Raum-","")'
                      '.Replace("HKG-","");', self.source)
        self.assertIn('WriteLine("HK2-HKG-Liste Raumnamen=" # hk1RaumListeNamen);', self.source)
        self.assertIn(r'WriteLine("Kalenderressource: \t" # hk1RaumListe.StrValueByIndex(";",i));',
                      self.source)
        self.assertNotIn("Churchtools Resource:", self.source)
        self.assertNotIn("HK1-R-Liste Namen=", self.source)

    def test_systemvariablenexport_bleibt_unmaskiert(self):
        # Gesamter Exportblock muss unverändert bleiben, nicht nur ein Beispielwert.
        block = self.source.split('string svListStr = "";', 1)[1].split('WriteLine(svListStr);', 1)[0]
        expected = r'''
string vid;
var svIDs = dom.GetObject(ID_SYSTEM_VARIABLES).EnumIDs();

foreach(vid, svIDs){
    var sysVar = dom.GetObject(vid);
    if (sysVar.Name().StartsWith(vrp # "HK") || sysVar.Name().StartsWith(vrp # "Tool-")) {
      svListStr = svListStr # sysVar.Name() # "=" #  sysVar.Value() # "\n";
    }
}
'''
        self.assertEqual(block.strip(), expected.strip())


if __name__ == "__main__":
    unittest.main(verbosity=2)
