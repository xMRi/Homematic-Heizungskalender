"""Gezielte Modell- und Quelltextprüfungen, keine ReGa-Ausführung."""

from pathlib import Path
import re
import unittest


SOURCE = Path("Tools/Tool-Heizgruppen Modus zurücksetzen.hsc")
GUARD = '''  if (device){
    if (device.Address()=="System"){
      continue;
    }
  }
'''


class Device:
    def __init__(self, address, name="Heizgruppe", kind="HmIP-HEATING", mode=0):
        self.address = address
        self.name = name
        self.kind = kind
        self.mode = mode
        self.type_reads = 0
        self.commands = []

    def hss_type(self):
        if self.address == "System":
            raise AssertionError("System.HssType() darf nicht abgefragt werden")
        self.type_reads += 1
        return self.kind


def process(device, debug=False, room_list="", variable_list="", automode=False):
    # Modell des gezielten Filters und der unveränderten Gruppenauswahl.
    if device:
        if device.address == "System":
            return
    if debug:
        device.hss_type()
    entries = room_list or variable_list
    new_mode = automode
    skip = False
    if entries:
        values = dict(entry.split("=", 1) for entry in entries.split(";"))
        value = values.get(device.name, values.get("*"))
        if value is None:
            skip = True
        else:
            new_mode = int(value) != 0
    if device.hss_type() == "HmIP-HEATING" and not skip:
        target = 0 if new_mode else 1
        if device.mode != target:
            device.commands.append(("CONTROL_MODE", target))


class SystemDeviceTests(unittest.TestCase):
    def test_system_never_reads_type_including_debug(self):
        for debug in (False, True):
            device = Device("System")
            process(device, debug=debug)
            self.assertEqual(device.type_reads, 0)
            self.assertEqual(device.commands, [])

    def test_other_addresses_keep_type_processing(self):
        for address in ("system", "System:1", "System ", "ABC123", ""):
            for debug in (False, True):
                device = Device(address, kind="OTHER")
                process(device, debug=debug)
                self.assertEqual(device.type_reads, 2 if debug else 1)
                self.assertEqual(device.commands, [])

    def test_group_only_changes_differing_mode(self):
        for automatic in (False, True):
            target = 0 if automatic else 1
            for current in (0, 1, 2):
                device = Device("ABC123", mode=current)
                process(device, automode=automatic)
                expected = [] if current == target else [("CONTROL_MODE", target)]
                self.assertEqual(device.commands, expected)

    def test_room_list_wildcard_variable_and_defaults(self):
        cases = [
            ({}, [("CONTROL_MODE", 1)]),
            ({"automode": True}, []),
            ({"room_list": "Heizgruppe=0;*=1"}, [("CONTROL_MODE", 1)]),
            ({"room_list": "Andere=0;*=1", "automode": False}, []),
            ({"room_list": "Andere=1;*=0"}, [("CONTROL_MODE", 1)]),
            ({"room_list": "Andere=0"}, []),
            ({"variable_list": "Heizgruppe=0"}, [("CONTROL_MODE", 1)]),
            ({"room_list": "Heizgruppe=1", "variable_list": "Heizgruppe=0"}, []),
            ({"room_list": "Heizgruppe=2"}, []),
        ]
        for options, expected in cases:
            with self.subTest(options=options):
                device = Device("ABC123")
                process(device, **options)
                self.assertEqual(device.commands, expected)

    def test_source_guard_precedes_first_type_read(self):
        source = SOURCE.read_text()
        start = source.index("  var device  = dom.GetObject(deviceid);\n")
        after = start + len("  var device  = dom.GetObject(deviceid);\n")
        self.assertTrue(source[after:].startswith(GUARD))
        self.assertLess(after + len(GUARD), source.index("device.HssType()"))
        self.assertEqual(source.count(GUARD), 1)

    def test_source_setter_defaults_and_no_boolean_shortcut_assignment(self):
        source = SOURCE.read_text()
        setters = re.findall(r'[^\n]*\.State\([^\n]*', source)
        self.assertEqual(len(setters), 4)  # Zwei Lesezugriffe, Modus setzen, Log schreiben.
        writes = re.findall(r'\.State\(([^\n)]*)\)', source)
        self.assertEqual([value for value in writes if value], [
            'zielModus',
            '"Moduskorrektur für Heizgruppe:" # device # " auf \\"" # zielName # "\\" setzen!"',
        ])
        self.assertIn('dom.GetObject(datapoint#".CONTROL_MODE").State(zielModus);', source)
        self.assertNotRegex(source, r'\.SET_POINT_TEMPERATURE[^\n]*\.State\(')
        self.assertNotRegex(source, r'boolean\s+\w+\s*=\s*[^;]*&&')
        for literal in ('string RaumListe                = "";',
                        'boolean automode                = false;',
                        'if (RaumListe==""){',
                        'iPos = RaumListe.Find(";*=");',
                        'if( currentstate != zielModus )'):
            self.assertIn(literal, source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
