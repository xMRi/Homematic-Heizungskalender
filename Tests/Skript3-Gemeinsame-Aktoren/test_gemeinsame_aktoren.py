"""Begrenzte ausführbare HSC-Quellblock-Mocks, kein CCU-Laufzeittest."""
import hashlib
import importlib.util
import re
from datetime import datetime, timezone
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "mock", "Tests/Skript3-Schalterfolg/test_schalterfolg.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)
SOURCE = mock.SOURCE


class Text(str):
    def __add__(self, value):
        return Text(str(self) + str(value))

    def __radd__(self, value):
        return Text(str(value) + str(self))

    def Split(self, sep):
        return [Text(x) for x in self.split(sep)]

    def StrValueByIndex(self, sep, index):
        values = self.split(sep)
        return Text(values[index] if index < len(values) else "")

    def Replace(self, old, new):
        return Text(self.replace(old, new))

    def Contains(self, value):
        return value in self

    def Find(self, value):
        return self.find(value)

    def Length(self):
        return len(self)

    def Substr(self, start, length=None):
        return Text(self[start:] if length is None else self[start:start+length])

    def ToInteger(self):
        return int(float(self or 0))

    def ToFloat(self):
        return float(self or 0)

    def ToUpper(self):
        return Text(self.upper())

    def ToTime(self):
        return Time(datetime.strptime(self, "%Y-%m-%d %H:%M:%S").replace(
            tzinfo=timezone.utc).timestamp())


class Time:
    def __init__(self, value):
        self.value = value

    def ToInteger(self):
        return int(self.value)

    def __str__(self):
        return datetime.fromtimestamp(self.value, timezone.utc).strftime("%Y-%m-%d %H:%M:%S")


def compile_hsc(block):
    """Vorhandenen Mock-Ansatz um AUS-Schleifen, Literale und Zeittexte erweitern.

    continue bleibt in echten Python-Schleifen: ein geschützter Kanal darf
    weder weitere eigene Aktoren noch den abschließenden Raumstatus überspringen.
    """
    block = "\n".join(line.split("!//", 1)[0] for line in block.splitlines())
    tokens, current, quoted, escaped, depth = [], "", False, False, 0
    for char in block:
        if char == '"' and not escaped:
            quoted = not quoted
        if not quoted:
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
            if char in "{};" and depth == 0:
                if current.strip():
                    tokens.append(current.strip())
                if char != ";":
                    tokens.append(char)
                current = ""
                continue
        current += char
        escaped = char == "\\" and not escaped
    lines, indent = [], 0
    for token in tokens:
        if token == "}":
            indent -= 1
            continue
        if token == "{":
            indent += 1
            continue
        parts = re.split(r'("(?:\\.|[^"\\])*")', token)
        for i in range(0, len(parts), 2):
            part = parts[i].replace("&&", " and ").replace("||", " or ")
            part = re.sub(r"!(?!=)", "not ", part)
            part = re.sub(r"\b(true|false)\b", lambda m: m[0].title(), part)
            parts[i] = re.sub(r"\s*#\s*", " + ", part)
        token = "".join(parts)
        token = re.sub(r"(\w+)\.ToString\(1\)", r'format(\1, ".1f")', token)
        # Numerische Zeitpunkte und boolesche Werte sind im Mock Python-Werte.
        token = re.sub(r"\b(\w+)\.ToTime\(\)", r"Time(\1)", token)
        token = token.replace("istZustand.ToInteger()", "int(istZustand)")
        token = re.sub(r"^(real|boolean|string|integer|object|var)\s+", "", token)
        if re.fullmatch(r"\w+", token) and token not in ("else", "continue", "break"):
            token += " = None"
        if token.startswith("foreach("):
            name, values = token[8:-1].split(",", 1)
            token = f"for {name} in {values}:"
        elif token.startswith("elseif"):
            token = "elif " + token[6:] + ":"
        elif token.startswith("if"):
            token = "if " + token[2:] + ":"
        elif token.startswith("while"):
            token = "while " + token[5:] + ":"
        elif token == "else":
            token = "else:"
        token = re.sub(r'"(?:\\.|[^"\\])*"', lambda m: "Text(" + m[0] + ")", token)
        lines.append("    " * indent + token)
    return compile("\n".join(lines), "<Gemeinsame-Aktoren HSC-Mock>", "exec")


CANDIDATES = compile_hsc(next(line for line in SOURCE.splitlines()
                              if line.startswith("string gsKandidaten =")))
SWITCH = compile_hsc("foreach(testOnce, testLoop){\n" + SOURCE.split(
    "  !//Ausschalten (Status ==> 0)", 1)[1].split(
    "\n}\n!// Ende äußere Schleife", 1)[0] + "\n}")
FALLBACK = compile_hsc("string RVNListe = VarNamen;" + SOURCE.split(
    "string RVNListe = VarNamen;", 1)[1].split(
    "!// -----------------------------------------------------------------", 1)[0])
night = SOURCE.split("    if (aktuellerSchaltZustand!=1){", 1)[1].split(
    '\n  if(log){logObj.State("Ende Nachtabschaltung', 1)[0]
NIGHT = compile_hsc("foreach(testOnce, testLoop){\nif (aktuellerSchaltZustand!=1){"
                    + night.rsplit("}", 1)[0] + "\n}")


class Number(float):
    def ToInteger(self):
        return int(self)


class Point(mock.DP):
    def State(self, *args):
        value = super().State(*args)
        return Number(value) if isinstance(value, (int, float)) else value


class Channel(mock.Channel):
    def __init__(self, identity, point):
        super().__init__({"STATE": point, "SET_POINT_TEMPERATURE": point})
        self.identity = identity

    def ID(self):
        return self.identity


class System:
    def IsVar(self, name):
        return False


def entry(room, start=0, end=2000, sd=0):
    return Text(f"{room};s;e;{sd};{Time(start)};{Time(end)}")


class Scenario:
    def __init__(self, rooms=None, entries=None, now=1200):
        self.writes = []
        rooms = rooms or {"A": (1, "S", ["X"]), "B": (1, "S", ["X"])}
        objects = {}
        for name, (status, mode, actors) in rooms.items():
            objects[name] = Point(self.writes, name, Text(
                ";".join([str(status), mode, "SW", "20/12", "60", "0"] + actors)))
            for actor in actors:
                if actor and actor not in objects:
                    objects[actor] = Channel(len(objects) + 100,
                                              Point(self.writes, actor, 1))
        if "Alias" in objects and "X" in objects:
            objects["Alias"] = objects["X"]
        self.dom = mock.Dom(objects)
        entries = entries if entries is not None else [entry("A", end=1200), entry("B")]
        self.env = dict(dom=self.dom, VarNamen=Text(";".join(rooms)),
                        SListe=Text("#".join(entries)), NOW=now,
                        Text=Text, Time=Time, int=int, testLoop=[0],
                        log=False, DEBUG=False, RVNListeAn=Text(""),
                        Flag_Hand_Temp=False, GTStandard=12, vrp=Text(""),
                        system=System(), AGFParamIP=Text("SET_POINT_TEMPERATURE"),
                         logObj=Point([], "Log", Text("")), WriteLine=lambda text: None)
        exec(CANDIDATES, self.env)

    def switch(self, name, row=None, night=False):
        rvi = self.dom.objects[name].State()
        mode = rvi.StrValueByIndex(";", 1)
        row = row or entry(name, end=1200)
        self.env.update(RVN=Text(name), RVI=rvi, HSFlag=mode,
                        aktuellerSchaltZustand=rvi.StrValueByIndex(";", 0).ToInteger(),
                        SLEintrag=row, SDFlag=row.StrValueByIndex(";", 3).ToFloat(),
                        EIN=row.StrValueByIndex(";", 4).ToTime().ToInteger(),
                        AUS=row.StrValueByIndex(";", 5).ToTime().ToInteger(),
                        AktorenListe=Text(";".join(rvi.split(";")[7 if mode == "HS" else 6:])),
                        Param=Text("SET_POINT_TEMPERATURE" if mode == "H" else "STATE"),
                        GT=12, RTemp=20, RaumLogName=Text(name))
        exec(NIGHT if night else SWITCH, self.env)

    def off(self):
        return [name for name, value in self.writes if value == 0]


class SharedTests(unittest.TestCase):
    def test_early_shared_end_multiple_runs_really_turns_relay_off(self):
        for second_end in (1200, 1250):
            for now in (1100, 1150):
                for reverse in (False, True):
                    with self.subTest(second_end=second_end, now=now, reverse=reverse):
                        rows = [entry("A", end=1200), entry("B", end=second_end)]
                        ordered = rows[::-1] if reverse else rows
                        s = Scenario(entries=ordered, now=now)
                        for run_now in (now, now+300):
                            s.env["NOW"] = run_now
                            s.env["RVNListeAn"] = Text("")
                            for row in ordered:
                                s.switch(row.StrValueByIndex(";", 0), row)
                            exec(FALLBACK, s.env)
                        self.assertEqual(s.dom.objects["X"].points["STATE"].State(), 0)
                        self.assertTrue(s.dom.objects["A"].State().startswith("0;"))
                        self.assertTrue(s.dom.objects["B"].State().startswith("0;"))

    def test_later_overlap_still_protects_in_both_orders(self):
        for extra_room in ("A", "B"):
            for reverse in (False, True):
                rows = [entry("A", end=1200), entry("B", end=1250), entry(extra_room, end=2000)]
                ordered = rows[::-1] if reverse else rows
                s = Scenario(entries=ordered, now=1150)
                for run_now in (1150, 1450):
                    s.env.update(NOW=run_now, RVNListeAn=Text(""))
                    for row in ordered:
                        s.switch(row.StrValueByIndex(";", 0), row)
                    exec(FALLBACK, s.env)
                    self.assertEqual(s.dom.objects["X"].points["STATE"].State(), 1)
                s.env.update(NOW=2000, RVNListeAn=Text(""))
                for row in ordered:
                    s.switch(row.StrValueByIndex(";", 0), row)
                exec(FALLBACK, s.env)
                self.assertEqual(s.dom.objects["X"].points["STATE"].State(), 0)

    def test_foreign_end_window_boundary_and_new_status_zero(self):
        for reverse in (False, True):
            for foreign_end, protected in ((1359, False), (1360, True), (1361, True)):
                # Mindestdauer separat erfüllen, damit diese Prüfung nur das AUS-Fenster trifft.
                rows = [entry("A", end=1200), entry("B", start=900, end=foreign_end)]
                s = Scenario(entries=rows[::-1] if reverse else rows)
                s.switch("A", rows[0])
                self.assertEqual(s.off(), [] if protected else ["X"])
            rows = [entry("A", end=1200), entry("B", start=1200, end=2000)]
            ordered = rows[::-1] if reverse else rows
            s = Scenario({"A": (1, "S", ["X"]), "B": (0, "S", ["X"])}, entries=ordered)
            for row in ordered:
                s.switch(row.StrValueByIndex(";", 0), row)
            self.assertEqual(s.off(), [])
            self.assertEqual(s.dom.objects["X"].points["STATE"].State(), 1)

    def test_overlap_orders_and_last_end(self):
        for reverse in (False, True):
            rows = [entry("A", end=1200), entry("B")]
            s = Scenario(entries=rows[::-1] if reverse else rows)
            for row in (rows[::-1] if reverse else rows):
                s.switch(row.StrValueByIndex(";", 0), row)
            self.assertEqual(s.off(), [])
            self.assertTrue(s.dom.objects["A"].State().startswith("0;"))
            s.env["NOW"] = 2000
            s.switch("B", rows[1])
            self.assertEqual(s.off(), ["X"])

    def test_subset_alias_channels_sensor_and_empty(self):
        for actors, expected in ((["Alias"], ["Y"]), (["Z"], ["X", "Y"]),
                                 (["X", "Z"], ["X", "Y"])):
            mode = "HS" if len(actors) == 2 else "S"
            s = Scenario({"A": (1, "S", ["X", "", "Y"]), "B": (1, mode, actors)})
            s.switch("A")
            self.assertEqual(s.off(), expected)

    def test_non_active_invalid_short_and_boundaries(self):
        for start, end in ((1201, 2200), (0, 1199), (0, 1200), (2000, 1000),
                           (1200, 1500), (1200, 1499)):
            s = Scenario(entries=[entry("A", end=1200), entry("B", start, end)])
            s.switch("A")
            self.assertEqual(s.off(), ["X"], (start, end))
        s = Scenario(entries=[entry("A", end=1200), entry("B", 1200, 1501)])
        s.switch("A")
        self.assertEqual(s.off(), [])
        for delta in (-159, 0, 159):
            s = Scenario(rooms={"A": (1, "S", ["X"])},
                         entries=[entry("A", end=1200)], now=1200+delta)
            s.switch("A")
            self.assertEqual(s.off(), ["X"])
        for delta in (-160, 160):
            s = Scenario(rooms={"A": (1, "S", ["X"])}, now=1200+delta)
            s.switch("A")
            self.assertEqual(s.off(), [])

    def test_different_channels_of_same_device_and_no_name_prefix_match(self):
        for other in ("Device:2", "Device:11"):
            s = Scenario({"A": (1, "S", ["Device:1"]), "B": (1, "S", [other])})
            self.assertNotEqual(s.dom.objects["Device:1"].ID(),
                                s.dom.objects[other].ID())
            s.switch("A")
            self.assertEqual(s.off(), ["Device:1"])

    def test_short_changed_status_one_is_also_cleaned_by_fallback(self):
        s = Scenario(entries=[entry("A", end=1200), entry("B", 1200, 1500)])
        s.switch("A")
        s.switch("B", entry("B", 1200, 1500))
        self.assertEqual(s.env["RVNListeAn"], "")
        exec(FALLBACK, s.env)
        self.assertEqual(s.off(), ["X"])
        self.assertTrue(s.dom.objects["B"].State().startswith("0;"))

    def test_status_live_and_special_flags(self):
        for status, sd, protected in ((2, 0, False), (3, -1, True),
                                      (0, 0, True), (1, -1, False), (1, -2, False),
                                      (1, -3, False), (1, -0.5, False)):
            s = Scenario({"A": (1, "S", ["X"]), "B": (status, "S", ["X"])},
                         entries=[entry("A", end=1200), entry("B", sd=sd)])
            s.switch("A")
            self.assertEqual(s.off(), [] if protected else ["X"])
        s = Scenario()
        s.dom.objects["B"].value = Text("2;S;SW;20/12;60;0;X")
        s.switch("A")
        self.assertEqual(s.off(), ["X"])
        # Konfigurierter Dauer-Ein-Raum schützt auch vollständig ohne eigenen Termin.
        s = Scenario({"A": (1, "S", ["X"]), "B": (3, "S", ["X"])},
                     entries=[entry("A", end=1200)])
        s.switch("A")
        self.assertEqual(s.off(), [])
        # Umgekehrt genügt ein normaler Termin trotz inzwischen fehlender Zuordnung.
        s = Scenario()
        s.env["VarNamen"] = Text("A")
        s.switch("A")
        self.assertEqual(s.off(), [])

    def test_night_fallback_and_h_v(self):
        s = Scenario({"A": (0, "S", ["X", "Y"]), "B": (1, "S", ["X"])})
        s.switch("A", night=True)
        self.assertEqual(s.off(), ["Y"])
        for rows in ([entry("B")], [entry("A", end=500), entry("B")]):
            s = Scenario(entries=rows)
            s.env["RVNListeAn"] = Text("B;")
            exec(FALLBACK, s.env)
            self.assertEqual(s.off(), [])
            self.assertTrue(s.dom.objects["A"].State().startswith("0;"))
        for mode in ("H", "V"):
            s = Scenario({"A": (1, mode, ["X"]), "B": (1, "S", ["X"])})
            if mode == "V":
                s.dom.objects["X"] = Point(s.writes, "X", 1)
                s.dom.objects["B"].value = Text("1;V;SW;20/12;60;0;X")
            s.switch("A")
            self.assertIn(("X", 12 if mode == "H" else 0), s.writes)

    def test_missing_actor_and_data_point_keep_single_actor_behavior(self):
        for missing_dp in (False, True):
            s = Scenario({"A": (1, "S", ["X", "Y"]), "B": (1, "S", ["Z"])})
            if missing_dp:
                s.dom.objects["X"].points = {}
            else:
                del s.dom.objects["X"]
            s.switch("A")
            self.assertEqual(s.off(), ["Y"])
            self.assertTrue(s.dom.objects["A"].State().startswith("0;"))

    def test_debug_and_log_channel_protection(self):
        for path in ("normal", "night", "fallback"):
            with self.subTest(path=path):
                s = Scenario()
                messages = []
                s.env.update(log=True, DEBUG=True, WriteLine=messages.append)
                if path == "night":
                    s.dom.objects["A"].value = Text("0;S;SW;20/12;60;0;X")
                    s.switch("A", night=True)
                elif path == "fallback":
                    s.env["RVNListeAn"] = Text("B;")
                    exec(FALLBACK, s.env)
                else:
                    s.switch("A")
                self.assertIn("Raum B benötigt Schaltaktor", messages[-1])
                self.assertIn("Raum B benötigt Schaltaktor", s.env["logObj"].State())
        s = Scenario({"P-HKG-Raum-A": (1, "S", ["X"]),
                      "P-HKG-Raum-B": (1, "S", ["X"])},
                     entries=[entry("P-HKG-Raum-A", end=1200), entry("P-HKG-Raum-B")])
        messages = []
        s.env.update(vrp=Text("P-"), DEBUG=True, WriteLine=messages.append)
        s.switch("P-HKG-Raum-A")
        self.assertIn("Raum B benötigt Schaltaktor", messages[-1])

    def test_special_block_unchanged(self):
        special = SOURCE.split("  !// Sonderbefehl: -1", 1)[1].split(
            "  !//Ausschalten (Status ==> 0)", 1)[0]
        # SHA256 des unveränderten Sonderblocks aus feat/heizkalender vor dem Fix.
        self.assertEqual(hashlib.sha256(special.encode()).hexdigest(),
                         "e8f1b321305bfa145424c4224b6742a9092efd568249c5e8d771d6221991a898")


if __name__ == "__main__":
    unittest.main()
