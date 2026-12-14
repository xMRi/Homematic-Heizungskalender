"""Ausführung der echten Skript-4-Quelle im begrenzten Mock, kein CCU-Test."""
import importlib.util
import re
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("hsc", "Tests/HS-Frostschutz/hsc_mock.py")
hsc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(hsc)
Text = hsc.Text


class Point(hsc.mock.DP):
    def State(self, *args):
        value = super().State(*args)
        return Number(value) if isinstance(value, (int, float)) else value

    def ValueType(self):
        return 3


class Number(float):
    def ToFloat(self):
        return float(self)


class TemperatureVariable(Point):
    def IsTypeOf(self, type_id):
        return type_id == "VARDP"

    def ValueType(self):
        return 4

    def ValueSubType(self):
        return 0


class Alarm(Point):
    def ValueType(self):
        return 1

    def ValueSubType(self):
        return 2

    def DPInfo(self, text):
        self.message = text


class Dom(hsc.mock.Dom):
    def GetObject(self, name):
        if name == "":
            raise AssertionError("Objektzugriff mit leerem Sensornamen")
        return super().GetObject(name)


class System:
    def Date(self):
        return Text("2026-12-05 12:00:00")


def plan(temps, old="", statuses=None, modes=None, listing=None, prefix="", logging=True,
         alarm=True, missing=(), empty=(), threshold=None, nonchannel=(), numeric=()):
    writes = []
    objects = {}
    statuses, modes = statuses or {}, modes or {}
    for name, temp in temps.items():
        room = prefix + "HKG-Raum-" + name
        sensor = "" if name in empty else "Sensor-" + name
        objects[room] = Point(writes, room, Text(
            f"{statuses.get(name, 0)};{modes.get(name, 'HS')};SW;20/12;60;0;{sensor};Aktor"))
        if temp is not None and sensor:
            param, value = temp if isinstance(temp, tuple) else ("ACTUAL_TEMPERATURE", temp)
            if name in numeric:
                objects[sensor] = TemperatureVariable(writes, sensor, value)
            elif name in nonchannel:
                objects[sensor] = hsc.Variable(writes, sensor, Text(value))
                objects[sensor].ValueType = lambda: 3
            else:
                objects[sensor] = hsc.Channel(sensor, Point(writes, sensor, value))
                objects[sensor].points = {param: Point(writes, sensor, value)}
    for name, value in (("HK4-Frostschutz", Text(old)), ("HK4-Log", Text("")),
                        ("HK4-Logging", logging), ("HK2-HKG-Liste", Text(listing if listing is not None
                         else ";".join(prefix + "HKG-Raum-" + n for n in temps)))):
        if name not in missing:
            objects[prefix + name] = Point(writes, prefix + name, value)
    alarm_obj = Alarm(writes, prefix + "HK-Alarm-Frostschutz", False)
    if alarm:
        objects[prefix + "HK-Alarm-Frostschutz"] = alarm_obj
    if alarm == "wrong_type":
        alarm_obj.ValueType = lambda: 3
    if alarm == "wrong_subtype":
        alarm_obj.ValueSubType = lambda: 3
    dom = Dom(objects)
    dom.RTUpdate = lambda value: None
    source = Path("Skripte/HK-Skript 4_Frostschutz.hsc").read_text()
    if threshold is not None:
        source, count = re.subn(r"\breal\s+fsGrenze\s*=\s*[-+]?\d+(?:\.\d+)?\s*;",
                               f"real fsGrenze={float(threshold)};", source)
        assert count == 1, "Genau eine Kopfdeklaration real fsGrenze erwartet"
    source = source.replace('string vrp="";', 'string vrp=testPrefix;')
    env = dict(dom=dom, system=System(), Text=Text, Time=hsc.Time,
               ivtString=3, ivtBinary=1, istAlarm=2, OT_CHANNEL="CHANNEL",
               OT_VARDP="VARDP", ivtFloat=4, istGeneric=0,
               testPrefix=Text(prefix), WriteLine=lambda value: None)
    exec(hsc.compile_hsc(source), env)
    return env, writes, alarm_obj


class FrostschutzTests(unittest.TestCase):
    def test_nonchannel_sensor_diagnosed_and_old_request_removed_once(self):
        env, writes, alarm = plan(dict(A=3), nonchannel=("A",), old="HKG-Raum-A")
        self.assertEqual(env["fsNeu"], "")
        logs = [value for name, value in writes if name == "HK4-Log"]
        self.assertEqual(logs, ["HKG-Raum-A: Temperaturquelle ist weder Gerätekanal noch Systemvariable vom Typ Zahl",
                                "Frostschutzanforderung entfallen: HKG-Raum-A"])
        self.assertFalse(alarm.value)
        self.assertFalse(any(name == "Sensor-A" for name, value in writes))

    def test_numeric_system_variable_is_read_only_and_uses_same_threshold(self):
        env, writes, _ = plan(dict(A=6.9, B=7, C=0), numeric=("A", "B", "C"))
        self.assertEqual(env["fsNeu"], "HKG-Raum-A")
        self.assertFalse(any(name.startswith("Sensor-") for name, value in writes))

    def test_empty_sensor_without_request_has_completion_without_sensor_diagnostic(self):
        env, writes, alarm = plan(dict(A=3), empty=("A",))
        self.assertEqual(env["fsNeu"], "")
        self.assertFalse(alarm.value)
        self.assertEqual([value for name, value in writes if name == "HK4-Log"],
                         ["Frostschutzprüfung abgeschlossen: kein Frostbedarf. Zeitpunkt " + System().Date()])
        self.assertTrue(all(name in ("HK4-Frostschutz", "HK4-Log") for name, value in writes))

    def test_quiet_warm_and_unchanged_cold_runs_each_write_dated_completion(self):
        for temp, old, message in (
                (8, "", "Frostschutzprüfung abgeschlossen: kein Frostbedarf. Zeitpunkt "),
                (3, "HKG-Raum-A", "Frostschutzprüfung abgeschlossen: Frostbedarf unverändert: HKG-Raum-A. Zeitpunkt ")):
            env, writes, alarm = plan(dict(A=temp), old=old)
            for repeat in range(2):
                with self.subTest(temp=temp, repeat=repeat):
                    if repeat:
                        source = Path("Skripte/HK-Skript 4_Frostschutz.hsc").read_text()
                        exec(hsc.compile_hsc(source), env)
                    self.assertEqual([value for name, value in writes if name == "HK4-Log"],
                                     [message + System().Date()] * (repeat + 1))
                    self.assertFalse(alarm.value)
                    self.assertEqual(env["fsNeu"], old)

    def test_quiet_runs_without_logging_or_log_objects_remain_silent(self):
        for temp, old in ((8, ""), (3, "HKG-Raum-A")):
            for logging, missing in ((False, ()), (True, ("HK4-Log",)),
                                     (True, ("HK4-Logging",))):
                with self.subTest(temp=temp, logging=logging, missing=missing):
                    _, writes, _ = plan(dict(A=temp), old=old, logging=logging, missing=missing)
                    self.assertFalse(any(name == "HK4-Log" for name, value in writes))

    def test_new_start_and_alarm_error_logs_are_not_overwritten(self):
        start = ("Neue Frostschutzanforderung: HKG-Raum-A (3.0 Grad). Beginn "
                 + System().Date() + ", bis zur nächsten Prüfung ohne Frostbedarf.")
        for alarm, expected in ((True, [start]),
                                (False, [start, "HK-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"]),
                                ("wrong_type", [start, "HK-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"]),
                                ("wrong_subtype", [start, "HK-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"])):
            with self.subTest(alarm=alarm):
                _, writes, _ = plan(dict(A=3), alarm=alarm)
                self.assertEqual([value for name, value in writes if name == "HK4-Log"], expected)

    def test_empty_sensor_removes_old_request_with_one_removal_log(self):
        env, writes, alarm = plan(dict(A=3), empty=("A",), old="HKG-Raum-A")
        self.assertEqual(env["fsNeu"], "")
        self.assertIn(("HK4-Frostschutz", ""), writes)
        logs = [value for name, value in writes if name == "HK4-Log"]
        self.assertEqual(logs, ["Frostschutzanforderung entfallen: HKG-Raum-A"])
        self.assertNotIn("Temperaturquelle fehlt", ";".join(logs))
        self.assertFalse(alarm.value)
        self.assertTrue(all(name in ("HK4-Frostschutz", "HK4-Log")
                            for name, value in writes))

    def test_configured_invalid_sensors_keep_diagnostics(self):
        for temp, diagnostic in (
                (None, "Temperaturquelle fehlt"),
                (("STATE", 3), "Temperaturdatenpunkt fehlt"),
                (0, "Temperaturwert 0 wird nicht als Frostbedarf verwendet")):
            with self.subTest(temp=temp):
                env, writes, alarm = plan(dict(A=temp))
                self.assertEqual(env["fsNeu"], "")
                logs = [value for name, value in writes if name == "HK4-Log"]
                self.assertEqual(len(logs), 1)
                self.assertIn(diagnostic, logs[0])
                self.assertIn("HKG-Raum-A", logs[0])
                self.assertFalse(alarm.value)
                self.assertTrue(all(name in ("HK4-Frostschutz", "HK4-Log")
                                    for name, value in writes))

    def test_threshold_sensor_fallback_and_status_independence(self):
        env, writes, _ = plan(dict(A=6.9, B=7, C=0, D=None, E=("TEMPERATURE", -2)), statuses={"A": 1})
        self.assertEqual(env["fsNeu"], "HKG-Raum-A;HKG-Raum-E")
        self.assertTrue(all(name in ("HK4-Frostschutz", "HK4-Log", "HK-Alarm-Frostschutz")
                            for name, value in writes))

    def test_local_seven_degree_boundaries_new_and_existing_requests(self):
        for temp in (-2, 0, 4.9, 5, 6, 6.9, 7, 7.1):
            for existing in (False, True):
                with self.subTest(temp=temp, existing=existing):
                    required = temp != 0 and temp < 7
                    env, writes, alarm = plan(dict(A=temp),
                                             old="HKG-Raum-A" if existing else "")
                    self.assertEqual(env["fsNeu"], "HKG-Raum-A" if required else "")
                    self.assertIn(("HK4-Frostschutz", env["fsNeu"]), writes)
                    new_start = required and not existing
                    self.assertEqual(bool(alarm.value), new_start)
                    self.assertEqual(any(name == "HK-Alarm-Frostschutz"
                                         for name, value in writes), new_start)

    def test_alternative_head_threshold_new_and_existing_requests(self):
        for temp in (4.9, 5, 5.1, 6, 6.9, 7):
            for existing in (False, True):
                with self.subTest(temp=temp, existing=existing):
                    required = temp < 5
                    env, writes, alarm = plan(dict(A=temp), threshold=5.0,
                                             old="HKG-Raum-A" if existing else "")
                    self.assertEqual(env["fsNeu"], "HKG-Raum-A" if required else "")
                    self.assertIn(("HK4-Frostschutz", env["fsNeu"]), writes)
                    new_start = required and not existing
                    self.assertEqual(bool(alarm.value), new_start)
                    self.assertEqual(any(name == "HK-Alarm-Frostschutz"
                                         for name, value in writes), new_start)

    def test_groups_exact_names_prefix_dedup_and_metacharacters(self):
        prefix = "P-'$()<&"
        listing = prefix + "HKG-Raum-A+" + prefix + "HKG-Raum-A;" + prefix + "HKG-Raum-AA"
        env, _, _ = plan(dict(A=3, AA=7), prefix=prefix, listing=listing)
        self.assertEqual(env["fsNeu"], prefix + "HKG-Raum-A")

    def test_invalid_and_warm_remove_previous_request(self):
        env, _, _ = plan(dict(A=7, B=3, C=None, D=2), modes={"B": "H"}, empty=("D",),
                         old="HKG-Raum-A;HKG-Raum-B;HKG-Raum-C;HKG-Raum-D;Ghost")
        self.assertEqual(env["fsNeu"], "")

    def test_only_new_starts_alarm_and_logging_independent(self):
        for logging in (False, True):
            env, writes, alarm = plan(dict(A=3), old="HKG-Raum-A", logging=logging)
            self.assertFalse(alarm.value)
            self.assertEqual(env["fsNeu"], "HKG-Raum-A")
            self.assertFalse(any(name == "HK-Alarm-Frostschutz" for name, value in writes))
        for missing in ((), ("HK4-Logging",), ("HK4-Log",)):
            env, _, _ = plan(dict(A=3), alarm=False, missing=missing)
            self.assertEqual(env["fsNeu"], "HKG-Raum-A")

    def test_new_alarm_has_temperature(self):
        _, _, alarm = plan(dict(A=3))
        self.assertTrue(alarm.value)
        self.assertIn("3", alarm.message)

    def test_wrong_alarm_type_does_not_abort_and_multiple_starts_collected(self):
        for alarm in (False, "wrong_type", "wrong_subtype"):
            env, _, alarm_obj = plan(dict(A=2, B=4), alarm=alarm)
            self.assertEqual(env["fsNeu"], "HKG-Raum-A;HKG-Raum-B")
            self.assertFalse(alarm_obj.value)
        _, _, alarm_obj = plan(dict(A=2, B=4))
        self.assertIn("HKG-Raum-A", alarm_obj.message)
        self.assertIn("HKG-Raum-B", alarm_obj.message)
        self.assertIn("2", alarm_obj.message)
        self.assertIn("4", alarm_obj.message)

    def test_logging_false_suppresses_native_log_not_requirement(self):
        env, writes, alarm = plan(dict(A=3, B=0), logging=False)
        self.assertEqual(env["fsNeu"], "HKG-Raum-A")
        self.assertTrue(alarm.value)
        self.assertFalse(any(name == "HK4-Log" for name, value in writes))

    def test_removed_warm_request_logged_without_alarm_or_off_claim(self):
        for logging in (True, False):
            env, writes, alarm = plan(dict(A=7), old="HKG-Raum-A", logging=logging)
            self.assertEqual(env["fsNeu"], "")
            logs = [value for name, value in writes if name == "HK4-Log"]
            self.assertEqual(bool(logs), logging)
            if logging:
                self.assertIn("HKG-Raum-A", ";".join(logs))
                self.assertRegex(";".join(logs), r"(?i)anforderung.*(beendet|entfällt|entfallen)")
                self.assertNotIn("Heizung Aus", ";".join(logs))
            self.assertFalse(any(name == "HK-Alarm-Frostschutz" for name, value in writes))


def switch3(status=0, requests="HKG-Raum-A", entries="", mode="HS", night=False, listing=None,
            mixed=False, missing=(), missing_dp=(), logging=False, variable=False):
    writes = []
    room = "HKG-Raum-A"
    fields = "Sensor;Aktor" if mode == "HS" else "Aktor"
    objects = {room: Point(writes, room, Text(f"{status};{mode};SW;20/12;60;0;{fields}")),
               "Sensor": hsc.mock.Channel({"STATE": Point(writes, "Sensor", 0)}),
               "Aktor": hsc.mock.Channel({"STATE": Point(writes, "Aktor", status == 1),
                                          "SET_POINT_TEMPERATURE": Point(writes, "Aktor", 12)})}
    if variable:
        objects["Aktor"] = hsc.Variable(writes, "Aktor", 1 if status == 1 else 0)
    if mixed:
        objects[room].value = Text(str(objects[room].value) + ";Variable;Alarmziel")
        objects["Variable"] = hsc.Variable(writes, "Variable", status in (1, 3))
        objects["Alarmziel"] = hsc.AlarmVariable(writes, "Alarmziel", status in (1, 3))
    for name in missing:
        objects.pop(name, None)
    for name in missing_dp:
        objects[name].points = {}
    if requests is not None:
        objects["HK4-Frostschutz"] = Point(writes, "HK4-Frostschutz", Text(requests))
    dom = hsc.mock.Dom(objects)
    source = Path("Skripte/HK-Skript 3.hsc").read_text()
    read = source[source.index('object objFrostschutz='):source.index('string AktAktor;')]
    source = read + source[source.index('string RVNListe = VarNamen.Replace'):]
    env = dict(dom=dom, Text=Text, Time=hsc.Time, int=int, system=hsc.System(),
               VarNamen=Text(room if listing is None else listing),
               SListe=Text(entries), NOW=3600 if night else 1200, vrp=Text(""),
               log=logging, logObj=Point(writes, "Log", Text("")), DEBUG=False,
               OT_VARDP="VARDP", OT_ALARMDP="ALARMDP",
               WriteLine=lambda value: None, GTStandard=12,
               Flag_Hand_Grundtemp=night, Flag_Hand_Temp=False, AGFParamIP=Text("SET_POINT_TEMPERATURE"))
    # Uninitialisierte HSC-Strings haben den leeren Wert, nicht Python None.
    source = source.replace('string  RVNListeAn;', 'string RVNListeAn="";')
    exec(hsc.compile_hsc(source), env)
    return writes, objects, env


class Skript3Tests(unittest.TestCase):
    def test_mixed_frost_targets_and_individual_failures(self):
        for missing, missing_dp in (((), ()), (("Aktor",), ()), ((), ("Aktor",)),
                                    (("Variable",), ())):
            for status in (0, 2):
                with self.subTest(missing=missing, missing_dp=missing_dp, status=status):
                    writes, objects, _ = switch3(status=status, mixed=True, missing=missing,
                                                 missing_dp=missing_dp, logging=True)
                    self.assertIn(("Alarmziel", 1), writes)
                    if "Variable" not in missing:
                        self.assertIn(("Variable", 1), writes)
                    if "Aktor" not in missing + missing_dp:
                        self.assertIn(("Aktor", 1), writes)
                    self.assertFalse(any(name == "Sensor" for name, value in writes))
                    self.assertTrue(objects["HKG-Raum-A"].State().startswith("1;"))
                    logs = ";".join(value for name, value in writes if name == "Log")
                    if missing:
                        self.assertIn("Objekt existiert nicht", logs)
                    if missing_dp:
                        self.assertIn("Datenpunkt STATE nicht vorhanden", logs)

    def test_mixed_calendar_or_frost_all_removal_combinations(self):
        active = hsc.entry("HKG-Raum-A", start=0, end=7200)
        expired = hsc.entry("HKG-Raum-A", start=0, end=1200)
        for frost in (False, True):
            for entries in ("", expired, active):
                for night in (False, True):
                    with self.subTest(frost=frost, entries=entries, night=night):
                        writes, objects, _ = switch3(status=1, mixed=True, night=night,
                            requests="HKG-Raum-A" if frost else "", entries=entries)
                        required = frost or entries == active
                        self.assertTrue(objects["HKG-Raum-A"].State().startswith(
                            "1;" if required else "0;"))
                        for target in ("Aktor", "Variable", "Alarmziel"):
                            if required:
                                self.assertNotIn((target, 0), writes)
                            else:
                                self.assertIn((target, 0), writes)
                        self.assertFalse(any(name == "Sensor" for name, value in writes))

    def test_active_and_permanent_status_not_rewritten_by_frost(self):
        for status in (1, 3):
            writes, objects, _ = switch3(status=status, mixed=True)
            self.assertEqual(writes, [])
            self.assertTrue(objects["HKG-Raum-A"].State().startswith(f"{status};"))

    def test_normal_calendar_modes_and_fallback_with_missing_hk4(self):
        active = hsc.entry("HKG-Raum-A", start=0, end=2400)
        for mode, variable in (("H", False), ("S", False), ("HS", False), ("S", True)):
            with self.subTest(mode=mode, variable=variable):
                writes, objects, env = switch3(requests=None, mode=mode, entries=active,
                                               variable=variable)
                self.assertIn(("Aktor", 20 if mode == "H" else 1), writes)
                self.assertEqual(env["FrostschutzListe"], "")
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("1;"))
                writes, objects, _ = switch3(status=1, requests=None, mode=mode, variable=variable)
                self.assertIn(("Aktor", 12 if mode == "H" else 0), writes)
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("0;"))

    def test_groups_dedup_exact_lookup_with_missing_hk4(self):
        active = hsc.entry("HKG-Raum-A", start=0, end=2400)
        writes, _, env = switch3(requests=None, entries=active,
                                listing="HKG-Raum-AA+HKG-Raum-A;HKG-Raum-A")
        self.assertEqual(env["RaumAktorenListe"].count("\tHKG-Raum-A#"), 1)
        self.assertEqual(writes.count(("Aktor", 1)), 1)
        writes, _, _ = switch3(requests=None, entries=hsc.entry("HKG-Raum-AA", end=2400))
        self.assertNotIn(("Aktor", 1), writes)

    def test_frost_without_calendar_status_0_and_2_and_sensor_never_actor(self):
        for status in (0, 2):
            writes, objects, env = switch3(status=status)
            self.assertIn(("Aktor", 1), writes)
            self.assertTrue(objects["HKG-Raum-A"].State().startswith("1;"))
            self.assertFalse(any(name == "Sensor" for name, value in writes))
            self.assertIn("HKG-Raum-A;", env["RVNListeAn"])

    def test_status_3_preserved_and_night_does_not_switch_off(self):
        for status in (0, 1, 2, 3):
            writes, objects, _ = switch3(status=status, night=True)
            self.assertFalse(any(name == "Aktor" and value == 0 for name, value in writes))
            if status == 3:
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("3;"))

    def test_invalid_non_hs_missing_empty_and_prefix_requests(self):
        for mode in ("H", "S"):
            writes, _, env = switch3(mode=mode)
            self.assertEqual(writes, [])
            self.assertEqual(env["RVNListeAn"], "")
        for requests in (None, "", "HKG-Raum-AA", "Ghost"):
            writes, _, env = switch3(requests=requests)
            self.assertNotIn(("Aktor", 1), writes)
            self.assertEqual(env["RVNListeAn"], "")

    def test_invalid_requests_do_not_suppress_calendar_off(self):
        expired = hsc.entry("HKG-Raum-A", start=0, end=1200)
        for mode, requests in (("HS", "Ghost;HKG-Raum-AA"),
                               ("H", "HKG-Raum-A"), ("S", "HKG-Raum-A")):
            with self.subTest(mode=mode, requests=requests):
                writes, objects, _ = switch3(status=1, mode=mode,
                                             requests=requests, entries=expired)
                self.assertIn(("Aktor", 12 if mode == "H" else 0), writes)
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("0;"))

    def test_unconfigured_request_does_not_switch(self):
        writes, objects, env = switch3(listing="Ghost", status=1)
        self.assertEqual(writes, [])
        self.assertEqual(env["RVNListeAn"], "")
        self.assertTrue(objects["HKG-Raum-A"].State().startswith("1;"))

    def test_duplicate_frost_requests_do_not_repeat_control_writes(self):
        for status in (0, 1, 2, 3):
            with self.subTest(status=status):
                writes, _, env = switch3(status=status, mixed=True,
                    requests=";HKG-Raum-A;;Ghost;HKG-Raum-A;HKG-Raum-AA;")
                for target in ("Aktor", "Variable", "Alarmziel"):
                    self.assertEqual(writes.count((target, 1)), int(status in (0, 2)))
                self.assertEqual(env["RVNListeAn"], "HKG-Raum-A;")

    def test_new_permanent_off_during_frost_avoids_off_on_cycle(self):
        command = hsc.entry("HKG-Raum-A", start=1200, end=2400, sd=-1)
        for status in (0, 1, 3):
            with self.subTest(status=status):
                writes, objects, _ = switch3(status=status, mixed=True, entries=command)
                for target in ("Aktor", "Variable", "Alarmziel"):
                    self.assertNotIn((target, 0), writes)
                    self.assertEqual(writes.count((target, 1)), int(status == 0))
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("1;"))
                writes, objects, _ = switch3(status=1, mixed=True, requests="")
                for target in ("Aktor", "Variable", "Alarmziel"):
                    self.assertIn((target, 0), writes)
                self.assertTrue(objects["HKG-Raum-A"].State().startswith("0;"))

    def test_new_permanent_off_without_frost_is_unchanged(self):
        command = hsc.entry("HKG-Raum-A", start=1200, end=2400, sd=-1)
        for status in (0, 1, 3):
            writes, objects, _ = switch3(status=status, requests="", entries=command)
            self.assertIn(("Aktor", 0), writes)
            self.assertTrue(objects["HKG-Raum-A"].State().startswith("2;"))

    def test_removed_frost_with_empty_calendar_switches_off(self):
        writes, objects, _ = switch3(status=1, requests="")
        self.assertIn(("Aktor", 0), writes)
        self.assertTrue(objects["HKG-Raum-A"].State().startswith("0;"))

    def test_calendar_or_frost(self):
        active = hsc.entry("HKG-Raum-A", start=0, end=2400)
        expired = hsc.entry("HKG-Raum-A", start=0, end=1200)
        for requests, entries in (("", active), ("HKG-Raum-A", expired)):
            writes, objects, _ = switch3(status=1, requests=requests, entries=entries)
            self.assertNotIn(("Aktor", 0), writes)


if __name__ == "__main__":
    unittest.main()
