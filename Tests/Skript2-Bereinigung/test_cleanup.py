#!/usr/bin/env python3
"""Fokussierte Quelltextprüfungen, kein HomeMatic-Interpreter."""

from pathlib import Path
import re
import unittest


SOURCE = Path(__file__).resolve().parents[2] / "Skripte" / "HK-Skript 2.hsc"
MESSAGE = " Ressourcen-ID nicht in HK1-R-Liste gefunden; Schaltlisteneintrag wird übersprungen."


def missing_resource_block(source):
    # Der erwartete Block enthält nur zwei bedingte Ausgaben und continue.
    # Dadurch werden auch zusätzliche Kontrollen, quit und break abgelehnt.
    pattern = (
        r"if\s*\(\s*!bGefunden\s*\)\s*\{\s*"
        r"(?:!//[^\n]*\n\s*)*"
        r"if\s*\(\s*log\s*\)\s*\{\s*logObj\.State\(\s*AktSR\s*#\s*"
        + re.escape('"' + MESSAGE + '"')
        + r"\s*\);\s*\}\s*"
        r"if\s*\(\s*DEBUG\s*\)\s*\{\s*WriteLine\(\s*AktSR\s*#\s*"
        + re.escape('"' + MESSAGE + '"')
        + r"\s*\);\s*\}\s*continue\s*;\s*\}"
    )
    return re.search(pattern, source)


class CleanupTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")

    def test_only_unused_actor_list_removed(self):
        code = "\n".join(line.split("!", 1)[0] for line in self.source.splitlines())
        self.assertNotRegex(code, r"\bAktorenListe\b")
        for declaration in ("string AktAktor;", "object objAktor;", "object objDP;"):
            self.assertIn(declaration, code)

    def test_actual_missing_resource_block(self):
        self.assertIsNotNone(missing_resource_block(self.source))

    def test_negative_message_and_control_flow_mutations(self):
        match = missing_resource_block(self.source)
        self.assertIsNotNone(match)
        block = match.group()
        for mutated in (
            block.replace(MESSAGE, " Raumvariable nicht gefunden, Abbruch Skript !!"),
            block.replace("continue;", "quit;"),
            block.replace("continue;", "break;"),
        ):
            with self.subTest(block=mutated):
                self.assertIsNone(missing_resource_block(mutated))

    def test_fixed_room_offsets_and_heating_only_global_offsets(self):
        expected = '''if (SDFlag>=0){
offsetRaumAn = 0-(RVI.StrValueByIndex(";",4).StrValueByIndex("*",0).ToInteger()*60);
offsetRaumAus = 0-(RVI.StrValueByIndex(";",5).ToInteger()*60);
if((HSFlag=="H") || (HSFlag=="HS")){
offsetRaumAn = offsetRaumAn-(GrundOffsetRaumEin*60);
offsetRaumAus = offsetRaumAus-(GrundOffsetRaumAus*60);
}
}'''
        start = self.source.index("if (SDFlag>=0){")
        end = self.source.index("!// Grundtemperatur bestimmen", start)
        code = "\n".join(
            line.strip() for line in self.source[start:end].splitlines()
            if line.strip() and not line.lstrip().startswith("!")
        )
        self.assertEqual(code, expected)
        start = self.source.index('string strTemp = " - Schalten - ";')
        end = self.source.index("!// Jetzt die Logzeile ausgeben", start)
        switching = self.source[start:end]
        for line in (
            "maxVorlauf = maxVorlauf.Max(0-(offsetRaumAn/60)).ToInteger();",
            "EIN = EIN + offsetRaumAn;",
            "AUS = AUS + offsetRaumAus;",
        ):
            self.assertIn(line, switching)
        self.assertNotIn('HSFlag=="V"', self.source)
        self.assertNotIn("offsetTempAn", switching)
        self.assertNotIn("GrundOffsetRaum", switching)

    def test_switching_comments_describe_offsets(self):
        comments = "\n".join(
            line for line in self.source.splitlines()
            if line.lstrip().startswith("!//")
        )
        self.assertNotRegex(comments, r"kennt kein Offset|kennt keine Vorheizzeiten")
        switching_comments = re.findall(
            r"!//[^\n]*SCHALTEN / VARIABLE[^\n]*(?:\n\s*!//[^\n]*)*",
            self.source,
        )
        self.assertEqual(len(switching_comments), 2)
        for comment in switching_comments:
            with self.subTest(comment=comment):
                self.assertRegex(comment.lower(), r"fest\w*.*raum|raum.*fest")
        # Der rein informative erste Block darf auf die spätere Berechnung
        # verweisen; die Heizkurven-/Globalabgrenzung gehört zum zweiten Block.
        self.assertIn("heizkurve", switching_comments[1].lower())
        self.assertRegex(switching_comments[1].lower(), r"global|hk2-kurvenversatz")


if __name__ == "__main__":
    unittest.main(verbosity=2)
