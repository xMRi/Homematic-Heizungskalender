"""Begrenzte produktive Quellblock-Mocks, ohne Netzwerk, Dateien oder CCU-Schreibzugriffe."""
import hashlib
import importlib.util
from pathlib import Path
import re
import unittest

spec = importlib.util.spec_from_file_location(
    "hsc_mock", "Tests/HS-Frostschutz/hsc_mock.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)
PROTOCOL = Path("Skripte/HK-SystemProtokoll sichern.hsc").read_text()
WEATHER = Path("Skripte/HK-Außentemperatur-Open-Meteo.hsc").read_text()
CT = Path("Skripte/HK-Skript 1_ChurchTools.hsc").read_text()
INIT = Path("Skripte/HK-Init-Variablen Alarmmeldungen.hsc").read_text()


class Text(mock.Text):
    def Trim(self):
        return Text(self.strip())

    def StartsWith(self, value):
        return self.startswith(value)

    def ToTime(self):
        return Time(super().ToTime().value)


class Time(mock.Time):
    def ToString(self):
        return Text(str(self))


class Quit(Exception):
    pass


def compile_hsc(block):
    """Nur die benötigten Exec-Referenzen und numerischen Mock-Konvertierungen ergänzen."""
    block = re.sub(r"\bquit\s*;", "raise Quit();", block)
    block = re.sub(r"foreach\s+\(", "foreach(", block)
    block = re.sub(r"system\.Exec\(([^;]+?),\s*&(\w+),\s*&(\w+)\);",
                   r"\2,\3=system.Exec(\1);", block)
    block = re.sub(r"(\w+)\.Min\((\d+)\)\.Max\((\d+)\)", r"max(min(\1,\2),\3)", block)
    block = block.replace("(summe/n).ToString(1)", 'format(summe/n, ".1f")')
    block = re.sub(r"\b(\w+)\.ToInteger\(\)", r"int(\1)", block)
    return mock.compile_hsc(block)


def alarm_marker(area):
    # Auch ein kurzer Marker ohne Doppelpunkt ist gültig; Erläuterungen sind optional.
    return r"!// Alarm" + ("" if area == "ChurchTools" else "-" + re.escape(area)) + r"(?:[ \t]*:[^\n]*|[ \t]*)\n"


def alarm_end_marker(area):
    return r"!// Ende Alarm" + ("" if area == "ChurchTools" else "-" + re.escape(area))


def marked(source, area):
    return re.findall(alarm_marker(area) + r"(.*?)" + alarm_end_marker(area),
                      source, re.S)


def conditional(source, prefix, start=0):
    """Ein echtes if/else mitsamt verschachtelten Blöcken extrahieren, Strings beachten."""
    begin = source.index(prefix, start)
    pos = source.index("{", begin)
    depth, quoted, escaped = 0, False, False
    for index in range(pos, len(source)):
        char = source[index]
        if char == '"' and not escaped:
            quoted = not quoted
        if not quoted:
            depth += (char == "{") - (char == "}")
            if depth == 0:
                end = index + 1
                if source[end:].lstrip().startswith("else"):
                    # Den anschließenden else-Block ebenfalls übernehmen.
                    rest = source[end:]
                    second = conditional(rest, "else")
                    return source[begin:end] + rest[:rest.index("else")] + second
                return source[begin:end]
        escaped = char == "\\" and not escaped
    raise AssertionError("Nicht geschlossener Quellblock")


PROTO_BLOCKS = marked(PROTOCOL, "Protokoll")
PROTO_PREPARE = compile_hsc(PROTO_BLOCKS[1])
PROTO_GATES = [compile_hsc(conditional(PROTOCOL, 'if (stdout.Trim() != "OK")'))]
first = PROTOCOL.index('if (stderr.Trim() == "")')
PROTO_GATES.append(compile_hsc(conditional(PROTOCOL, 'if (stderr.Trim() == "")', first)))
second = PROTOCOL.index('if (stderr.Trim() == "")', first+1)
PROTO_GATES.append(compile_hsc(conditional(PROTOCOL, 'if (stderr.Trim() == "")', second)))
PROTO_GATES.append(compile_hsc(conditional(PROTOCOL, 'if (stderr.Trim() != "")')))
NO_HISTORY = compile_hsc(conditional(PROTOCOL, "if (cnt==0)"))
NO_REMAINDER = compile_hsc(conditional(PROTOCOL, "if (zuSchreiben.Length()>0)",
                                      PROTOCOL.index("!// Rest schreiben")))
WEATHER_GATE = compile_hsc(marked(WEATHER, "Wetter")[0])
WEATHER_RUN = compile_hsc(WEATHER[WEATHER.index("!// Abbruch wenn keine Geokoordinaten"):])
# Nur die vorhandene Leer-/Fehlergrenze ausführen, nicht die Terminberechnung nachbauen.
CT_DECISION = CT[CT.index('if (stdout.Contains("\\"meta\\":{\\"count\\":0}"))'):]
CT_DECISION = CT_DECISION.split("}else{", 1)[0] + '}else{ path="parse"; }'
CT_DECISION = compile_hsc(CT_DECISION)
CT_PUBLISH = compile_hsc(conditional(CT, 'if (dom.GetObject(vrp#"HK1-Schaltliste").State()!=SLT)'))
INIT_CODE = compile_hsc(INIT[INIT.index('string nm='):])


class Alarm:
    def __init__(self, name, dom, active=False, text="", value_type=1, subtype=2):
        self.name, self.dom, self.active, self.text = name, dom, active, Text(text)
        self.value_type, self.subtype = value_type, subtype
        self.identity = len(dom.objects) + 100
        self.settings = {}
        self.binary_condition, self.alarm_type, self.armed = False, None, False

    def ID(self):
        return self.identity

    def State(self, *args):
        if args:
            self.active = args[0]
            self.dom.writes.append((self.name, "State", args[0]))
        return self.active

    def DPInfo(self, *args):
        if args:
            self.text = Text(args[0])
            self.dom.writes.append((self.name, "DPInfo", args[0]))
        return self.text

    def ValueType(self, *args):
        if args:
            self.value_type = args[0]
            self.dom.writes.append((self.name, "ValueType", args[0]))
        return self.value_type

    def ValueSubType(self, *args):
        if args:
            self.subtype = args[0]
            self.dom.writes.append((self.name, "ValueSubType", args[0]))
        return self.subtype

    def Name(self, name):
        self.name = name
        self.dom.objects[name] = self
        self.dom.writes.append((name, "Name", name))
        self.dom.native_calls.append(("Name", self.identity, name))

    def AlSetBinaryCondition(self):
        self.binary_condition = True
        self.dom.writes.append((self.name, "AlSetBinaryCondition", None))
        self.dom.native_calls.append(("AlSetBinaryCondition", self.identity))

    def AlType(self, value):
        self.alarm_type = value
        self.dom.writes.append((self.name, "AlType", value))
        self.dom.native_calls.append(("AlType", self.identity, value))

    def AlArm(self, value):
        self.armed = value
        self.dom.writes.append((self.name, "AlArm", value))
        self.dom.native_calls.append(("AlArm", self.identity, value))

    def __getattr__(self, name):
        if name not in ("ValueName0", "ValueName1", "ValueUnit", "DPArchive", "Internal", "Visible"):
            raise AttributeError(name)
        def setter(value):
            self.settings[name] = value
            self.dom.writes.append((self.name, name, value))
        return setter


class Container:
    def __init__(self, dom):
        self.ids = []
        self.dom = dom

    def Add(self, identity):
        self.ids.append(identity)
        self.dom.native_calls.append(("Add", identity))


class Dom:
    def __init__(self):
        self.objects, self.writes, self.updates = {}, [], []
        self.native_calls = []
        self.container = Container(self)
        self.creations = []

    def GetObject(self, name):
        return self.container if name == 1 else self.objects.get(name)

    def RTUpdate(self, value):
        self.updates.append(value)

    def CreateObject(self, kind):
        obj = Alarm("neu", self)
        obj.kind = kind
        self.creations.append(kind)
        self.native_calls.append(("Create", obj.identity, kind))
        return obj


class System:
    def __init__(self, responses=()):
        self.responses = list(responses)
        self.commands = []

    def Exec(self, command):
        self.commands.append(str(command))
        if str(command).startswith("wget"):
            return Text(self.responses.pop(0)), Text("")
        return Text(""), Text("")

    def Date(self, pattern=None):
        return Text("0" if pattern else "2026-12-02 00:00:00")


NAMES = ("HK-Alarm-Protokollsicherung", "HK-Alarm-Aussentemperatur", "HK-Alarm-Termineinlesen")
INIT_NAMES = (NAMES[0], NAMES[1], "HK-Alarm-Temperaturabfrage", NAMES[2])


def environment(name, prefix="", present=True, value_type=1, subtype=2, active=False, text=""):
    dom = Dom()
    alarm = Alarm(prefix+name, dom, active, text, value_type, subtype)
    if present:
        dom.objects[alarm.name] = alarm
    log = Alarm("Log", dom)
    env = dict(dom=dom, vrp=Text(prefix), Text=Text, Time=Time, Quit=Quit,
               log=False, DEBUG=False, logObj=log, WriteLine=lambda value: None,
               ivtBinary=1, istAlarm=2, ID_SYSTEM_VARIABLES=1, OT_VARDP=27, OT_ALARMDP=28, atSystem=3,
               system=System(), int=int, min=min, max=max)
    return env, alarm


def run_protocol(env, index, error=True):
    exec(PROTO_PREPARE, env)
    env.update(stdout=Text("" if error else "OK"), stderr=Text("write failed" if error else ""),
               pfad=Text("/media/usb0/"), dateiname=Text("O'Brien;$x.log"), zuSchreiben=Text("payload"))
    try:
        exec(PROTO_GATES[index], env)
    except Quit:
        return "quit"
    return "continue"


def run_ct(env):
    """Echten Leer-/Fehlerzweig einschließlich Alarm ausführen, originalen quit beobachten."""
    env["path"] = Text("empty")
    try:
        exec(CT_DECISION, env)
    except Quit:
        env["path"] = Text("quit")
    return env["path"]


def run_weather(responses, **kwargs):
    env, alarm = environment(NAMES[1], **kwargs)
    env.update(lat=Text("52"), lon=Text("13"), stundenZurueck=18, stundenVoraus=6,
               command=Text("wget weather"), system=System(responses))
    for name in ("HK2-Aussentemperatur", "HK2-Aussentemperatur-Aktuell", "HK2-Aussentemperatur-Abrufzeit"):
        env["dom"].objects[env["vrp"]+name] = Alarm(env["vrp"]+name, env["dom"], text="")
    exec(WEATHER_RUN, env)
    return env, alarm


VALID_WEATHER = '{"hourly":{"temperature_2m":[' + ','.join(["7"]*72) + ']}}'


class AlarmTests(unittest.TestCase):
    def test_four_protocol_errors_and_original_aborts(self):
        expected = ("Sicherungsverzeichnis", "Dateiwechsel", "blockweisen", "abschließenden")
        for index, text in enumerate(expected):
            env, alarm = environment(NAMES[0])
            self.assertEqual(run_protocol(env, index), "quit")
            self.assertIn(text, alarm.text)
            self.assertTrue(alarm.active)
            self.assertEqual(env["dom"].updates, [1])
            self.assertEqual(env["zuSchreiben"], "payload")
            if index:
                self.assertIn("in Datei=O'Brien;$x.log", alarm.text)
                self.assertNotIn("write failed", alarm.text)
                self.assertTrue(env["system"].commands[-1].startswith("logger -p user.err"))
            else:
                self.assertIn("Sicherungsverzeichnis '/media/usb0/' nicht verfügbar", alarm.text)

    def test_protocol_success_and_no_history_do_not_alarm(self):
        for index in range(4):
            env, alarm = environment(NAMES[0], active=True, text="existing")
            self.assertEqual(run_protocol(env, index, error=False), "continue")
            self.assertEqual(env["dom"].writes, [])
            self.assertEqual(env["dom"].updates, [])
            self.assertEqual(alarm.text, "existing")
        env, _ = environment(NAMES[0])
        env["cnt"] = 0
        with self.assertRaises(Quit):
            exec(NO_HISTORY, env)
        self.assertEqual(env["dom"].writes, [])
        env.update(zuSchreiben=Text(""), dateiname=Text("empty.log"))
        exec(NO_REMAINDER, env)
        self.assertEqual(env["dom"].writes, [])

    def test_weather_actual_retries_success_first_last_and_failure(self):
        for responses, retries, alarmed in (([VALID_WEATHER], 10, False),
                                            (["invalid"]*9+[VALID_WEATHER], 1, False),
                                            (["invalid", VALID_WEATHER], 9, False),
                                            (["invalid"]*10, 0, True),
                                            (['{"temperature_2m":[]}']*10, 0, True)):
            env, alarm = run_weather(responses)
            self.assertEqual(env["iRetry"], retries)
            self.assertEqual(alarm.active, alarmed)
            self.assertEqual(env["dom"].updates, [1] if alarmed else [])
            temp_writes = [x for x in env["dom"].writes if x[0] == "HK2-Aussentemperatur"]
            self.assertEqual(len(temp_writes), 0 if alarmed else 1)

    def test_weather_gate_zero_only_and_no_geo_alarm(self):
        for retry in (0, 1, 10):
            env, alarm = environment(NAMES[1])
            env["iRetry"] = retry
            exec(WEATHER_GATE, env)
            self.assertEqual(alarm.active, retry == 0)
        env, _ = environment(NAMES[1])
        env.update(lat=Text(""), lon=Text("13"))
        exec(WEATHER_RUN, env)
        self.assertEqual(env["dom"].writes, [])

    def test_ct_prefix_empty_valid_invalid_and_unchanged_fake_empty_publication(self):
        for response, alarmed, path in (("", True, "quit"), ("<html>error</html>", True, "quit"),
                                       ('{"meta":{"count":0}}', False, "empty"),
                                       ('{"data":[],"meta":{"count":0}}', False, "empty"),
                                       ('{"data":[{}]}', False, "parse"),
                                       ('{"data":[unvollständig', False, "parse")):
            env, alarm = environment(NAMES[2])
            env.update(stdout=Text(response), SLT=Text(""), path=Text("empty"))
            run_ct(env)
            self.assertEqual(alarm.active, alarmed)
            self.assertEqual(env["path"], path)
            if path == "empty":
                listing = Alarm("HK1-Schaltliste", env["dom"], active=Text("old list"))
                env["dom"].objects[listing.name] = listing
                exec(CT_PUBLISH, env)
                self.assertEqual(listing.active, "")
            if response:
                self.assertNotIn(response, alarm.text)
        # Ein einziger Präfixcheck; Reihenfolge im echten Fehlerzweig: Log, DEBUG, Alarm, quit.
        self.assertEqual(CT.count('stdout.StartsWith("{\\"data\\":[")'), 1)
        log_pos = CT.index('logObj.State("Fehler beim Lesen der Event-Daten von ChurchTools!")')
        debug_pos = CT.index('WriteLine("Fehler beim Lesen der Event-Daten von ChurchTools!")')
        alarm_pos = CT.index('object objAlarm=dom.GetObject(vrp # "HK-Alarm-Termineinlesen")')
        quit_pos = CT.index("quit;", alarm_pos)
        self.assertTrue(log_pos < debug_pos < alarm_pos < quit_pos)
        env, alarm = environment(NAMES[2])
        trace = []
        def record(label, original):
            def call(*args):
                if args:
                    trace.append(label)
                return original(*args)
            return call
        env["logObj"].State = record("log", env["logObj"].State)
        alarm.DPInfo = record("alarm", alarm.DPInfo)
        env.update(log=True, DEBUG=True, stdout=Text("invalid"),
                   WriteLine=lambda text: trace.append("debug"))
        with self.assertRaises(Quit):
            try:
                exec(CT_DECISION, env)
            except Quit:
                trace.append("quit")
                raise
        self.assertEqual(trace, ["log", "debug", "alarm", "quit"])
        self.assertEqual(alarm.text, "Fehler beim Lesen der Event-Daten von ChurchTools!")

    def test_success_does_not_ack_existing_weather_or_calendar_alarm(self):
        env, alarm = run_weather([VALID_WEATHER], active=True, text="alter Wetterfehler")
        self.assertTrue(alarm.active)
        self.assertEqual(alarm.text, "alter Wetterfehler")
        self.assertEqual([x for x in env["dom"].writes if x[0] == NAMES[1]], [])
        self.assertEqual(env["dom"].updates, [])
        for response in ('{"data":[],"meta":{"count":0}}', '{"data":[{}]}'):
            env, alarm = environment(NAMES[2], active=True, text="alter Kalenderfehler")
            env["stdout"] = Text(response)
            run_ct(env)
            self.assertTrue(alarm.active)
            self.assertEqual(alarm.text, "alter Kalenderfehler")
            self.assertEqual(env["dom"].writes, [])
            self.assertEqual(env["dom"].updates, [])

    def test_missing_wrong_types_never_block_original_flow(self):
        for present, value_type, subtype in ((False, 1, 2), (True, 2, 2), (True, 1, 3)):
            for area in range(3):
                env, _ = environment(NAMES[area], present=present, value_type=value_type, subtype=subtype)
                messages = []
                env.update(DEBUG=True, WriteLine=messages.append)
                if area == 0:
                    self.assertEqual(run_protocol(env, 0), "quit")
                else:
                    env.update(iRetry=0, stdout=Text("invalid"))
                    if area == 1:
                        exec(WEATHER_GATE, env)
                    else:
                        self.assertEqual(run_ct(env), "quit")
                self.assertEqual(env["dom"].writes, [])
                self.assertEqual(env["dom"].updates, [])
                self.assertTrue(any("Alarmvariable" in str(x) for x in messages))

    def test_repeat_changed_active_text_and_rearmed_after_ack(self):
        for area in range(3):
            env, alarm = environment(NAMES[area])
            def invoke():
                if area == 0:
                    run_protocol(env, 0)
                else:
                    env.update(iRetry=0, stdout=Text("invalid"))
                    if area == 1:
                        exec(WEATHER_GATE, env)
                    else:
                        run_ct(env)
            invoke()
            self.assertEqual([x[1] for x in env["dom"].writes], ["DPInfo", "State"])
            env["dom"].writes.clear()
            env["dom"].updates.clear()
            invoke()
            self.assertEqual(env["dom"].writes, [])
            self.assertEqual(env["dom"].updates, [])
            alarm.text = Text("anderer früherer Fehler")
            invoke()
            self.assertEqual([x[1] for x in env["dom"].writes], ["DPInfo"])
            self.assertTrue(alarm.active)
            self.assertEqual(env["dom"].updates, [1])
            env["dom"].writes.clear()
            alarm.active = False  # Mock der manuellen WebUI-Quittierung.
            invoke()
            self.assertEqual([x[1] for x in env["dom"].writes], ["DPInfo", "State"])
            self.assertFalse(any(x[1] == "State" and x[2] is False for x in env["dom"].writes))

    def test_protocol_changes_error_text_without_false_and_areas_do_not_hide_each_other(self):
        env, alarm = environment(NAMES[0])
        for index in range(4):
            run_protocol(env, index)
        self.assertEqual(len([x for x in env["dom"].writes if x[1] == "State"]), 1)
        self.assertEqual(len([x for x in env["dom"].writes if x[1] == "DPInfo"]), 4)
        for name in NAMES[1:]:
            env["dom"].objects[name] = Alarm(name, env["dom"])
        env.update(iRetry=0, stdout=Text("invalid"))
        exec(WEATHER_GATE, env)
        run_ct(env)
        self.assertTrue(all(env["dom"].objects[name].active for name in NAMES))

    def test_prefix_metacharacters_and_no_credentials_in_text(self):
        prefix = "P-';$()<&"
        for area in range(3):
            env, alarm = environment(NAMES[area], prefix=prefix)
            if area == 0:
                run_protocol(env, 0)
            else:
                env.update(iRetry=0, stdout=Text("token=private https://secret.invalid"))
                if area == 1:
                    exec(WEATHER_GATE, env)
                else:
                    run_ct(env)
            self.assertTrue(alarm.active)
            self.assertEqual(env["dom"].writes[0][0], prefix+NAMES[area])
            for forbidden in (prefix, "private", "https://", "token="):
                self.assertNotIn(forbidden, alarm.text)

    def test_init_arrays_and_existing_active_objects_preserved(self):
        env, _ = environment(NAMES[0], present=False)
        env["vrp"] = Text("P-';")
        exec(INIT_CODE, env)
        self.assertEqual(env["nm"].split(";"), list(INIT_NAMES))
        self.assertEqual(env["be"].split(";"), [
            "Letzter gemeldeter Fehler der Protokollsicherung. Quittierung über die CCU-WebUI.",
            "Letzter endgültiger Open-Meteo-Abruffehler. Quittierung über die CCU-WebUI.",
            "Letzter gemeldeter Temperaturabfragefehler. Quittierung über die CCU-WebUI.",
            "Letzte fehlende oder nicht verarbeitbare ChurchTools-Kalenderantwort. Quittierung über die CCU-WebUI.",
        ])
        self.assertIn("!// Stand:    05.12.2026", INIT)
        self.assertEqual(len(env["dom"].creations), len(INIT_NAMES))
        self.assertEqual(env["dom"].creations, [env["OT_ALARMDP"]]*len(INIT_NAMES))
        ids = []
        for name in INIT_NAMES:
            obj = env["dom"].objects[env["vrp"]+name]
            ids.append(obj.ID())
            self.assertFalse(obj.active)
            self.assertEqual((obj.ValueType(), obj.ValueSubType()), (1, 2))
            self.assertEqual(obj.kind, env["OT_ALARMDP"])
            self.assertTrue(obj.binary_condition)
            self.assertEqual(obj.alarm_type, env["atSystem"])
            self.assertTrue(obj.armed)
            self.assertEqual([call for call in env["dom"].native_calls if call[1] == obj.ID()], [
                ("Create", obj.ID(), env["OT_ALARMDP"]),
                ("Name", obj.ID(), env["vrp"]+name),
                ("AlSetBinaryCondition", obj.ID()),
                ("Add", obj.ID()),
                ("AlType", obj.ID(), env["atSystem"]),
                ("AlArm", obj.ID(), True),
            ])
            obj.active, obj.text = True, Text("manuell erhaltener Text")
        self.assertEqual(len(set(ids)), len(INIT_NAMES))
        self.assertEqual(env["dom"].container.ids, ids)
        self.assertFalse(any(field == "State" and value is True for _, field, value in env["dom"].writes))
        self.assertNotIn("DeleteObject", INIT)
        # Auch ein bereits falsch typisiertes Objekt wird nicht still umkonfiguriert.
        env["dom"].objects[env["vrp"]+NAMES[0]].value_type = 3
        env["dom"].writes.clear()
        env["dom"].updates.clear()
        env["dom"].native_calls.clear()
        exec(INIT_CODE, env)
        self.assertEqual(env["dom"].writes, [])
        self.assertEqual(env["dom"].updates, [])
        self.assertEqual(env["dom"].native_calls, [])
        self.assertTrue(all(env["dom"].objects[env["vrp"]+name].active for name in INIT_NAMES))
        self.assertEqual(len(env["dom"].creations), len(INIT_NAMES))
        self.assertEqual(env["dom"].objects[env["vrp"]+NAMES[0]].value_type, 3)

    def test_original_program_text_unchanged_outside_marked_alarm_additions(self):
        # Referenz: main 37df361, ohne die separat geprüften Alarmblöcke.
        expected = ((PROTOCOL, "Protokoll", "e3d25a07d69a6bc81175546a79ac143429ff711576bab4ee3a10987dd7d1f0c8"),
                    (WEATHER, "Wetter", "28dccad685310906bcbc86eef7dc743998145969f49400edaf2542ec23eabeb9"),
                    (CT, "ChurchTools", "93291f522f6821c6313f6039c6af01a949509fcc7e59f7b909b161874b94a086"))
        for source, area, digest in expected:
            blocks = marked(source, area)
            self.assertTrue(blocks, area)
            stripped = re.sub(alarm_marker(area) + r".*?" + alarm_end_marker(area), "", source, flags=re.S)
            for block in blocks:
                self.assertNotIn(block, stripped)
            if area == "ChurchTools":
                self.assertNotIn('object objAlarm=dom.GetObject', stripped)
            code = "\n".join(line.split("!//", 1)[0] for line in stripped.splitlines())
            code = re.sub(r"\s+", " ", code).strip()
            if area == "ChurchTools":
                self.assertNotIn('HK1-Alarm-Termineinlesen', code)
            self.assertEqual(hashlib.sha256(code.encode()).hexdigest(), digest)


if __name__ == "__main__":
    unittest.main()
