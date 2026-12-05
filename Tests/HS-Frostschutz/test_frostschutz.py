"""Begrenzter Mock extrahierter produktiver HSC-Blöcke, kein CCU-Test."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "schalterfolg", "Tests/Skript3-Schalterfolg/test_schalterfolg.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)
spec_shared = importlib.util.spec_from_file_location(
    "hsc_mock", "Tests/HS-Frostschutz/hsc_mock.py")
shared = importlib.util.module_from_spec(spec_shared)
spec_shared.loader.exec_module(shared)
Text, Time = shared.Text, shared.Time
SOURCE2 = Path("Skripte/HK-Skript 2.hsc").read_text()
PLANNER = SOURCE2.split("!// HS-Frostschutzplanung:", 1)[1].split(
    "!// Ende HS-Frostschutzplanung", 1)[0]
PLANNER = PLANNER.split("\n", 1)[1]
FLAG2 = SOURCE2.split("boolean FrostschutzAktiv=false;", 1)[1].split(
    "integer maxVorlauf", 1)[0]
CODE2 = shared.compile_hsc("boolean FrostschutzAktiv=false;" + FLAG2 + PLANNER)
SOURCE3 = mock.SOURCE
FALLBACK, NIGHT = shared.FALLBACK, shared.NIGHT


class Number(float):
    def ToFloat(self):
        return float(self)


class Point(mock.DP):
    def State(self, *args):
        value = super().State(*args)
        return Number(value) if isinstance(value, (float, int)) else value


class Alarm(Point):
    def __init__(self, writes, valid=True):
        super().__init__(writes, "Alarm", False)
        self.valid, self.messages = valid, []
        self.value_type = 1

    def ValueType(self):
        return self.value_type

    def ValueSubType(self):
        return 2 if self.valid else 3

    def DPInfo(self, text):
        self.messages.append(text)


class EmptySensorTrap:
    def DPByHssDP(self, param):
        raise RuntimeError("Gezielter Mock: Datenpunktzugriff nach leerem Sensornamen")


class Dom(mock.Dom):
    def GetObject(self, name):
        if name == "":
            self.lookups.append(name)
            return EmptySensorTrap()
        return super().GetObject(name)

    def RTUpdate(self, value):
        self.updates.append(value)


def plan(temps, flag=True, old="", now=1700000000, prefix="", modes=None,
         alarm=True, listing=None, at=-4.0, statuses=None, normal="", empty_sensors=()):
    writes = []
    objects = {}
    modes = modes or {}
    statuses = statuses or {}
    for name, temp in temps.items():
        room = prefix + "HKG-Raum-" + name
        sensor = "" if name in empty_sensors else "Sensor-" + name
        objects[room] = Point(writes, room, Text(
            f"{statuses.get(name, 0)};{modes.get(name, 'HS')};SW;20/12;60;0;{sensor};Aktor-{name}"))
        if temp is not None and sensor:
            param, value = temp if isinstance(temp, tuple) else ("ACTUAL_TEMPERATURE", temp)
            objects["Sensor-" + name] = mock.Channel({param: Point([], "Sensor", value)})
    if flag is not None:
        objects[prefix + "HK2-Frostschutz-Aktiv"] = Point([], "Flag", flag)
    alarm_obj = Alarm(writes, alarm != "wrong")
    alarm_obj.value_type = 2 if alarm == "wrong_type" else 1
    if alarm is not None:
        objects[prefix + "HK2-Alarm-Frostschutz"] = alarm_obj
    dom = Dom(objects)
    dom.updates = []
    log_history = []
    debug_history = []
    env = dict(dom=dom, vrp=Text(prefix), NOW=now, SchaltListeAlt=Text(old),
               SchaltListeNeu=Text(normal), FrostschutzSchwelle=5.0, FrostschutzDauer=3600,
               VarNamen=Text(listing if listing is not None else ";".join(
                   prefix + "HKG-Raum-" + name for name in temps)), AT=at,
               log=True, DEBUG=True, logObj=Point(log_history, "Log", Text("")),
               WriteLine=debug_history.append, ivtBinary=1, istAlarm=2,
               log_history=log_history, debug_history=debug_history,
               Text=Text, Time=Time, SkipEntry=mock.SkipEntry)
    exec(CODE2, env)
    return env, dom, alarm_obj, writes


def switch(sd=-4, status=2, now=600, end=1200, other="", mode="HS", flag=True):
    room = "HKG-Raum-Test"
    row = Text(f"{room};start;end;{sd};{Time(0)};{Time(end)};0.0;4.9")
    scenario = shared.Scenario({room: (status, mode,
                                ["Sensor", "Aktor"] if mode == "HS" else ["Aktor"])},
                               entries=[row] + [Text(x) for x in other.split("#") if x],
                               now=now, flag=flag)
    scenario.switch(room, row)
    return scenario.writes, scenario.env


class FrostschutzTests(unittest.TestCase):
    def test_prepared_lookup_prefix_groups_duplicates_and_missing_room(self):
        short, long, absent = "HKG-Raum-A", "HKG-Raum-AA", "HKG-Raum-Abwesend"
        rooms = {short: (0, "HS", ["Sensor-A", "Aktor-A"]),
                 long: (0, "HS", ["Sensor-AA", "Aktor-AA"]),
                 absent: (0, "HS", ["Sensor-Abwesend", "Aktor-Abwesend"])}
        scenario = shared.Scenario(rooms, now=600, flag=True,
            listing=f"{short}+{long};{short};{long}")
        prepared = scenario.env["RaumAktorenListe"]
        self.assertEqual(prepared, Text(f"\t{short}#Aktor-A\t{long}#Aktor-AA\t"))
        self.assertFalse(any("Sensor" in str(value) for value in prepared.Split("\t")))
        for name, actor in ((short, "Aktor-A"), (long, "Aktor-AA")):
            scenario.writes.clear()
            row = Text(f"{name};s;e;0;{Time(0)};{Time(1200)};0;20")
            scenario.switch(name, row)
            self.assertEqual(scenario.writes[0], (actor, 1))
            self.assertEqual(scenario.env["AktorenListe"], actor)
        scenario.writes.clear()
        row = Text(f"{absent};s;e;-4;{Time(0)};{Time(1200)};0;4.9")
        scenario.switch(absent, row)
        self.assertEqual(scenario.writes, [])
        self.assertNotIn(absent + ";", scenario.env["RVNListeAn"])
        self.assertFalse(any(str(value).startswith("Sensor") for value in scenario.dom.lookups))

    def test_upstream_prepared_actor_list_normal_modes(self):
        room = "HKG-Raum-Test"
        for mode in ("H", "S", "HS", "V"):
            actors = ["Sensor", "Aktor"] if mode == "HS" else ["Aktor"]
            row = Text(f"{room};s;e;0;{Time(0)};{Time(1200)};0;20")
            scenario = shared.Scenario({room: (0, mode, actors)},
                                       entries=[row], now=600, flag=False)
            if mode == "V":
                scenario.dom.objects["Aktor"] = shared.Point(scenario.writes, "Aktor", 0)
            scenario.switch(room, row)
            self.assertEqual(scenario.writes[0], ("Aktor", 20 if mode == "H" else 1))
            self.assertNotIn("Sensor", scenario.dom.lookups)
            scenario.writes.clear()
            scenario.env["RVNListeAn"] = Text("")
            exec(FALLBACK, scenario.env)
            self.assertEqual(scenario.writes[-1], ("Aktor", 12 if mode == "H" else 0))
            self.assertNotIn("Sensor", scenario.dom.lookups)

    def test_unconfigured_minus_four_and_deactivation_keep_calendar(self):
        room = "HKG-Raum-Test"
        row = Text(f"{room};s;e;-4;{Time(0)};{Time(1200)};0;4.9")
        scenario = shared.Scenario({room: (0, "HS", ["Sensor", "Aktor"])},
                                   entries=[row], now=600, flag=True)
        scenario.env["VarNamen"] = Text("HKG-Raum-Anderer")
        scenario.switch(room, row)
        self.assertEqual(scenario.writes, [])
        for calendar in (False, True):
            normal = Text(f"{room};s;e;0;{Time(0)};{Time(2000)};0;20")
            scenario = shared.Scenario({room: (1, "HS", ["Sensor", "Aktor"])},
                entries=[row] + ([normal] if calendar else []), now=600, flag=False)
            scenario.switch(room, row)
            if calendar:
                scenario.switch(room, normal)
            exec(FALLBACK, scenario.env)
            self.assertEqual(scenario.off(), [] if calendar else ["Aktor"])
            self.assertNotIn("Sensor", scenario.dom.lookups)

    def test_five_empty_sensor_fields_keep_normal_entries_and_only_real_cold_phase(self):
        empty = ["Leer" + str(i) for i in range(5)]
        temps = dict.fromkeys(empty, None)
        temps.update(Kalt=4.9, Warm=20)
        normal = "HKG-Raum-Normal;s;e;0;s;e;0;20#"
        env, dom, alarm, _ = plan(temps, empty_sensors=empty, normal=normal)
        self.assertTrue(env["SchaltListeNeu"].startswith(normal))
        rows = env["SchaltListeNeu"][len(normal):].strip("#").split("#")
        self.assertEqual(len(rows), 1)
        self.assertTrue(rows[0].startswith("HKG-Raum-Kalt;"))
        self.assertNotIn("", dom.lookups)
        self.assertEqual(len(alarm.messages), 1)
        self.assertIn("HKG-Raum-Kalt", alarm.messages[0])
        self.assertNotIn("Leer", alarm.messages[0])

    def test_empty_sensor_prefix_groups_and_deduplication(self):
        env, dom, alarm, _ = plan({"Leer": None, "Kalt": 4.9}, prefix="P-",
            empty_sensors=("Leer",),
            listing="P-HKG-Raum-Leer+P-HKG-Raum-Kalt;P-HKG-Raum-Leer;P-HKG-Raum-Kalt")
        self.assertEqual(dom.lookups.count("P-HKG-Raum-Leer"), 1)
        self.assertNotIn("", dom.lookups)
        self.assertEqual(env["SchaltListeNeu"].count(";-4;"), 1)
        self.assertEqual(len(alarm.messages), 1)

    def test_active_own_phase_with_empty_sensor_field_is_retained_before_guard(self):
        old = plan({"A": 4.9})[0]["SchaltListeNeu"]
        env, dom, alarm, _ = plan({"A": None}, empty_sensors=("A",), old=old, now=1700000300)
        self.assertEqual(env["SchaltListeNeu"], old)
        self.assertNotIn("", dom.lookups)
        self.assertEqual(alarm.messages, [])

    def test_later_cold_room_gets_independent_hour_and_alarm(self):
        now = 1700000000
        first = plan({"A": 4.9, "B": 20}, now=now)[0]["SchaltListeNeu"]
        env, dom, alarm, writes = plan({"A": 20, "B": -2}, old=first, now=now+900)
        second = env["SchaltListeNeu"]
        rows = {row.split(";")[0]: row for row in second.strip("#").split("#")}
        self.assertEqual(rows["HKG-Raum-A"] + "#", first)
        fields = rows["HKG-Raum-B"].split(";")
        self.assertEqual(fields[4:6], [str(Time(now+900)), str(Time(now+4500))])
        self.assertNotIn("Sensor-A", dom.lookups)
        self.assertIn("Sensor-B", dom.lookups)
        self.assertEqual(writes, [("Alarm", True)])
        self.assertEqual(dom.updates, [1])
        self.assertEqual(len(alarm.messages), 1)
        self.assertIn("HKG-Raum-B (-2.0 Grad)", alarm.messages[0])
        self.assertNotIn("HKG-Raum-A", alarm.messages[0])
        retained, dom, alarm, _ = plan({"A": 0, "B": None}, old=second, now=now+1800)
        self.assertEqual(retained["SchaltListeNeu"], second)
        self.assertFalse(any(str(x).startswith("Sensor-") for x in dom.lookups))
        self.assertEqual(alarm.messages, [])
        expired_a = plan({"A": 20, "B": None}, old=second, now=now+3600)[0]["SchaltListeNeu"]
        self.assertEqual(expired_a, rows["HKG-Raum-B"] + "#")
        self.assertEqual(plan({"A": 20, "B": 20}, old=second, now=now+4500)[0]["SchaltListeNeu"], "")
        renewed, _, alarm, _ = plan({"A": 20, "B": -2}, old=second, now=now+4500)
        fields = renewed["SchaltListeNeu"].strip("#").split(";")
        self.assertEqual(fields[4:6], [str(Time(now+4500)), str(Time(now+8100))])
        self.assertEqual(len(alarm.messages), 1)

    def test_phase_lookup_is_per_room_and_rejects_future_invalid_or_other_flags(self):
        now = 1700000000
        def row(name, start, end, sd=-4):
            return f"HKG-Raum-{name};{Time(start)};{Time(end)};{sd};{Time(start)};{Time(end)};-4.0;4.9#"
        for old in (row("B", now-300, now+3300),
                    row("A", now+300, now+3900), row("A", now+300, now-300),
                    row("A", now-300, now+3300, sd=-4.5),
                    row("A", now-300, now+3300, sd=0)):
            self.assertEqual(plan({"A": 20}, old=old, now=now)[0]["SchaltListeNeu"], "")
            fresh = plan({"A": 4.9}, old=old, now=now)[0]["SchaltListeNeu"]
            self.assertEqual(fresh.strip("#").split(";")[4:6],
                             [str(Time(now)), str(Time(now+3600))])
        own = row("A", now-300, now+3300)
        env, dom, _, _ = plan({"A": None}, old=own + own, now=now)
        self.assertEqual(env["SchaltListeNeu"], own)
        self.assertNotIn("Sensor-A", dom.lookups)

    def test_status_modes_configured_rooms_and_existing_calendar_preserved(self):
        normal = "HKG-Raum-Normal;s;e;0;s;e;0;20#"
        env, _, _, _ = plan({"A": 4.9, "B": 4.8}, statuses={"A": 2, "B": 3}, normal=normal)
        self.assertTrue(env["SchaltListeNeu"].startswith(normal))
        self.assertIn("HKG-Raum-A;", env["SchaltListeNeu"])
        self.assertIn("HKG-Raum-B;", env["SchaltListeNeu"])
        self.assertEqual(plan({"A": 4.9}, listing="HKG-Raum-Missing")[0]["SchaltListeNeu"], "")
        self.assertEqual(plan({"A": 4.9}, flag=False, normal=normal)[0]["SchaltListeNeu"], normal)
        old = plan({"A": 4.9})[0]["SchaltListeNeu"]
        for mode in ("H", "S", "V"):
            self.assertEqual(plan({"A": 4.9}, modes={"A": mode}, old=old)[0]["SchaltListeNeu"], "")
        self.assertEqual(plan({"A": 4.9}, old=old, listing="")[0]["SchaltListeNeu"], "")

    def test_calendar_minus_four_is_defensively_excluded(self):
        # Enger ausführbarer Quellbeleg, kein vollständiger Kalenderberechnungs-Mock.
        gate = next(line.strip() for line in SOURCE2.splitlines()
                    if line.strip().startswith("if (SDFlag==-4)"))
        code = shared.compile_hsc("foreach(testFlag, testFlags){ SDFlag=testFlag; "
                                  + gate + " accepted=accepted # SDFlag; }")
        env = dict(testFlags=[-4, 0, -1, -2, -3], accepted=Text(""), Text=Text)
        exec(code, env)
        self.assertEqual(env["accepted"], "0-1-2-3")

    def test_disabled_no_sensor_reads(self):
        for flag in (None, False):
            env, dom, alarm, _ = plan({"Kalt": 4.9}, flag=flag)
            self.assertEqual(env["SchaltListeNeu"], "")
            self.assertFalse(any(str(x).startswith("Sensor") for x in dom.lookups))
            self.assertEqual(alarm.messages, [])

    def test_cold_hs_only_dedup_prefix_and_fields(self):
        env, _, alarm, writes = plan({"A": 4.9, "B": -1, "C": None, "D": 1, "E": 20},
            prefix="X-", modes={"D": "H"},
            listing="X-HKG-Raum-A+X-HKG-Raum-B;;X-HKG-Raum-A;X-HKG-Raum-C;X-HKG-Raum-D;X-HKG-Raum-E")
        rows = env["SchaltListeNeu"].strip("#").split("#")
        self.assertEqual(len(rows), 2)
        self.assertEqual({row.split(";")[0] for row in rows}, {"X-HKG-Raum-A", "X-HKG-Raum-B"})
        for row in rows:
            fields = row.split(";")
            self.assertEqual(len(fields), 8)
            self.assertEqual(fields[3], "-4")
            for i in (1, 2, 4, 5):
                Text(fields[i]).ToTime()
            self.assertEqual(fields[1:3], fields[4:6])
        self.assertEqual(len(alarm.messages), 1)
        self.assertIn("X-HKG-Raum-A (4.9 Grad)", alarm.messages[0])
        self.assertIn("X-HKG-Raum-B (-1.0 Grad)", alarm.messages[0])
        self.assertEqual(writes, [("Alarm", True)])
        self.assertEqual(env["log_history"], [("Log", alarm.messages[0])])
        self.assertEqual(env["debug_history"], alarm.messages)

    def test_threshold_negative_and_sensor_fallback(self):
        for temp in (0, 5, 8, None):
            self.assertEqual(plan({"A": temp})[0]["SchaltListeNeu"], "")
        for temp in (-1, ("TEMPERATURE", 4.9)):
            self.assertTrue(plan({"A": temp})[0]["SchaltListeNeu"])
        for mode in ("H", "S", "V"):
            self.assertEqual(plan({"A": 1}, modes={"A": mode})[0]["SchaltListeNeu"], "")

    def test_deadline_unchanged_warm_zero_and_renewal(self):
        old = plan({"A": 4.9, "B": 20})[0]["SchaltListeNeu"]
        for delta in range(300, 3600, 300):
            for temp in (0, 4.9, 22, None):
                env, dom, alarm, _ = plan({"A": temp, "B": 22}, old=old, now=1700000000+delta)
                self.assertEqual(env["SchaltListeNeu"], old)
                self.assertNotIn("Sensor-A", dom.lookups)
                self.assertEqual(alarm.messages, [])
                self.assertEqual(env["log_history"], [])
                self.assertEqual(env["debug_history"], [])
        env, _, alarm, _ = plan({"A": 4.9, "B": 20}, old=old, now=1700003600)
        self.assertNotEqual(env["SchaltListeNeu"], old)
        self.assertEqual(len(alarm.messages), 1)
        self.assertEqual(env["log_history"], [("Log", alarm.messages[0])])
        self.assertEqual(env["debug_history"], alarm.messages)
        self.assertEqual(plan({"A": 20}, old=old, now=1700003600)[0]["SchaltListeNeu"], "")
        self.assertEqual(plan({"A": 1}, old=old, flag=False)[0]["SchaltListeNeu"], "")
        added = plan({"A": 20, "B": 20, "C": None}, old=old, now=1700000300)[0]["SchaltListeNeu"]
        self.assertEqual(added, old)

    def test_alarm_failure_does_not_abort(self):
        for alarm in (None, "wrong", "wrong_type"):
            env, dom, obj, _ = plan({"A": 4.9}, alarm=alarm)
            self.assertTrue(env["SchaltListeNeu"])
            self.assertIn("Alarmvariable fehlt", env["logObj"].value)
            self.assertEqual(len(env["log_history"]), 2)
            self.assertTrue(env["log_history"][0][1].startswith("Frostschutz gestartet:"))
            self.assertEqual(len(env["debug_history"]), 2)
            self.assertEqual(obj.messages, [])
            self.assertEqual(dom.updates, [])

    def test_at_decimal_not_phase_and_no_substitute(self):
        old = "HKG-Raum-A;start;end;0;start;end;-4.0;0.0#"
        self.assertEqual(plan({"A": 0}, old=old, at=-20)[0]["SchaltListeNeu"], "")
        block = PLANNER
        self.assertNotIn("GT", block)
        self.assertNotIn("kernel", block)
        self.assertNotIn("HK2VLZListe", block)
        self.assertNotIn("maxVorlauf", block)

    def test_switch_status_and_guards(self):
        writes, _ = switch()
        self.assertEqual(writes[0], ("Aktor", 1))
        self.assertTrue(writes[-1][1].startswith("1;"))
        writes, _ = switch(status=1, now=1200)
        self.assertEqual(writes[0], ("Aktor", 0))
        self.assertTrue(writes[-1][1].startswith("0;"))
        self.assertEqual(switch(status=3)[0], [])
        for mode in ("H", "S", "V"):
            self.assertEqual(switch(mode=mode)[0], [])
        self.assertEqual(switch(flag=False)[0], [])
        self.assertEqual(switch(flag=None)[0], [])
        self.assertEqual(switch(sd=-4.5)[0], [])

    def test_overlap_both_directions_and_timing(self):
        for sd, other_sd in ((0, -4), (-4, 0)):
            other = f"HKG-Raum-Test;s;e;{other_sd};{Time(1000)};{Time(2000)};0.0;4.9#"
            self.assertEqual(switch(sd=sd, status=1, now=1200, other=other)[0], [])
        for delta in (-160, 160):
            self.assertEqual(switch(status=1, now=1200+delta)[0], [])
        for delta in (-159, 159):
            self.assertEqual(switch(status=1, now=1200+delta)[0][0], ("Aktor", 0))

    def test_night_and_heating_curve_source_guards(self):
        writes, env = switch(status=1)
        writes.clear()
        exec(NIGHT, env)
        self.assertEqual(writes, [])
        curve = Path("Skripte/HK-Heizkurvenkontrolle.hsc").read_text()
        self.assertIn("if (SDFlag>=0)", curve)
        self.assertFalse(int(-4) >= 0)

    def test_fallback_protects_active_fs_and_cleans_removed_phase(self):
        writes, env = switch(status=2)
        self.assertIn("HKG-Raum-Test;", env["RVNListeAn"])
        writes.clear()
        class System:
            def IsVar(self, name):
                return False
        env.update(vrp=Text(""), system=System(), AGFParamIP=Text("SET_POINT_TEMPERATURE"),
                   GTStandard=12)
        exec(FALLBACK, env)
        self.assertEqual(writes, [])
        env["RVNListeAn"] = Text("")
        exec(FALLBACK, env)
        self.assertTrue(writes[0][1].startswith("0;"))
        self.assertEqual(writes[-1], ("Aktor", 0))

    def test_alarm_never_automatically_cleared(self):
        env, _, alarm, _ = plan({"A": 4.9})
        old = env["SchaltListeNeu"]
        for flag, temp, now in ((True, 20, 1700000300),
                                (True, 20, 1700003600),
                                (False, 1, 1700000300)):
            _, _, _, writes = plan({"A": temp}, flag=flag, now=now, old=old)
            self.assertEqual(writes, [])
        self.assertNotIn("State(false)", PLANNER)
        self.assertIn("Frostschutz gestartet", alarm.messages[0])


if __name__ == "__main__":
    unittest.main()
