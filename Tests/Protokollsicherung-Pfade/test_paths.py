#!/usr/bin/env python3
"""Eng begrenzte Quelltext- und Shell-Argumenttests, kein HSC-Interpreter."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
import uuid

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Skripte/HK-SystemProtokoll sichern.hsc"
ESCAPE = r'''Replace("'", "'\\''")'''
TOKEN = re.compile(r'\s*("(?:\\.|[^"\\])*"|[A-Za-z][A-Za-z0-9]*|[#.,()])')


def expression(text, values):
    """Nur Strings, bekannte Variablen, # und exakt das vorhandene Replace."""
    tokens = []
    while text.strip():
        match = TOKEN.match(text)
        if not match:
            raise ValueError(text)
        tokens.append(match.group(1))
        text = text[match.end():]
    result = []
    while tokens:
        token = tokens.pop(0)
        if token.startswith('"'):
            value = json.loads(token)
        elif token in values:
            value = values[token]
            if tokens and tokens[0] == '.':
                expected = ['.', 'Replace', '(', '"\'"', ',', r'''"'\\''"''', ')']
                if tokens[:7] != expected:
                    raise ValueError(tokens)
                del tokens[:7]
                value = value.replace("'", "'\\''")
        else:
            raise ValueError(token)
        result.append(value)
        if not tokens:
            break
        if tokens.pop(0) != '#' or not tokens:
            raise ValueError(tokens)
    return ''.join(result)


def commands(source):
    lines = source.splitlines()
    check = next(line for line in lines if line.startswith('system.Exec("test -d'))
    expressions = [check[len('system.Exec('):].rsplit(', &stdout, &stderr);', 1)[0]]
    for line in lines:
        match = re.fullmatch(r'\s*cmd = ("(?:ls|rm|tail).*);', line)
        if match:
            expressions.append(match.group(1))
    if len(expressions) != 6:
        raise ValueError("Sechs fokussierte Befehlsausdrücke erwartet")
    counts = [2, 2, 1, 2, 1, 1]
    if [item.count(ESCAPE) for item in expressions] != counts:
        raise ValueError("Pfadargument ohne erwartetes Apostroph-Escaping")
    return expressions


def alarm_state_calls(source):
    """Nur Alarmgetter und TRUE-Setter innerhalb der ausdrücklich markierten Alarmblöcke."""
    without_alarms = re.sub(r'!// Alarm-Protokoll:[^\n]*\n.*?!// Ende Alarm-Protokoll',
                            '', source, flags=re.S)
    calls = re.findall(r'\b(\w+)\.State\(([^()]*)\)', source)
    if ('.State(' in without_alarms or not calls or len(calls) != source.count('.State(')
            or any(obj != 'objAlarm' or arg.strip() not in ('', 'true') for obj, arg in calls)):
        raise ValueError("State-Aufruf außerhalb der engen Alarm-Ausnahme")
    return calls


def mock():
    name, *args = sys.argv[2:]
    directory = Path(os.environ['RECORDS'])
    (directory / (str(uuid.uuid4()) + '.json')).write_text(json.dumps([name, args]))
    if name == 'ls' and '-w' in args:
        print('\n'.join(sorted(args[args.index('1') + 1:] if '-r' not in args
                               else args[args.index('-r') + 1:])))
    elif name == 'tail':
        if len(args) == 2:
            lines = sys.stdin.read().splitlines()
            if lines:
                print(lines[-1])
        else:
            print('Suchanker')


class PathTests(unittest.TestCase):
    def test_source_guards(self):
        source = SOURCE.read_text()
        commands(source)
        self.assertNotIn('aktDateTime', source)
        # Alarmmeldungen sind die einzige erlaubte Schreibausnahme, nicht Aktoren oder Heizdaten.
        alarm_state_calls(source)
        for unchanged in [
            'integer AnzahlDateien=30;', 'integer DEBUG=0;',
            'boolean bWoechentlicheLogs = true;', 'if (cnt>=AnzahlDateien){',
            'stmpDate = (stmpDate.ToTime().ToInteger()-((stmpDate.ToTime().Format("%u").ToInteger()-1)*86400)).ToTime().Format("%F");',
            'dateiname = pfad # prefix # aktDatum # ".log";',
            'letzterGeschriebenerDatensatz = stdout.Trim();',
            "system.Exec(\"logger -p user.info 'HK-Protokollsicherung: Alles fertig'\");",
        ]:
            self.assertIn(unchanged, source)

    def test_negative_mutations(self):
        source = SOURCE.read_text()
        for item in commands(source):
            with self.subTest(expression=item):
                with self.assertRaises(ValueError):
                    commands(source.replace(item, item.replace('.' + ESCAPE, '', 1), 1))

    def test_alarm_state_scope_rejects_unsafe_mutations(self):
        source = SOURCE.read_text()
        for unsafe in (source.replace('objAlarm.State(true)', 'objAlarm.State(false)', 1),
                       source.replace('objAlarm.State()', 'objAktor.State()', 1),
                       source.replace('objAlarm.State(true)', 'objAlarm.State((true))', 1),
                       source + '\nobjAlarm.State(true);\n',
                       source + '\ndom.GetObject("Aktor").State(true);\n'):
            with self.assertRaises(ValueError):
                alarm_state_calls(unsafe)

    def test_standard_commands(self):
        values = {'pfad': '/media/usb0/', 'prefix': 'HK-Log_',
                  'dateiname': '/media/usb0/HK-Log_2026-11-30.log'}
        for item in commands(SOURCE.read_text()):
            self.assertEqual(expression(item, values),
                             expression(item.replace('.' + ESCAPE, ''), values))
        for unsupported in ['dateiname #', 'dateiname.State()', 'unknown', '"x" + "y"']:
            with self.assertRaises(ValueError):
                expression(unsupported, values)

    def test_shell_roundtrips(self):
        build = ROOT / 'build'
        build.mkdir(exist_ok=True)
        expressions = commands(SOURCE.read_text())
        with tempfile.TemporaryDirectory(prefix='protokoll-pfade-', dir=build) as temporary:
            base = Path(temporary)
            for special in [False, True]:
                suffix = " O'Brien;$HOME`echo X`$(echo Y)&[*]?" if special else ''
                folder = base / ('usb' + suffix)
                folder.mkdir()
                prefix = 'HK-Log_' + suffix
                files = [str(folder / (prefix + date + '.log'))
                         for date in ['2026-11-23', '2026-11-30']]
                for file in files:
                    Path(file).touch()
                (folder / (prefix + 'ignorieren.txt')).touch()
                values = {'pfad': str(folder) + '/', 'prefix': prefix, 'dateiname': files[0]}
                for index, item in enumerate(expressions):
                    records = base / 'records'
                    records.mkdir(exist_ok=True)
                    values['dateiname'] = str(folder) if index == 0 else files[0]
                    cmd = expression(item, values)
                    # Ohne Apostrophe ist der erzeugte Standardbefehl bytegleich zum alten Ausdruck.
                    if not special:
                        self.assertEqual(cmd, expression(item.replace('.' + ESCAPE, ''), values))
                    env = dict(os.environ, RECORDS=str(records), PYTHON=sys.executable,
                               HARNESS=str(Path(__file__).resolve()))
                    harness = '''ls() { "$PYTHON" "$HARNESS" --mock ls "$@"; }
tail() { "$PYTHON" "$HARNESS" --mock tail "$@"; }
rm() { "$PYTHON" "$HARNESS" --mock rm "$@"; }
'''
                    run = subprocess.run(['/bin/sh', '-c', harness + cmd + '\nwait'],
                                         env=env, capture_output=True, text=True)
                    self.assertEqual(run.returncode, 0, run.stderr)
                    self.assertEqual(run.stderr, '')
                    arrived = [json.loads(path.read_text()) for path in records.glob('*.json')]
                    expected = [
                        [['ls', [str(folder)]]],
                        [['ls', ['-w', '1', '-r', *files]]],
                        [['rm', [files[0]]]],
                        [['ls', ['-w', '1', *files]], ['tail', ['-n', '1']]],
                        [['tail', ['-n', '1', files[0]]]],
                        [['tail', ['-n', '1', files[0]]]],
                    ][index]
                    self.assertEqual(sorted(arrived), sorted(expected))
                    if index == 0:
                        self.assertEqual(run.stdout, 'OK\n')
                    if index == 2:
                        self.assertTrue(cmd.endswith(' &'))
                    print(json.dumps({'sonderzeichen': special, 'befehl': index,
                                      'argv': arrived}, ensure_ascii=False))
                    for path in records.glob('*.json'):
                        path.unlink()


if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == '--mock':
        mock()
    else:
        unittest.main()
