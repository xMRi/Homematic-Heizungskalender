# Nur lesende Alarmabfrage. Keine HTML-Ausgabe und keine Quittierung.
proc hk_alerts_stdout {raw} {
    set start [string first "STDOUT " $raw]
    if {$start < 0} { error "Alarmantwort ohne STDOUT" }
    set start [expr {$start + 7}]
    set ob [format "%c" 123]
    set cb [format "%c" 125]
    if {![string equal [string index $raw $start] $ob]} { error "Alarmantwort ungueltig" }
    set depth 0
    for {set i $start} {$i < [string length $raw]} {incr i} {
        set ch [string index $raw $i]
        if {[string equal $ch $ob]} { incr depth }
        if {[string equal $ch $cb]} {
            incr depth -1
            if {$depth == 0} { return [string range $raw [expr {$start + 1}] [expr {$i - 1}]] }
        }
    }
    error "Alarmantwort unvollstaendig"
}

# Genau ein Durchlauf: ein originales %0A bleibt nach %25-Dekodierung Text.
proc hk_alerts_decode {text} {
    set result ""
    for {set i 0} {$i < [string length $text]} {incr i} {
        set ch [string index $text $i]
        if {[string equal $ch "%"]} {
            set code [string range $text [expr {$i + 1}] [expr {$i + 2}]]
            switch -- $code {
                25 { set ch "%" }
                09 { set ch "\t" }
                0D { set ch "\r" }
                0A { set ch "\n" }
                7B { set ch [format "%c" 123] }
                7D { set ch [format "%c" 125] }
                default { error "Unbekannte Alarmkodierung" }
            }
            incr i 2
        } elseif {[string equal $ch [format "%c" 123]] || [string equal $ch [format "%c" 125]] || [string equal $ch "\r"]} {
            error "Unkodiertes Alarmzeichen"
        }
        append result $ch
    }
    return $result
}

proc hk_alerts_read {} {
    # Logseiten brauchen ReGa erst hier; vorhandene Befehle (auch Mocks)
    # bleiben unveraendert. Ladefehler werden vom UI-Wrapper abgefangen.
    if {[llength [info commands rega_script]] == 0} {
        load tclrega.so
    }
    set query {
        string addonPrefix = "";
        var addonSelection = dom.GetObject("HK-Addon-Prefix");
        if (addonSelection) { addonPrefix = addonSelection.Value(); }
        string alertId;
        string alertName;
        string alertDescription;
        WriteLine("HKALERTS_V1");
        foreach(alertId, dom.GetObject(ID_SYSTEM_VARIABLES).EnumIDs()) {
            var alertVar = dom.GetObject(alertId);
            if (alertVar) {
                if ((alertVar.ValueType() == ivtBinary) && (alertVar.ValueSubType() == istAlarm)) {
                    if (alertVar.Value()) {
                        alertName = alertVar.Name();
                        boolean isWatchDogAlarm = alertName.StartsWith("WatchDog:");
                        if ((isWatchDogAlarm) || (((alertName.StartsWith(addonPrefix # "HK-")) || (alertName.StartsWith(addonPrefix # "HK1-"))) || ((alertName.StartsWith(addonPrefix # "HK2-")) || ((alertName.StartsWith(addonPrefix # "HK3-")) || (alertName.StartsWith(addonPrefix # "HK4-")))))) {
                            if (!isWatchDogAlarm) {
                                alertName = alertName.Substr(addonPrefix.Length());
                            }
                            alertDescription = alertVar.DPInfo();
                            alertName = alertName.Replace("%", "%25").Replace("\t", "%09").Replace("\r", "%0D").Replace("\n", "%0A").Replace("{", "%7B").Replace("}", "%7D");
                            alertDescription = alertDescription.Replace("%", "%25").Replace("\t", "%09").Replace("\r", "%0D").Replace("\n", "%0A").Replace("{", "%7B").Replace("}", "%7D");
                            WriteLine(alertName # "\t1\t" # alertDescription);
                        }
                    }
                }
            }
        }
        WriteLine("HKALERTS_END");
    }
    set body [hk_alerts_stdout [rega_script $query]]
    # Native ReGa WriteLine liefert CRLF. Nutzdaten-CR/LF sind bereits
    # prozentkodiert, daher nur echte Protokoll-Zeilenenden normalisieren.
    set body [string map [list "\r\n" "\n"] $body]
    # WriteLine liefert einen abschliessenden Zeilenumbruch, sonst nichts entfernen.
    if {[string equal [string index $body end] "\n"]} { set body [string range $body 0 end-1] }
    set lines [split $body "\n"]
    if {![string equal [lindex $lines 0] "HKALERTS_V1"] || ![string equal [lindex $lines end] "HKALERTS_END"]} {
        error "Unbekanntes Alarmprotokoll"
    }
    set entries {}
    foreach row [lrange $lines 1 end-1] {
        set fields [split $row "\t"]
        if {[llength $fields] != 3 || ![string equal [lindex $fields 1] "1"]} { error "Ungueltiger Alarmeintrag" }
        set name [hk_alerts_decode [lindex $fields 0]]
        if {![regexp {^(HK([1234])?-|WatchDog:)} $name]} {
            error "Ungueltiger Alarmname"
        }
        lappend entries [list $name [hk_alerts_decode [lindex $fields 2]]]
    }
    return [lsort -ascii -index 0 $entries]
}
