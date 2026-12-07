#!/usr/bin/env python3
"""Strenger Blockvergleich und enges Modell der lesenden Steuerobjekt-Diagnose."""

from pathlib import Path
import re
import unittest


SOURCE = Path(__file__).resolve().parents[2] / "Skripte/HK-Test-Skript.hsc"
EXPECTED = r'''
string Aktor="";
string Param="";
string RaumModus=RaumDef.StrValueByIndex(";",1);
stemp = RaumDef.StrValueByIndex(";",2);
if(stemp=="RT"){Param="SET_TEMPERATURE";}
elseif(stemp=="TC"){Param="SETPOINT";}
elseif(stemp=="IP"){Param="SET_POINT_TEMPERATURE";}
elseif(stemp=="IT"){Param="SET_TEMPERATURE";}
else{Param="";}

if ((RaumModus=="S") || (RaumModus=="HS")){Param="STATE";}

integer iMaxEntry=6;
if(RaumModus=="HS"){
  WriteLine("Temperaturquelle: \t" # RaumDef.StrValueByIndex(";",6));
  iMaxEntry=7;
}

integer iPos = 0;
integer iEntry = 1;
string AktorenListe = "";
while (iPos<RaumDef.Length()) {
  if (iEntry>iMaxEntry){
    AktorenListe = AktorenListe # RaumDef.Substr(iPos,1);
  } elseif (RaumDef.Substr(iPos,1)==";"){
    iEntry=iEntry+1;
  }
  iPos = iPos+1;
}

WriteLine("Steuerobjekte:");
foreach(Aktor,AktorenListe.Split(";")){
  stemp = "\t" # Aktor;
  if (Param!=""){
    obj = dom.GetObject(Aktor);
    if (obj){
      string AktParam = Param;
      if (obj.IsTypeOf(OT_VARDP) || obj.IsTypeOf(OT_ALARMDP)){
        AktParam = "VARIABLE";
      }else{
        obj=obj.DPByHssDP(AktParam);
      }
      if (obj){
        stemp = stemp # " \t " # AktParam # "=" # obj.State();
      }else{
        stemp = stemp # " \t FEHLER!!! Param " # AktParam # " unbekannt im System!";
      }
    }else{
      stemp = stemp # " \t FEHLER!!! Aktor unbekannt im System!";
    }
  }
  WriteLine(stemp);
}
'''


def compact(code):
    # Kommentare und äußere Formatierung ignorieren, Stringliterale exakt bewahren.
    tokens = re.findall(r'"(?:\\.|[^"\\])*"|!//[^\n]*|\S', code)
    return "".join(token for token in tokens if not token.startswith("!//"))


def guarded_block(source):
    start = source.index('  string Aktor="";')
    end = source.index('  ListeRaumVariablen = ListeRaumVariablen.Replace', start)
    block = source[start:end]
    if compact(block) != compact(EXPECTED):
        raise AssertionError("Steuerobjekt-Diagnose weicht vom eng geprüften HSC-Block ab")
    return block


class ObjectMock:
    def __init__(self, calls, name, value, datapoints=None, is_variable=False):
        self.calls, self.name, self.value = calls, name, value
        self.datapoints = datapoints or {}
        self.is_variable = is_variable

    def DPByHssDP(self, param):
        self.calls.append(("DPByHssDP", self.name, param))
        return self.datapoints.get(param)

    def State(self, *args):
        if args:
            raise AssertionError("Schreibzugriff nicht zulässig")
        self.calls.append(("State", self.name))
        return self.value


def diagnose(block, definition, objects, calls):
    # Kein Interpreter: dieses feste Modell ist nur nach exaktem Blockvergleich zulässig.
    if compact(block) != compact(EXPECTED):
        raise AssertionError("Ungeprüfter Diagnoseblock")
    fields = definition.split(";")
    mode, device = fields[1:3]
    mapping = dict(re.findall(r'(?:if|elseif)\(stemp=="([^"]+)"\)\{Param="([^"]+)";', block))
    param = mapping.get(device, "")
    if mode in ("S", "HS"):
        param = "STATE"
    limit = 7 if mode == "HS" else 6
    lines = (["Temperaturquelle: \t" + fields[6]] if mode == "HS" else [])
    lines.append("Steuerobjekte:")
    # Bestehender zeichenweiser Listenaufbau, einschließlich kurzer Objektnamen.
    entry, actors = 1, ""
    for char in definition:
        if entry > limit:
            actors += char
        elif char == ";":
            entry += 1
    for actor in actors.split(";"):
        text = "\t" + actor
        if param:
            calls.append(("GetObject", actor))
            obj = objects.get(actor)
            if obj:
                actual_param = param
                if obj.is_variable:
                    actual_param = "VARIABLE"
                else:
                    obj = obj.DPByHssDP(actual_param)
                if obj:
                    text += " \t " + actual_param + "=" + str(obj.State())
                else:
                    text += " \t FEHLER!!! Param " + param + " unbekannt im System!"
            else:
                text += " \t FEHLER!!! Aktor unbekannt im System!"
        lines.append(text)
    return lines


class ActorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8-sig")
        cls.block = guarded_block(cls.source)

    def test_modus_matrix_mehrere_objekte(self):
        cases = [("H", device, param) for device, param in (
            ("IP", "SET_POINT_TEMPERATURE"), ("RT", "SET_TEMPERATURE"),
            ("TC", "SETPOINT"), ("IT", "SET_TEMPERATURE"))]
        cases += [("S", "SW", "STATE"), ("HS", "IP", "STATE")]
        for mode, device, param in cases:
            with self.subTest(mode=mode, device=device):
                calls, objects = [], {}
                for name, value in (("a", 21.5), ("b", 0)):
                    dp = ObjectMock(calls, name + "." + param, value)
                    objects[name] = ObjectMock(calls, name, value, {param: dp})
                suffix = "sensor;a;b" if mode == "HS" else "a;b"
                lines = diagnose(self.block, "0;" + mode + ";" + device
                                 + ";21;60;30;" + suffix, objects, calls)
                self.assertIn("\ta \t " + param + "=21.5", lines)
                self.assertIn("\tb \t " + param + "=0", lines)
                expected = []
                for name in ("a", "b"):
                    expected.append(("GetObject", name))
                    expected.append(("DPByHssDP", name, param))
                    expected.append(("State", name + "." + param))
                self.assertEqual(calls, expected)
                if mode == "HS":
                    self.assertEqual(lines[0], "Temperaturquelle: \tsensor")

    def test_gemischte_steuerobjekte(self):
        for mode, source in (("H", ""), ("S", ""), ("HS", "sensor;")):
            for actors in ("variable;aktor", "aktor;variable"):
                with self.subTest(mode=mode, actors=actors):
                    calls = []
                    param = "SET_POINT_TEMPERATURE" if mode == "H" else "STATE"
                    state = ObjectMock(calls, "aktor." + param, 0)
                    objects = {
                        "variable": ObjectMock(calls, "variable", 1, is_variable=True),
                        "aktor": ObjectMock(calls, "aktor", 0, {param: state}),
                    }
                    lines = diagnose(self.block, f"0;{mode};IP;21;60;30;{source}{actors}",
                                     objects, calls)
                    self.assertIn("\tvariable \t VARIABLE=1", lines)
                    self.assertIn(f"\taktor \t {param}=0", lines)
                    self.assertNotIn(("GetObject", "sensor"), calls)
                    self.assertEqual([call for call in calls if call[0] == "DPByHssDP"],
                                     [("DPByHssDP", "aktor", param)])

    def test_fehlendes_objekt_und_datenpunkt(self):
        calls = []
        objects = {"ohneDP": ObjectMock(calls, "ohneDP", 0)}
        lines = diagnose(self.block, "0;S;SW;21;60;30;fehlt;ohneDP", objects, calls)
        self.assertIn("\tfehlt \t FEHLER!!! Aktor unbekannt im System!", lines)
        self.assertIn("\tohneDP \t FEHLER!!! Param STATE unbekannt im System!", lines)
        self.assertEqual(calls, [("GetObject", "fehlt"), ("GetObject", "ohneDP"),
                                 ("DPByHssDP", "ohneDP", "STATE")])

    def test_unbekannter_heiztyp_bleibt_ohne_abfrage(self):
        calls = []
        self.assertEqual(diagnose(self.block, "0;H;unbekannt;21;60;30;a", {}, calls),
                         ["Steuerobjekte:", "\ta"])
        self.assertEqual(calls, [])

    def test_keine_state_schreibzugriffe_im_skript(self):
        self.assertNotRegex(self.source, r'\.State\(\s*[^\s)]')

    def test_rueckmutationen_werden_abgewiesen(self):
        for new, old in (("iEntry>iMaxEntry", "iEntry>6"),
                         ('obj.IsTypeOf(OT_VARDP)', 'obj.IsTypeOf(OT_CHANNEL)'),
                         ('Param="STATE"', 'Param=""'),
                         ('iMaxEntry=7', 'iMaxEntry=6'),
                         ('obj.State()', 'obj.State(1)'),
                         ('Steuerobjekte:', 'Aktoren:')):
            with self.subTest(mutation=new):
                with self.assertRaises(AssertionError):
                    guarded_block(self.source.replace(new, old))


if __name__ == "__main__":
    unittest.main(verbosity=2)
