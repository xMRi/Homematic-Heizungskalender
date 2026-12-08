# Ausschließlich lokale Fixtures, keine Bibliothek, CCU oder Netzwerk.
set cgi [lindex $argv 0]
set fixture [lindex $argv 1]
set querylog [lindex $argv 2]
set f [open $fixture r]
set responses [split [read $f] "\x1e"]
close $f
set response_index 0
# Lokale Tcl-Zeitbibliothek vor dem Sperren der Dateisuche laden.
clock format [clock seconds]
rename load real_load
proc load {args} {}
rename exec real_exec
proc exec {args} { error "exec im Prefix-Mock gesperrt" }
rename glob real_glob
proc glob {args} { return {} }
proc rega_script {query} {
    global responses response_index querylog
    set f [open $querylog a]
    puts $f $query
    close $f
    if {[string first {dom.GetObject("HK-Addon-Prefix")} $query] < 0} {
        error "Globale Auswahl fehlt"
    }
    # Feste installationsbezogene Abfragen müssen in ReGa verkettet werden.
    if {[regexp {dom\.GetObject\("HK[1234G-]} $query]} {
        # Einzige zulässige feste Ausnahme ist HK-Addon-Prefix.
        set checked [string map [list {dom.GetObject("HK-Addon-Prefix")} {}] $query]
        if {[regexp {dom\.GetObject\("HK[1234G-]} $checked]} { error "Unpräfigierte Abfrage" }
    }
    if {[string first {WriteLine("HKALERTS_V1")} $query] >= 0} {
        return "STDOUT \{HKALERTS_V1\nHKALERTS_END\n\} result \{\}"
    }
    set body [lindex $responses $response_index]
    incr response_index
    return "STDOUT \{$body\} result \{$body\}"
}
set env(QUERY_STRING) ""
source $cgi
