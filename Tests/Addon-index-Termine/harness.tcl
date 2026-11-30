# Lokaler CGI-Test, keine ReGa-Verbindung. Eingabebody kommt über stdin.
set cgi [lindex $argv 0]
fconfigure stdin -translation binary
set body [read stdin]
set fixed_now [clock scan "11/25/2026 12:00:00"]
proc load {args} {}
rename clock real_clock
proc clock {args} {
    global fixed_now
    if {[string equal [lindex $args 0] "seconds"]} { return $fixed_now }
    return [uplevel 1 [concat real_clock $args]]
}
proc rega_script {script} {
    global body
    # Optionaler Variablen-Mock: die wirkliche Query entscheidet ueber HK1/HK2.
    if {[string equal [string range $body 0 8] "===MOCK=="]} {
        set parts [split [string range $body 9 end] "\x1e"]
        set sl ""
        if {[string first {addonPrefix # "HK2-Schaltliste"} $script] >= 0} {
            set sl [lindex $parts 1]
        } elseif {[string first {addonPrefix # "HK1-Schaltliste"} $script] >= 0} {
            set sl [lindex $parts 0]
        }
        set body "$sl\n===SL===\n[lindex $parts 2]"
    }
    return "STDOUT \{$body\} sessionId {}"
}
source $cgi
