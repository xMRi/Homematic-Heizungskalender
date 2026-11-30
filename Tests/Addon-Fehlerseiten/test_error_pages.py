"""Echte CGI-Fehlerseiten mit lokalem Tcl und absichtlich fehlschlagender ReGa."""

from pathlib import Path
import shutil
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[2]
PAGES = ("index", "hkconfig", "sysvars", "hkkurve")


def htmlquote(value):
    return (value.replace("&", "&amp;").replace("<", "&lt;")
            .replace(">", "&gt;").replace('"', "&quot;"))


def run_error_page(page, payload):
    script = f"set mock_error [binary format H* {payload.encode().hex()}]\n"
    script += """
rename load original_load
proc load {args} {}
set rega_calls 0
set payload_executed 0
set env(QUERY_STRING) ""
proc rega_script {script} {
    global rega_calls mock_error
    incr rega_calls
    error $mock_error
}
"""
    script += f"source Addon/src/heizkalender/www/{page}.cgi\n"
    script += 'puts stderr "CHECK:$rega_calls:$payload_executed"\n'
    return subprocess.run(
        [shutil.which("tclsh")], input=script, capture_output=True,
        text=True, cwd=ROOT, check=True,
    )


class ErrorPageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which("tclsh"):
            raise RuntimeError("tclsh fehlt, gezielte Prüfung nicht ausführbar")

    def test_actual_error_pages(self):
        for page in PAGES:
            for payload in ("ReGa-Testfehler", '<>&" $mock_error [set payload_executed 1]'):
                with self.subTest(page=page, payload=payload):
                    result = run_error_page(page, payload)
                    expected = (
                        "Content-Type: text/html; charset=iso-8859-1\n\n\n"
                        '<html><head><meta charset="iso-8859-1"></head><body><p>'
                        f"Fehler: ReGa nicht erreichbar. ({htmlquote(payload)})"
                        "</p></body></html>\n"
                    )
                    self.assertEqual(result.stdout, expected)
                    self.assertEqual(result.stderr, "CHECK:1:0\n")

    def test_sysvars_has_one_unchanged_early_htmlquote(self):
        source = (ROOT / "Addon/src/heizkalender/www/sysvars.cgi").read_text()
        definition = 'proc htmlquote {s} {\n    set s [string map {& &amp; < &lt; > &gt; \\" &quot;} $s]\n    return $s\n}'
        self.assertEqual(source.count("proc htmlquote {s}"), 1)
        self.assertIn(definition, source)
        self.assertLess(source.index(definition), source.index("if {[catch"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
