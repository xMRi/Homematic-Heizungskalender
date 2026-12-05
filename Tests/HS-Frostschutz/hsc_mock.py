"""Begrenzte ausführbare HSC-Quellblock-Mocks, kein CCU-Laufzeittest."""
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

    continue bleibt in echten Python-Schleifen; nur die benötigte Teilmenge wird übersetzt.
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
            token = f"for {name} in {values}.Split(chr(9)):" if values.strip() == "RaumAktorenListe" else f"for {name} in {values}:"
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
    return compile("\n".join(lines), "<Begrenzter HSC-Mock>", "exec")


PREPARE = compile_hsc(SOURCE.split('string RVNListe = VarNamen.Replace',1)[1].split('!// Beginn aussere Schleife',1)[0].join(['string RVNListe = VarNamen.Replace', '']))
FLAG3 = compile_hsc("boolean FrostschutzAktiv=false;" + SOURCE.split(
    "boolean FrostschutzAktiv=false;", 1)[1].split("boolean istFrostschutz", 1)[0])
ENTRY_GATE = "fsRaumKonfiguriert=" + SOURCE.split("  fsRaumKonfiguriert=", 1)[1].split(
    "  GT =", 1)[0]
MAIN_LOOP = SOURCE.split('foreach(SLEintrag,SListe.Split("#")){', 1)[1]
ACTOR_LOOKUP = 'string RaumSchluessel =' + MAIN_LOOP.split(
    '  string RaumSchluessel =', 1)[1].split('  object objRVN =', 1)[0]
SWITCH = compile_hsc("foreach(testOnce, testLoop){\n" + ACTOR_LOOKUP + ENTRY_GATE + SOURCE.split(
    "  !//Ausschalten (Status ==> 0)", 1)[1].split(
    "\n}\n!// Ende äußere Schleife", 1)[0] + "\n}")
FALLBACK = compile_hsc(SOURCE.split('!// Laufe über alle Räume und prüfe',1)[1].split('\n',1)[1].split('!// -----------------------------------------------------------------',1)[0])
night = SOURCE.split("    if (aktuellerSchaltZustand!=1){", 1)[1].split(
    '\n  if(log){logObj.State("Ende Nachtabschaltung', 1)[0]
NIGHT = compile_hsc("foreach(testOnce, testLoop){\n" + ACTOR_LOOKUP + "if (aktuellerSchaltZustand!=1){"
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
    def __init__(self, rooms=None, entries=None, now=1200, flag=None, listing=None):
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
        if flag is not None:
            objects["HK2-Frostschutz-Aktiv"] = Point([], "Flag", flag)
        self.dom = mock.Dom(objects)
        entries = entries if entries is not None else [entry("A", end=1200), entry("B")]
        self.env = dict(dom=self.dom, VarNamen=Text(";".join(rooms) if listing is None else listing),
                        SListe=Text("#".join(entries)), NOW=now,
                        Text=Text, Time=Time, int=int, testLoop=[0],
                        log=False, DEBUG=False, RVNListeAn=Text(""),
                        Flag_Hand_Temp=False, GTStandard=12, vrp=Text(""),
                        system=System(), AGFParamIP=Text("SET_POINT_TEMPERATURE"),
                         logObj=Point([], "Log", Text("")), WriteLine=lambda text: None)
        exec(PREPARE, self.env)
        exec(FLAG3, self.env)

    def switch(self, name, row=None, night=False):
        rvi = self.dom.objects[name].State()
        mode = rvi.StrValueByIndex(";", 1)
        row = row or entry(name, end=1200)
        self.env.update(RVN=Text(name), RVI=rvi, HSFlag=mode,
                        aktuellerSchaltZustand=rvi.StrValueByIndex(";", 0).ToInteger(),
                        SLEintrag=row, SDFlag=row.StrValueByIndex(";", 3).ToFloat(),
                        EIN=row.StrValueByIndex(";", 4).ToTime().ToInteger(),
                        AUS=row.StrValueByIndex(";", 5).ToTime().ToInteger(),
                        Param=Text("SET_POINT_TEMPERATURE" if mode == "H" else "STATE"),
                        GT=12, RTemp=20, RaumLogName=Text(name))
        exec(NIGHT if night else SWITCH, self.env)

    def off(self):
        return [name for name, value in self.writes if value == 0]
