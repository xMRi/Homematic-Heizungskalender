"""Kurzes manuelles Anzeigeskript im HSC-Mock, kein CCU-Zugriff."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "alarm_mock", "Tests/Alarmmeldungen-HSC/test_alarmmeldungen.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)
SOURCE = Path("Tools/Debug+Test/Test-Alarmmeldungen.hsc").read_text()
CODE = mock.compile_hsc(SOURCE)


class DebugTests(unittest.TestCase):
    def test_three_existing_alarm_variables_receive_exact_example_messages(self):
        env, _ = mock.environment(mock.NAMES[0])
        dom = env["dom"]
        dom.objects[mock.NAMES[1]] = mock.Alarm(mock.NAMES[1], dom)
        dom.objects["HK4-Alarm-Frostschutz"] = mock.Alarm("HK4-Alarm-Frostschutz", dom)
        other = mock.Alarm(mock.NAMES[2], dom, active=True, text="unverändert")
        dom.objects[other.name] = other
        messages = []
        env["WriteLine"] = messages.append
        exec(CODE, env)
        self.assertEqual(dom.writes, [
            (mock.NAMES[0], "DPInfo", "Protokollsicherung: Schreibfehler beim Dateiwechsel in Datei=HK-Log_2026-11-30.log"),
            (mock.NAMES[0], "State", True),
            (mock.NAMES[1], "DPInfo", "Open-Meteo: Nach 10 Versuchen keine verarbeitbaren Temperaturdaten erhalten."),
            (mock.NAMES[1], "State", True),
            ("HK4-Alarm-Frostschutz", "DPInfo", "Neue Frostschutzanforderung: HKG-Raum-UG-Raum 1;HKG-Raum-UG-Raum 2;HKG-Raum-UG-Büro. Beginn 2026-12-05 12:00:00, bis zur nächsten Prüfung ohne Frostbedarf."),
            ("HK4-Alarm-Frostschutz", "State", True),
        ])
        self.assertEqual(dom.updates, [1])
        self.assertEqual(messages, [
            "Test Skript: Alarm Protokollsicherung gesetzt.",
            "Test Skript: Alarm Außentemperatur gesetzt.",
            "Test Skript: Alarm Frostschutz mit drei Beispielräumen gesetzt.",
        ])
        self.assertEqual(dom.creations, [])
        self.assertEqual(other.text, "unverändert")
        self.assertTrue(other.active)

    def test_short_script_documents_init_prerequisite_and_has_no_guard_framework(self):
        self.assertIn("Alarmmeldungen-Init", SOURCE)
        self.assertIn("HK-Init-Skript 4_Frostschutz.hsc", SOURCE)
        self.assertNotIn("Ende 2026-", SOURCE)
        self.assertIn("Manuell ausführen", SOURCE)
        code = "\n".join(line for line in SOURCE.splitlines() if line and not line.startswith("!//"))
        self.assertEqual(len(code.splitlines()), 14)
        for forbidden in ("if (", "foreach", "CreateObject", "system.Exec", "anzahlTestAlarme", "HK-Addon-Prefix"):
            self.assertNotIn(forbidden, code)


if __name__ == "__main__":
    unittest.main()
