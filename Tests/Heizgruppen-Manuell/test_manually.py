"""Enger Quelltext-/Mocktest, kein HSC-Interpreter oder CCU-Laufzeittest."""

from pathlib import Path
import re
import unittest


SOURCE = (Path(__file__).resolve().parents[2] / "Tools" /
          "Tool-Heizgruppen Modus zurücksetzen.hsc").read_text(encoding="utf-8")
CODE = "\n".join(line for line in SOURCE.splitlines()
                 if not line.lstrip().startswith("!"))


def without_output(block):
    return "\n".join(line for line in block.splitlines()
                     if not line.strip().startswith(('if(debug)', 'if(log)')))


class ManualModeTest(unittest.TestCase):
    def test_actual_mode_block(self):
        # Nur eine eng definierte Quellsprache akzeptieren, zusätzliche Logik
        # nicht ignorieren. Bedingung und Schreibziel aus dem echten Block lesen.
        block = without_output(CODE.split('integer currentstate=', 1)[1]
                               .split('break;', 1)[0])
        match = re.fullmatch(
            r'\s*dom\.GetObject\(datapoint#"\.SET_POINT_MODE"\)\.Value\(\);'
            r'\s*integer zielModus = ([01]);\s*string zielName = "(Manuell|Auto)";'
            r'\s*if\(newMode\)\s*\{\s*zielModus = ([01]);'
            r'\s*zielName = "(Manuell|Auto)";\s*\}'
            r'\s*if\(\s*currentstate\s*(!=)\s*zielModus\s*\)\s*\{'
            r'\s*dom\.GetObject\(datapoint#"\.CONTROL_MODE"\)\.State\(zielModus\);'
            r'\s*\}\s*', block)
        self.assertIsNotNone(match, "Modusblock entspricht nicht der engen Prüfsprache")
        default, default_name, auto, auto_name, operator = match.groups()
        for new_mode in (False, True):
            for current in (0, 1, 2, 7):
                with self.subTest(new_mode=new_mode, current=current):
                    target = int(default)
                    name = default_name
                    if new_mode:
                        target = int(auto)
                        name = auto_name
                    writes = []
                    if eval(f"current {operator} target",
                            {"current": current, "target": target}):
                        writes.append(target)
                    expected = 0 if new_mode else 1
                    self.assertEqual(writes, [] if current == expected else [expected])
                    self.assertEqual(name, "Auto" if new_mode else "Manuell")

    def test_actual_selection_block(self):
        self.assertIn('boolean newMode = automode;', CODE)
        block = without_output(CODE.split('boolean skip = false;', 1)[1]
                               .split('if (skip)', 1)[0])
        match = re.fullmatch(
            r'\s*if \(RaumListe!=""\)\{\s*'
            r'integer iPos = RaumListe.Find\(";"#device#"="\);\s*'
            r'if \(iPos<0\)\{\s*iPos = RaumListe.Find\("(;\*=)"\);\s*'
            r'if \(iPos<0\)\{\s*skip=true;\s*\} else \{\s*'
            r'newMode = \(RaumListe.Substr\(\(iPos\+(3)\),(5)\).ToInteger\(\)!=0\);'
            r'\s*\}\s*\}else\{\s*'
            r'newMode = \(RaumListe.Substr\(\(\(\(iPos\+(1)\)\+'
            r'device.Name\(\).Length\(\)\)\+(1)\),(5)\).ToInteger\(\)!=0\);'
            r'\s*\}\s*\}\s*', block)
        self.assertIsNotNone(match, "Auswahlblock enthält ungeprüfte Zusatzlogik")
        wildcard, offset, width, before, after, specific_width = match.groups()
        for room_list, default, selected, expected in (
            ("Gruppe=0", True, True, False),
            ("Gruppe=1", False, True, True),
            ("Gruppe=2", False, True, True),
            ("*=0", True, True, False),
            ("*=1", False, True, True),
            ("*=1;Gruppe=0", True, True, False),
            ("*=0;Gruppe=1", False, True, True),
            ("Andere=1", False, False, False),
            ("", False, True, False),
            ("", True, True, True),
        ):
            with self.subTest(room_list=room_list, default=default):
                room_list = ";" + room_list + ";" if room_list else ""
                skip, new_mode = False, default
                if room_list != "":
                    position = room_list.find(";Gruppe=")
                    if position < 0:
                        position = room_list.find(wildcard)
                        if position < 0:
                            skip = True
                        else:
                            start = position + int(offset)
                            new_mode = self.to_integer(room_list[start:start + int(width)]) != 0
                    else:
                        start = position + int(before) + len("Gruppe") + int(after)
                        new_mode = self.to_integer(room_list[start:start + int(specific_width)]) != 0
                self.assertEqual((not skip, new_mode), (selected, expected))

    @staticmethod
    def to_integer(text):
        # Für die geprüften Werte das numerische Präfix des HSC-Substr mocken.
        return int(re.match(r'[+-]?\d+', text).group())

    def test_source_guards(self):
        self.assertIn('boolean automode                = false;', CODE)
        self.assertNotIn('thermostatinautomode', CODE)
        self.assertNotRegex(CODE, r'vrp\s*\+')
        self.assertEqual(CODE.count('".CONTROL_MODE"'), 1)
        self.assertIn('if(("HmIP-HEATING" == device.HssType()) && (!skip))', CODE)
        self.assertIn('if("HEATING_CLIMATECONTROL_TRANSCEIVER" == channel.HssType())', CODE)
        self.assertIn('dom.GetObject(vrp#"Tool-Heizgruppen-Modus-Zurücksetzen")', CODE)
        self.assertIn('RaumListe=objVar.State();', CODE)
        self.assertIn('RaumListe = ";" # RaumListe # ";";', CODE)


if __name__ == "__main__":
    unittest.main(verbosity=2)
