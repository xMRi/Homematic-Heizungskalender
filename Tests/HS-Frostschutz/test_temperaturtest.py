"""Echte manuelle Testkopie im begrenzten HSC-Mock, kein CCU-Laufzeittest."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "frostschutz", "Tests/HS-Frostschutz/test_frostschutz.py")
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
SOURCE = Path("Tools/Debug+Test/Test-HK4-Frostschutzbedarf.hsc").read_text()
TARGET = "HKG-Raum-UG-Raum-1"


class Channel(base.hsc.mock.Channel):
    def IsTypeOf(self, type_id):
        return type_id == "CHANNEL"


def run(temps, old=""):
    writes, output, objects = [], [], {}
    for room, temp in temps.items():
        sensor = "Sensor-" + room
        objects[room] = base.Point(writes, room, base.Text(
            "0;HS;SW;20/12;60;0;" + sensor + ";Aktor"))
        if temp is not None:
            points = {} if temp == "missing_dp" else {
                "ACTUAL_TEMPERATURE": base.Point(writes, sensor, temp)}
            objects[sensor] = Channel(points)
    for name, value in (("HK4-Frostschutz", base.Text(old)),
                        ("HK2-HKG-Liste", base.Text(";".join(temps))),
                        ("HK4-Log", base.Text("")), ("HK4-Logging", True)):
        objects[name] = base.Point(writes, name, value)
    alarm = base.Alarm(writes, "HK4-Alarm-Frostschutz", False)
    objects["HK4-Alarm-Frostschutz"] = alarm
    dom = base.Dom(objects)
    dom.RTUpdate = lambda value: None
    env = dict(dom=dom, system=base.System(), Text=base.Text, Time=base.hsc.Time,
               ivtString=3, ivtBinary=1, istAlarm=2, OT_CHANNEL="CHANNEL",
               WriteLine=output.append)
    exec(base.hsc.compile_hsc(SOURCE), env)
    if any(name not in ("HK4-Frostschutz", "HK4-Log", "HK4-Alarm-Frostschutz")
           for name, value in writes):
        raise AssertionError("Schreibzugriff außerhalb der Skript-4-Ausgaben: " + repr(writes))
    return env, writes, output, alarm, objects


class TemperaturtestTests(unittest.TestCase):
    def test_full_logic_matches_productive_source_except_test_override(self):
        productive = Path("Skripte/HK-Skript 4_Frostschutz.hsc").read_text()
        # Die manuelle Testkopie behält ihre eigene feste 5-Grad-Schwelle.
        productive = productive.replace("Ab fsGrenze entfällt", "Ab 5 Grad entfällt")
        productive = productive.replace("(fsIst<fsGrenze)", "(fsIst<5.0)")
        start = "!// Eingänge und Ausgaben:"
        override_start = SOURCE.index("      if (fsRaum==testRaum)")
        override_end = SOURCE.index("      !// 0 gilt", override_start)
        without_override = SOURCE[:override_start] + SOURCE[override_end:]
        self.assertEqual(without_override[without_override.index(start):],
                         productive[productive.index(start):])

    def test_simulated_target_real_other_rooms_and_only_hk4_writes(self):
        warm, cold, similar = "HKG-Raum-Warm", "HKG-Raum-Kalt", TARGET + "0"
        env, writes, output, alarm, objects = run(
            {TARGET: 16.6, warm: 12, cold: 3.1, similar: 16.6},
            old=warm + ";" + cold)
        self.assertEqual(env["fsNeu"], TARGET + ";" + cold)
        self.assertIn(("HK4-Frostschutz", TARGET + ";" + cold), writes)
        self.assertTrue(alarm.value)
        self.assertIn(TARGET + " (2.4 Grad)", alarm.message)
        self.assertNotIn(cold, alarm.message)
        self.assertIn(("HK4-Log", alarm.message), writes)
        self.assertIn(("HK4-Log", "Frostschutzanforderung entfallen: " + warm), writes)
        self.assertTrue(any("echte Sensortemperatur 16.6 Grad, intern simuliert 2.4 Grad"
                            in line for line in output))
        self.assertEqual(objects["Sensor-" + TARGET].DPByHssDP(
            "ACTUAL_TEMPERATURE").State(), 16.6)
        self.assertTrue(objects[TARGET].State().startswith("0;"))

    def test_missing_sensor_or_dp_never_fakes_start(self):
        for temp, diagnostic in ((None, "Temperaturquelle fehlt"),
                                 ("missing_dp", "Temperaturdatenpunkt fehlt")):
            with self.subTest(temp=temp):
                env, writes, output, alarm, _ = run({TARGET: temp})
                self.assertEqual(env["fsNeu"], "")
                self.assertFalse(alarm.value)
                self.assertIn(TARGET + ": " + diagnostic, output)
                self.assertFalse(any("intern simuliert" in line for line in output))


if __name__ == "__main__":
    unittest.main(verbosity=2)
