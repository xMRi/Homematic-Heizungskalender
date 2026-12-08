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

    def Format(self, pattern):
        return Text(datetime.fromtimestamp(self.value, timezone.utc).strftime(pattern))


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
        token = token.replace("SDFlag.ToFloat()", "float(SDFlag)")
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


class Number(float):
    def ToInteger(self):
        return int(self)


class Point(mock.DP):
    def State(self, *args):
        value = super().State(*args)
        return Number(value) if isinstance(value, (int, float)) else value


class Channel(mock.Channel):
    def IsTypeOf(self, type_id):
        return type_id == "CHANNEL"

    def __init__(self, identity, point):
        super().__init__({"STATE": point, "SET_POINT_TEMPERATURE": point})
        self.identity = identity

    def ID(self):
        return self.identity


class Variable(mock.SystemVariable):
    def IsTypeOf(self, type_id):
        return type_id == "VARDP"


class AlarmVariable(Variable):
    def IsTypeOf(self, type_id):
        return type_id == "ALARMDP"


class System:
    def IsVar(self, name):
        return False


def entry(room, start=0, end=2000, sd=0):
    return Text(f"{room};s;e;{sd};{Time(start)};{Time(end)}")
