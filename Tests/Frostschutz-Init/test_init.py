"""Begrenzte Quelltext- und Metadatenprüfungen, kein ReGa-Laufzeittest."""

import hashlib
import importlib.util
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
CORE = ROOT / "Skripte/HK-Init-Skript 2+3.hsc"
ALARM = ROOT / "Skripte/HK-Init-Variablen Alarmmeldungen.hsc"
# Die ersten 14 Definitionen stammen unverändert aus 383df62.
# Keine Git-Abhängigkeit zur Testlaufzeit.
BASELINE = {
    "nm": ["HK2-HKG-Liste", "HK2-Grundtemperatur", "HK2-A.Temp.Grenze", "HK2-Aussentemperatur", "HK2-Hand-Temp", "HK2-Hand-Grundtemp", "HK2-VorzeitAus", "HK2-Kurvenversatz", "HK2-Kurve", "HK2-Kurvenanpassung", "HK2-Schaltliste", "HK2-Schaltzeiten", "HK2-Aussentemperatur-Aktuell", "HK2-Aussentemperatur-Abrufzeit"],
    "be": ["Liste der HK-Raum-Variablen", "Grundtemperatur", "Außentemperatur-Grenzwert für das Heizen", "Außentemperatur für Vorheizzeit-Berechnung (gleitender Durchschnitt)", "Vorrang manuell eingestellte Temperatur beim Ausschalten", "Rückstellung auf Grundtemperatur", "Grundoffsetzeit Ausschalten", "Grundoffsetzeit Einschalten", "Hzg.-Vorlaufzeit: Eingeben in Minuten zu Außentemperaturen kleiner als -10, -5, 0, 8, 10, 12, 15, 17,5", "Kurvenanpassungsfaktor fuer das Zwei-Geraden-Modell der Vorheizzeit-Berechnung (0.3 bis 1.0). Vorgabe 0.8", "Berechnete Schaltzeiten pro Raum von Skript 2 für den Schaltvorgang. Hier bitte nichts verändern!", "Berechnete Schaltzeiten pro Raum von Skript 2 für das Addon. Hier bitte nichts verändern!", "Aktuelle Außentemperatur (letzte volle Stunde, von Open-Meteo). Wird vom AT-Skript geschrieben.", "Letzter erfolgreicher Open-Meteo-Abruf als lokaler Datum-/Zeittext JJJJ-MM-TT HH:MM:SS. Wird vom AT-Skript geschrieben, nicht manuell ändern."],
    "tp": ["string", "integer", "integer", "integer", "boolean", "boolean", "integer", "integer", "string", "integer", "string", "string", "integer", "string"],
    "vl": ["", "16.0", "19.0", "0.0", "0", "1", "0", "0", "162,130,100,59,50,41,30,20", "0.8", "", "", "0.0", ""],
    "vu": ["", "°C", "°C", "°C", "", "", "min", "min", "min", "", "", "", "°C", ""],
    "wr": ["", "5+30", "-50+50", "-50+50", "Immer auf Grundtemperatur zurücksetzen+Manuelle Temperatur hat Vorrang", "Keine Rückstellung auf Grundtemperatur um 01:00 Uhr+Rückstellung auf Grundtemperatur um 01:00 Uhr", "0+120", "-100+100", "", "0.3+1.0", "", "", "-50+50", ""],
    "pr": ["1", "1", "1", "1", "1", "1", "1", "1", "1", "1", "1", "0", "1", "0"],
}
NEW = {
    "nm": "HK2-Frostschutz-Aktiv",
    "be": "Aktiviert einstündige Schutzheizphasen für einzelne HS-Räume mit Raumtemperaturen unter 5 °C. 0 °C werden nicht als Auslöser verwendet.",
    "tp": "boolean", "vl": "0", "vu": "", "wr": "Aus+Ein", "pr": "1",
}
REST_DIGEST = "372d9dbcb7b85176762f7b6e5d641c6210411b07b62568ccbad01ccac33f41e4"


def code_only(text):
    return "\n".join(
        line.split("!//", 1)[0].rstrip()
        for line in text.splitlines() if line.split("!//", 1)[0].strip()
    )


def values(text, field):
    match = re.search(
        r'\bstring\s+' + field + r'\s*=\s*((?:"[^"\n]*"\s*#\s*)*"[^"\n]*")\s*;',
        text,
    )
    if match is None:
        raise AssertionError("Liste fehlt: " + field)
    return "".join(re.findall(r'"([^"\n]*)"', match[1])).split(";")


class InitTests(unittest.TestCase):
    def test_core_arrays_and_unchanged_creation_flow(self):
        text = code_only(CORE.read_text(encoding="utf-8"))
        for field, baseline in BASELINE.items():
            with self.subTest(field=field):
                self.assertEqual(values(text, field), baseline + [NEW[field]])
        # Der identische gesamte Restcode einschließlich Existenzschutz und
        # Erzeugungszweigen belegt, dass alte Objekte nicht breit verändert werden.
        rest = text[text.index("integer i=0;"):]
        self.assertEqual(hashlib.sha256(rest.encode()).hexdigest(), REST_DIGEST)
        self.assertNotIn("HK2-Alarm-Frostschutz", text)

    def test_alarm_lists_and_creation_guard(self):
        text = code_only(ALARM.read_text(encoding="utf-8"))
        self.assertEqual(values(text, "nm"), [
            "HK-Alarm-Protokollsicherung", "HK-Alarm-Aussentemperatur", "HK1-Alarm-Termineinlesen",
            "HK2-Alarm-Frostschutz",
        ])
        self.assertEqual(values(text, "be"), [
            "Letzter gemeldeter Fehler der Protokollsicherung. Quittierung über die CCU-WebUI.",
            "Letzter endgültiger Open-Meteo-Abruffehler. Quittierung über die CCU-WebUI.",
            "Letzte fehlende oder nicht verarbeitbare ChurchTools-Kalenderantwort. Quittierung über die CCU-WebUI.",
            "Frostschutz: Meldung neuer Schutzheizphasen mit den betroffenen HS-Räumen. Quittierung über die CCU-WebUI."
        ])
        self.assertIn('string vrp="";', text)
        self.assertIn('name=vrp # nm.StrValueByIndex(";",i);', text)
        self.assertIn("svObj=dom.GetObject(name);", text)
        creation, existing = text.split("if (!svObj) {", 1)[1].split("} else {", 1)
        expected = [
            "svObj=dom.CreateObject(OT_ALARMDP);", "svObj.Name(name);",
            "svObj.AlSetBinaryCondition();", "svObjects.Add(svObj.ID());",
            "svObj.ValueType(ivtBinary);", "svObj.ValueSubType(istAlarm);",
            'svObj.ValueName0("Kein Alarm");', 'svObj.ValueName1("Alarm");',
            'svObj.ValueUnit("");', 'svObj.DPInfo(be.StrValueByIndex(";",i));',
            "svObj.DPArchive(false);", "svObj.Internal(false);", "svObj.Visible(true);",
            "svObj.AlType(atSystem);", "svObj.AlArm(true);", "svObj.State(false);",
            "neuAngelegt=true;", 'WriteLine("Alarmvariable " # name # " inaktiv angelegt.");',
        ]
        # Vollständiger erlaubter Erzeugungsblock statt eines unabhängigen
        # Python-Nachbaus: sämtliche Objektänderungen liegen im Neuanlagezweig.
        self.assertEqual(creation.splitlines()[1:], ["    " + line for line in expected] + ["  "])
        self.assertEqual(existing.split("}", 1)[0].strip(),
                          'WriteLine("Alarmvariable " # name # " existiert bereits, unverändert erhalten.");')
        self.assertEqual(text.count("svObj.State("), 1)
        self.assertNotIn("svObj.", text.split("if (!svObj) {", 1)[0])
        self.assertNotIn("svObj.", existing)
        self.assertEqual(text.count("dom.RTUpdate(0);"), 1)
        self.assertNotRegex(text, r"(?i)system\.Exec|https?://|CUxD|OT_PROGRAM|State\(true\)")

    def test_existing_three_native_alarms_are_preserved_when_fourth_is_added(self):
        spec = importlib.util.spec_from_file_location(
            "alarm_mock", ROOT / "Tests/Alarmmeldungen-HSC/test_alarmmeldungen.py")
        mock = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mock)
        env, _ = mock.environment(mock.NAMES[0], present=False)
        dom = env["dom"]
        old = {}
        for name in mock.NAMES:
            obj = mock.Alarm(name, dom, active=True, text="bestehende aktive Meldung")
            obj.kind, obj.binary_condition, obj.alarm_type, obj.armed = env["OT_ALARMDP"], True, env["atSystem"], True
            dom.objects[name] = obj
            old[name] = (obj.ID(), obj.text, obj.active, obj.kind, obj.armed)
        exec(mock.INIT_CODE, env)
        frost = dom.objects["HK2-Alarm-Frostschutz"]
        self.assertEqual(dom.creations, [env["OT_ALARMDP"]])
        self.assertFalse(frost.active)
        self.assertTrue(frost.binary_condition and frost.armed)
        self.assertEqual(frost.alarm_type, env["atSystem"])
        self.assertTrue(all(name == "HK2-Alarm-Frostschutz" for name, _, _ in dom.writes))
        self.assertEqual(old, {name: (dom.objects[name].ID(), dom.objects[name].text,
                                     dom.objects[name].active, dom.objects[name].kind,
                                     dom.objects[name].armed) for name in mock.NAMES})
        dom.writes.clear()
        dom.updates.clear()
        exec(mock.INIT_CODE, env)
        self.assertEqual(dom.writes, [])
        self.assertEqual(dom.updates, [])

    def test_headers_and_file_hygiene(self):
        for path in (CORE, ALARM):
            with self.subTest(file=path.name):
                text = path.read_text(encoding="utf-8")
                self.assertIn("!// Stand:    05.12.2026", text)
                entries = re.findall(r"^!// TT:  (\d{4}-\d{2}-\d{2})", text, re.M)
                self.assertEqual(entries[0], "2026-12-05")
                self.assertEqual(entries.count("2026-12-05"), 1)
                self.assertEqual(len(entries), len(set(entries)))
                self.assertTrue(text.endswith("\n"))
                self.assertNotRegex(text, r"[ \t]+$", )
                self.assertTrue(all(line == line.rstrip() for line in text.splitlines()))
        declarations = re.findall(r"\b(?:string|integer|object)\s+(\w+)\s*=", code_only(ALARM.read_text(encoding="utf-8")))
        self.assertEqual(len(declarations), len(set(declarations)))
        self.assertTrue(all(name.isascii() for name in declarations))


if __name__ == "__main__":
    unittest.main()
