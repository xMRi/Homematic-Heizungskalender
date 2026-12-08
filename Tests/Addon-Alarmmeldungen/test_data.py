"""Echtes Tcl und übersetzte echte ReGa-Abfrage, kein CCU-Nachweis."""
import importlib.util
from pathlib import Path
import subprocess
import unittest

ROOT = Path("build/alarmmeldungen")
ROOT.mkdir(parents=True, exist_ok=True)
MODULE = "Addon/src/heizkalender/www/hkalerts-data.tcl"
spec = importlib.util.spec_from_file_location(
    "alarm_mock", "Tests/HS-Frostschutz/hsc_mock.py")
mock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mock)


class Text(mock.Text):
    def StartsWith(self, prefix):
        return self.startswith(prefix)

    def Replace(self, old, new):
        return Text(self.replace(old, new))

    def Substr(self, start, length=None):
        return Text(self[start:] if length is None else self[start:start + length])


class Variable:
    def __init__(self, name, value=True, kind=2, subtype=6, description=""):
        self.name, self.value = name, value
        self.kind, self.subtype, self.description = kind, subtype, description

    def Name(self): return Text(self.name)
    def Value(self): return Text(self.value) if isinstance(self.value, str) else self.value
    def ValueType(self): return self.kind
    def ValueSubType(self): return self.subtype
    def DPInfo(self): return Text(self.description)


def tcl(script):
    result = subprocess.run(["tclsh"], input=f"source {MODULE}\n" + script,
                            text=True, capture_output=True)
    if result.returncode or result.stderr:
        raise AssertionError(result.stdout + result.stderr)
    return result.stdout


# Capturer führt den produktiven Tcl-Reader aus, nicht einen Query-Nachbau.
QUERY = tcl('proc rega_script {query} { puts $query; return {STDOUT {HKALERTS_V1\nHKALERTS_END}} }\ncatch {hk_alerts_read}\n')
(ROOT / "query.hsc").write_text(QUERY)
COMPILED = mock.compile_hsc(QUERY)


def run_query(variables, prefix=None):
    class Collection:
        def EnumIDs(self): return list(range(len(variables)))

    class Dom:
        def GetObject(self, key):
            if key == "HK-Addon-Prefix":
                return None if prefix is None else Variable(key, prefix)
            if key == "SYSTEM_VARIABLES": return Collection()
            return variables[key]

    output = []
    scope = dict(Text=Text, dom=Dom(), ID_SYSTEM_VARIABLES="SYSTEM_VARIABLES",
                 ivtBinary=2, istAlarm=6, WriteLine=lambda value: output.append(str(value)))
    exec(COMPILED, scope)
    return "\n".join(output) + "\n"


def read_body(body):
    fixture = ROOT / "response.txt"
    fixture.write_text("STDOUT {" + body + "} result {}")
    return tcl(f'proc rega_script {{query}} {{ set f [open {fixture} r]; fconfigure $f -translation binary -encoding utf-8; set r [read $f]; close $f; return $r }}\n'
               'if {[catch {hk_alerts_read} records]} { puts ERROR } else {\n'
               'puts [llength $records]\nforeach record $records { foreach field $record { binary scan [encoding convertto utf-8 $field] H* hex; puts $hex } }\n}\n')


class DataTests(unittest.TestCase):
    def test_selection(self):
        variables = [Variable("HK2-B"), Variable("HK-A"), Variable("HK3-Off", False),
                     Variable("HK2-Logic", subtype=0), Variable("HK2-String", kind=20),
                     Variable("HKG-Raum-A"), Variable("UNREACH"), Variable("XHK2-Other"),
                     Variable("HK4-Alarm-Frostschutz", description="Frost"),
                     Variable("HK4-Aus", False), Variable("HK5-Fremd"), Variable("XHK4-Other")]
        self.assertEqual(read_body(run_query(variables)),
                         "3\n484b2d41\n\n484b322d42\n\n"
                         + "HK4-Alarm-Frostschutz".encode().hex() + "\n" + "Frost".encode().hex() + "\n")

    def test_hk4_prefix_exact(self):
        for prefix in ["", "A-", 'x\";[]$\\{}%-']:
            body = run_query([Variable(prefix + "HK4-Alarm-Frostschutz"),
                              Variable("other-HK4-Alarm-Frostschutz"),
                              Variable("HK4-Alarm-Frostschutz") if prefix else Variable("HK5-X")], prefix)
            expected = "1\n" + "HK4-Alarm-Frostschutz".encode().hex() + "\n\n"
            self.assertEqual(read_body(body), expected)

    def test_watchdog_with_hk4_prefix(self):
        for prefix in [None, "", "A-", 'x\";[]$\\{}%-']:
            p = prefix or ""
            body = run_query([
                Variable(p + "HK4-Alarm-Frostschutz", description="Frost"),
                Variable("WatchDog: no-internet", description="Netz"),
                Variable("WatchDog: Off", False),
                Variable("WatchDog: Logic", subtype=0),
                Variable("other-WatchDog: Fremd"),
            ], prefix)
            expected = "2\n" + "HK4-Alarm-Frostschutz".encode().hex() + "\n" + "Frost".encode().hex() + "\n"
            expected += "WatchDog: no-internet".encode().hex() + "\n" + "Netz".encode().hex() + "\n"
            self.assertEqual(read_body(body), expected)

    def test_prefix(self):
        for prefix in [None, "", "A-", 'x\";[]$\\{}%-']:
            p = prefix or ""
            body = run_query([Variable(p + "HK1-Alarm"), Variable("other-HK1-Alarm")], prefix)
            self.assertEqual(read_body(body), "1\n484b312d416c61726d\n\n")

    def test_roundtrip(self):
        description = 'äüé <>&\"\'\n\r\t{unbalanced %0A %7D %25 €'
        name = "HK2-{Alarm%09\n"
        result = read_body(run_query([Variable(name, description=description)]))
        self.assertEqual(result, "1\n" + name.encode().hex() + "\n" + description.encode().hex() + "\n")

    def test_native_crlf_protocol(self):
        # CCU3 3.89.11 / Tcl 8.2.3: Marker endeten im Read-only-Test
        # mit 0d vor 0a. Binärtranslation hält diesen Befund im Fixture fest.
        self.assertEqual(read_body("HKALERTS_V1\r\nHKALERTS_END\r\n"), "0\n")
        description = "Text\r\nZeile %0A"
        body = run_query([Variable("HK2-Alarm", description=description)]).replace("\n", "\r\n")
        self.assertEqual(read_body(body), "1\n484b322d416c61726d\n" + description.encode().hex() + "\n")

    def test_empty_and_invalid(self):
        self.assertEqual(read_body(run_query([])), "0\n")
        for body in ["", "HKALERTS_V2\nHKALERTS_END\n", "HKALERTS_V1\n",
                     "HKALERTS_V1\nHK2-X\t0\tx\nHKALERTS_END\n",
                     "HKALERTS_V1\nHK2-X\t1\t%ZZ\nHKALERTS_END\n",
                     "HKALERTS_V1\nHK2-X\t1\tx\textra\nHKALERTS_END\n"]:
            self.assertEqual(read_body(body), "ERROR\n")
        self.assertEqual(tcl('proc rega_script {q} {error secret}\nputs [catch {hk_alerts_read}]\n'), "1\n")
        self.assertEqual(tcl('puts [catch {hk_alerts_stdout {STDOUT broken}}]\nputs [catch {hk_alerts_stdout "STDOUT \\{"}]\n'), "1\n1\n")

    def test_readonly_source(self):
        for forbidden in [".State(", ".RTUpdate(", ".AlReceipt("]:
            self.assertNotIn(forbidden, QUERY)
        self.assertIn("alertVar.ValueSubType() == istAlarm", QUERY)
        self.assertIn('dom.GetObject("HK-Addon-Prefix")', QUERY)

    def test_lazy_load(self):
        self.assertEqual(tcl('proc rega_script {q} {return "STDOUT \\{HKALERTS_V1\\nHKALERTS_END\\}"}\n'
                             'rename load original_load\nproc load {args} {error unwanted-load}\n'
                             'puts [llength [hk_alerts_read]]\n'), "0\n")
        self.assertEqual(tcl('rename load original_load\nset loads 0\n'
                             'proc load {library} {global loads; incr loads; '
                             'if {![string equal $library tclrega.so]} {error wrong-library}; '
                             'proc rega_script {q} {return "STDOUT \\{HKALERTS_V1\\nHKALERTS_END\\}"}}\n'
                             'puts [llength [hk_alerts_read]]\nputs $loads\n'), "0\n1\n")


if __name__ == "__main__":
    unittest.main()
