"""Echte manuelle HK4-Initialisierung im Metadatenmock, kein CCU-Test."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("alarm", "Tests/Alarmmeldungen-HSC/test_alarmmeldungen.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)
SOURCE = Path("Skripte/HK-Init-Skript 4_Frostschutz.hsc").read_text()
NAMES = ("HK4-Frostschutz", "HK4-Alarm-Frostschutz", "HK4-Log", "HK4-Logging")


def environment(prefix=""):
    env, _ = mock.environment("unused", present=False)
    env.update(ivtString=3, istChar8859=20, istBool=3, testPrefix=mock.Text(prefix))
    code = mock.compile_hsc(SOURCE.replace('string vrp="";', 'string vrp=testPrefix;'))
    return env, code


class InitTests(unittest.TestCase):
    def test_seven_metadata_lists_are_positionally_aligned(self):
        env, code = environment()
        exec(code, env)
        expected = {
            "nm": list(NAMES),
            "tp": ["string", "alarm", "string", "boolean"],
            "vl": ["", "0", "", "1"],
            "vu": ["", "", "", ""],
            "wr": ["", "Kein Alarm+Alarm", "", "Aus+Ein"],
            "pr": ["0", "0", "1", "0"],
        }
        for field in ("nm", "be", "tp", "vl", "vu", "wr", "pr"):
            with self.subTest(field=field):
                values = env[field].split(";")
                self.assertEqual(len(values), 4)
                if field in expected:
                    self.assertEqual(values, expected[field])
                else:
                    self.assertTrue(all(values))
        for name, labels in ((NAMES[1], ("Kein Alarm", "Alarm")),
                             (NAMES[3], ("Aus", "Ein"))):
            obj = env["dom"].objects[name]
            self.assertEqual(obj.settings["ValueName0"], labels[0])
            self.assertEqual(obj.settings["ValueName1"], labels[1])

    def test_exact_four_types_defaults_and_archive(self):
        env, code = environment()
        exec(code, env)
        dom = env["dom"]
        self.assertEqual(set(dom.objects), set(NAMES))
        self.assertEqual(dom.creations, [27, 28, 27, 27])
        for name, value, subtype in zip(NAMES, ("", False, "", True), (20, 2, 20, 3)):
            obj = dom.objects[name]
            self.assertEqual(obj.State(), value)
            self.assertEqual(obj.ValueSubType(), subtype)
            self.assertEqual(obj.ValueType(), 3 if subtype == 20 else 1)
            self.assertEqual(obj.settings["DPArchive"], name == "HK4-Log")
        self.assertTrue(dom.objects[NAMES[1]].armed)

    def test_existing_objects_including_active_alarm_are_untouched(self):
        env, code = environment("P-';$()<&")
        dom = env["dom"]
        for name in NAMES:
            name = env["testPrefix"] + name
            dom.objects[name] = mock.Alarm(name, dom, active=True, text="Bestand", value_type=99)
        exec(code, env)
        self.assertEqual(dom.writes, [])
        self.assertEqual(dom.creations, [])
        self.assertEqual(dom.updates, [])
        self.assertTrue(all(obj.active and obj.text == "Bestand" for obj in dom.objects.values()))

    def test_no_old_activation_variable_and_shared_alarm_init_without_hk4(self):
        self.assertNotIn("HK2-Frostschutz-Aktiv", Path("Skripte/HK-Init-Skript 2+3.hsc").read_text())
        env, _ = mock.environment("unused", present=False)
        exec(mock.INIT_CODE, env)
        self.assertEqual(set(env["dom"].objects), set(mock.INIT_NAMES))
        self.assertNotIn("HK4-Alarm-Frostschutz", env["dom"].objects)


if __name__ == "__main__":
    unittest.main()
