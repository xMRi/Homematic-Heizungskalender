#!/bin/tclsh
# Heizkalender-Addon: Raumübersicht mit Schaltliste
# Zielplattform: CCU3, Tcl 8.2.3
#
# Verwendete Systemvariablen:
#   HK2-Schaltliste      - Berechnete Heizvorgaenge je Raum, Eintraege mit # getrennt
#   HK2-Aussentemperatur - Gleitender Aussentemperatur-Durchschnitt fuer Vorheizzeit
#   HKG-Raum-*           - Raumvariablen (Status;Modus;Heiztyp;Wohlfuehltemp[/Grundtemp];
#                          Vorheizzeit[*Faktor];VorzeitAus[;Sensorkanal])
#
# Ablauf:
# 1. HKG-Raum-* auslesen: Status, Modus, Wohlfuehltemperatur, opt. Sensor-Kanal.
# 2. HK2-Schaltliste: nach urspruenglichem Terminbeginn sortiert je Raum anzeigen.
# 3. Vorlauf und Heizen ab aus demselben ersten chronologischen Eintrag ableiten.
#    Historische AT/IST-Felder dienen nicht als aktuelle Temperaturwerte.
# 4. Sensor-Kanal (Feld 6 der Raumvariable, optional): Ist-Temperatur und
#    Luftfeuchtigkeit direkt aus dem HomeMatic-Geraet lesen.

load tclrega.so
source [file join [file dirname [info script]] hkalerts.tcl]

proc htmlquote {s} {
    set s [string map {& &amp; < &lt; > &gt; \" &quot;} $s]
    return $s
}

# Unix-Timestamp -> "DD.MM.YYYY HH:MM"
proc format_ts {ts} {
    set t 0
    catch {set t [expr {int($ts)}]}
    if {$t <= 0} { return "" }
    return [clock format $t -format "%d.%m.%Y %H:%M"]
}

# "YYYY-MM-DD HH:MM:SS" -> Unix-Timestamp (Tcl 8.2 kompatibel)
proc parse_ts {s} {
    set s [string trim $s]
    if {[regexp {^(\d{4})-(\d{2})-(\d{2}) (\d{2}):(\d{2}):(\d{2})$} $s _ y mo d h mi sec]} {
        set t 0
        catch {set t [clock scan "${mo}/${d}/${y} ${h}:${mi}:${sec}"]}
        return $t
    }
    return 0
}

proc format_termin {ein_str aus_str} {
    if {[string equal $ein_str ""] && [string equal $aus_str ""]} { return "" }
    if {[string equal $aus_str ""]} { return [htmlquote $ein_str] }
    return "[htmlquote $ein_str] &ndash; [htmlquote $aus_str]"
}

proc format_hsflag {flag} {
    if {[string equal $flag "H"]}  { return "Heizen" }
    if {[string equal $flag "S"]}  { return "Schalten" }
    if {[string equal $flag "HS"]} { return "Heizen+Schalten" }
    return $flag
}

# ---------------------------------------------------------------------------
# Daten via ReGa laden: HK2-Schaltliste, Wetter und HKG-Raum-Variablen
# ---------------------------------------------------------------------------
proc extract_stdout {rega_raw} {
    set raw ""
    set stdout_start [string first "STDOUT " $rega_raw]
    if {$stdout_start < 0} { return $raw }
    set brace_start [expr {$stdout_start + 7}]
    set ob [format "%c" 123]
    set cb [format "%c" 125]
    set ch0 [string index $rega_raw $brace_start]
    if {![string equal $ch0 $ob]} { return $raw }
    set depth 0
    set brace_end -1
    set rlen [string length $rega_raw]
    set j $brace_start
    while {$j < $rlen} {
        set ch [string index $rega_raw $j]
        if {[string equal $ch $ob]} {
            incr depth
        } elseif {[string equal $ch $cb]} {
            incr depth -1
            if {$depth == 0} {
                set brace_end $j
                break
            }
        }
        incr j
    }
    if {$brace_end > $brace_start} {
        set raw [string range $rega_raw [expr {$brace_start+1}] [expr {$brace_end-1}]]
    }
    return $raw
}

set rega_script {
    string addonPrefix = "";
    var addonSelection = dom.GetObject("HK-Addon-Prefix");
    if (addonSelection) { addonPrefix = addonSelection.Value(); }
    WriteLine("===PREFIX===" # addonPrefix);
    string result = "";
    var sv1 = dom.GetObject(addonPrefix # "HK2-Schaltliste");
    var sv3 = dom.GetObject(addonPrefix # "HK2-Aussentemperatur");
    var sv3a = dom.GetObject(addonPrefix # "HK2-Aussentemperatur-Aktuell");
    var sv3m = dom.GetObject(addonPrefix # "HK2-Aussentemperatur-Prognose-Min");
    string sl = "";
    string at = "";
    if (sv1) { sl = sv1.Value(); }
    if (sv3) { at = sv3.Value(); }
    if (sv3a) { at = at # "\t" # sv3a.Value(); }
    if (sv3m) { at = at # "\t" # sv3m.Value(); }
    result = sl # "\n===SL===\n" # at # "\n===AT===\n";
    string id;
    foreach(id, dom.GetObject(ID_SYSTEM_VARIABLES).EnumUsedIDs()) {
        var sv = dom.GetObject(id);
        if (!sv) { continue; }
        string name = sv.Name();
        if (name.StartsWith(addonPrefix # "HKG-Raum-")) {
            result = result # name # "\t" # sv.Value() # "\n";
        }
    }
    result = result # "===TEMPS===\n";
    foreach(id, dom.GetObject(ID_SYSTEM_VARIABLES).EnumUsedIDs()) {
        var sv = dom.GetObject(id);
        if (!sv) { continue; }
        string name = sv.Name();
        if (name.StartsWith(addonPrefix # "HKG-Raum-")) {
            string val = sv.Value();
            string hsFlag = val.StrValueByIndex(";", 1);
            if ((hsFlag == "H") || (hsFlag == "HS")) {
                string sensor = val.StrValueByIndex(";", 6);
                if (sensor != "") {
                    var ch = dom.GetObject(sensor);
                    if (ch && (ch.IsTypeOf(OT_CHANNEL))) {
                        var dpTemp = ch.DPByHssDP("ACTUAL_TEMPERATURE");
                        if (!dpTemp) { dpTemp = ch.DPByHssDP("TEMPERATURE"); }
                        if (dpTemp) { result = result # name # "\tT\t" # dpTemp.State() # "\n"; }
                        var dpHum = ch.DPByHssDP("HUMIDITY");
                        if (dpHum) { result = result # name # "\tH\t" # dpHum.State() # "\n"; }
                    } elseif ((hsFlag == "HS") && ch && (ch.IsTypeOf(OT_VARDP) && (ch.ValueType()==ivtFloat) && (ch.ValueSubType()==istGeneric))) {
                        result = result # name # "\tT\t" # ch.State() # "\n";
                    }
                }
            }
        }
    }
    var sv6 = dom.GetObject(addonPrefix # "HK2-Aussentemperatur-Abrufzeit");
    string abruf = "";
    if (sv6) { abruf = sv6.Value(); }
    result = result # "\n===ABRUF===\n" # abruf;
    var sv7 = dom.GetObject(addonPrefix # "HK4-Frostschutz");
    string frost = "";
    if (sv7) { frost = sv7.Value(); }
    result = result # "\n===FROST===\n" # frost;
    WriteLine(result);
}

set rega_raw ""
if {[catch {set rega_raw [rega_script $rega_script]} err]} {
    puts "Content-Type: text/html; charset=iso-8859-1\r\n\r\n"
    puts "<html><head><meta charset=\"iso-8859-1\"></head><body><p>Fehler: ReGa nicht erreichbar. ([htmlquote $err])</p></body></html>"
    return
}
set raw [extract_stdout $rega_raw]
set raw [string map {\r\n \n} $raw]
set addon_prefix ""
if {[string equal [string range $raw 0 11] "===PREFIX==="]} {
    set prefix_end [string first "\n" $raw]
    set addon_prefix [string trimright [string range $raw 12 [expr {$prefix_end - 1}]] "\r"]
    set raw [string range $raw [expr {$prefix_end + 1}] end]
}

# Frostschutzanforderungen (optional): Semikolonliste vollstaendiger Raumvariablennamen.
set frost_sep "\n===FROST===\n"
set frost_requests {}
set pf [string first $frost_sep $raw]
if {$pf >= 0} {
    # Nur das Zeilenende der WriteLine-Ausgabe entfernen; Namen bleiben unveraendert.
    set frost_raw [string trimright [string range $raw [expr {$pf + [string length $frost_sep]}] end] "\r\n"]
    set raw [string range $raw 0 [expr {$pf - 1}]]
    foreach frost_item [split $frost_raw ";"] {
        if {![string equal $frost_item ""]} { lappend frost_requests $frost_item }
    }
}

# Abrufzeit der Aussentemperatur (optional) als letzten, eigenen Abschnitt abtrennen,
# damit die uebrigen Abschnitte unveraendert ausgewertet werden.
set abruf_sep "\n===ABRUF===\n"
set abruf_raw ""
set pa [string first $abruf_sep $raw]
if {$pa >= 0} {
    set abruf_raw [string trim [string range $raw [expr {$pa + [string length $abruf_sep]}] end]]
    set raw [string range $raw 0 [expr {$pa - 1}]]
}

# Schaltliste, Wetter, Raumwerte und aktuelle Sensorwerte trennen
set sl_sep    "\n===SL===\n"
set at_sep    "\n===AT===\n"
set temp_sep  "\n===TEMPS===\n"
set schaltliste_raw ""
set aussentemp_raw ""
set raumvars_raw ""
set temps_raw ""

set p1 [string first $sl_sep $raw]
if {$p1 >= 0} {
    set schaltliste_raw [string range $raw 0 [expr {$p1 - 1}]]
    set rest [string range $raw [expr {$p1 + [string length $sl_sep]}] end]
    set p2 [string first $at_sep $rest]
    if {$p2 >= 0} {
        set aussentemp_raw [string trim [string range $rest 0 [expr {$p2 - 1}]]]
        set rest2 [string range $rest [expr {$p2 + [string length $at_sep]}] end]
        set p3 [string first $temp_sep $rest2]
        if {$p3 >= 0} {
            set raumvars_raw [string range $rest2 0 [expr {$p3 - 1}]]
            set temps_raw [string range $rest2 [expr {$p3 + [string length $temp_sep]}] end]
        } else {
            set raumvars_raw $rest2
        }
    }
}

# ---------------------------------------------------------------------------
# HK2-Schaltliste: Raumvariable;Terminstart;Terminende;Sonderbefehl;
# Heizstart;Heizende;AT;IST, Eintraege mit # getrennt.
# Keine Zeitfilterung, keine Auswertung der historischen Temperaturfelder.
# ---------------------------------------------------------------------------
proc parse_hk2_ts {value} {
    set value [string trim $value]
    set ts [parse_ts $value]
    if {$ts <= 0} { return 0 }
    if {![string equal [clock format $ts -format "%Y-%m-%d %H:%M:%S"] $value]} { return 0 }
    return $ts
}

array set sl_by_room {}
foreach entry [split $schaltliste_raw "#"] {
    set fields [split [string trim $entry] ";"]
    if {[llength $fields] < 8} { continue }
    set rvar [string trim [lindex $fields 0]]
    if {[string equal $rvar ""]} { continue }
    set start_ts [parse_hk2_ts [lindex $fields 1]]
    set end_ts [parse_hk2_ts [lindex $fields 2]]
    if {$start_ts <= 0 || $end_ts <= 0} { continue }
    lappend sl_by_room($rvar) [list $start_ts $end_ts [parse_hk2_ts [lindex $fields 4]] [lindex $fields 3]]
}

proc entries_for_room {varname rooms_var} {
    upvar $rooms_var rooms
    if {![info exists rooms($varname)]} { return {} }
    return [lsort -index 0 -integer $rooms($varname)]
}

# Termintext eines Schaltlisteneintrags (Zeiten sind intern formatiert).
proc format_phase_termin {entry} {
    return [format_termin [format_ts [lindex $entry 0]] [format_ts [lindex $entry 1]]]
}

# Frostschutz angefordert: exakter Namensvergleich mit dem vollstaendigen Raumvariablennamen.
proc frost_requested {varname requests} {
    return [expr {[lsearch -exact $requests $varname] >= 0}]
}

# ---------------------------------------------------------------------------
# Ist-Temperaturen und Luftfeuchtigkeit parsen
# Format: HKG-Raum-XYZ \t T|H \t Wert
# ---------------------------------------------------------------------------
set ist_temps {}
set ist_humi  {}
foreach line [split $temps_raw "\n"] {
    set line [string trim $line]
    if {[string equal $line ""]} { continue }
    set parts [split $line "\t"]
    if {[llength $parts] < 3} { continue }
    set varname [lindex $parts 0]
    set typ     [lindex $parts 1]
    set tval    [lindex $parts 2]
    if {[string equal $typ "T"]} { lappend ist_temps $varname $tval }
    if {[string equal $typ "H"]} { lappend ist_humi  $varname $tval }
}

proc lookup_isttemp {rname ist_temps_var} {
    upvar $ist_temps_var it
    set idx [lsearch -exact $it $rname]
    if {$idx >= 0 && ($idx % 2) == 0} { return [lindex $it [expr {$idx + 1}]] }
    return ""
}

# ---------------------------------------------------------------------------
# HKG-Raum-Variablen parsen
# ---------------------------------------------------------------------------
set raeume {}
foreach line [split $raumvars_raw "\n"] {
    set line [string trim $line]
    if {[string equal $line ""]} { continue }
    set parts [split $line "\t"]
    if {[llength $parts] < 2} { continue }
    set varname [lindex $parts 0]
    set val     [lindex $parts 1]
    set fields [split $val ";"]
    set status  [string trim [lindex $fields 0]]
    set modus   [string trim [lindex $fields 1]]
    set tempfeld [string trim [lindex $fields 3]]
    set wtemp $tempfeld
    set slashpos [string first "/" $tempfeld]
    if {$slashpos >= 0} { set wtemp [string range $tempfeld 0 [expr {$slashpos - 1}]] }
    lappend raeume [list $varname $status $modus $wtemp]
}
set raeume [lsort -index 0 $raeume]

# ---------------------------------------------------------------------------
# HTML ausgeben
# ---------------------------------------------------------------------------
set hk_version "?"
catch {
    set vfh [open "/usr/local/addons/heizkalender/VERSION" r]
    gets $vfh hk_version
    close $vfh
    set hk_version [string trim $hk_version]
}
puts "Content-Type: text/html; charset=iso-8859-1\nContent-Language: de\nCache-Control: no-cache, no-store\n"
puts {<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="iso-8859-1">
  <meta name="viewport" content="width=device-width, initial-scale=1">}
puts "  <title>Raum&uuml;bersicht | Heizkalender ${hk_version}</title>"
puts {  <link rel="stylesheet" href="heizkalender.css">
  <link rel="apple-touch-icon" sizes="180x180" href="apple-touch-icon.png">
  <link rel="icon" type="image/png" sizes="32x32" href="favicon-32x32.png">
  <link rel="icon" type="image/png" sizes="16x16" href="favicon-16x16.png">
  <link rel="manifest" href="site.webmanifest">
  <script src="index.js" defer></script>
</head>
<body>
<div id="content">
  <div class="hk-header">
    <img src="hk-logo-200.png" height="50" alt="Heizkalender-Logo" class="hk-header-logo">
    <h1>Heizkalender</h1>
  </div>
  <nav class="hk-nav">
    <a href="index.cgi" class="active">Raum&uuml;bersicht</a>
    <a href="hkkurve.cgi">Heizkurve</a>
    <a href="hkrechner.cgi">Rechner</a>
    <a href="hkconfig.cgi">Einstellungen</a>
    <a href="hklog.cgi">HK-Log</a>
    <a href="syslog.cgi">Syslog</a>
    <a href="sysvars.cgi">Systemvariablen</a>
  </nav>}
puts [hk_alerts_render]

set deg "&deg;"
set aussentemp_str ""
set at_akt_str ""
set at_min_str ""
if {![string equal $aussentemp_raw ""]} {
    # Tab-separiert: Durchschnitt[\tAktuell[\tMin12h]]
    set at_parts [split $aussentemp_raw "\t"]
    set at_avg 0.0
    catch {set at_avg [expr {double([lindex $at_parts 0])}]}
    set aussentemp_str "[format "%.1f" $at_avg] ${deg}C"
    if {[llength $at_parts] >= 2 && ![string equal [lindex $at_parts 1] ""]} {
        set at_a 0.0
        catch {set at_a [expr {double([lindex $at_parts 1])}]}
        set at_akt_str "[format "%.1f" $at_a] ${deg}C"
    }
    if {[llength $at_parts] >= 3 && ![string equal [lindex $at_parts 2] ""]} {
        set at_m 0.0
        catch {set at_m [expr {double([lindex $at_parts 2])}]}
        set at_min_str "[format "%.1f" $at_m] ${deg}C"
    }
}

# Letzter erfolgreicher Wetterabruf (nur Anzeige, keine Auswirkung auf die Heizung).
# Ergebnis: Text (HTML-sicher, feste Entities) und Warnkennzeichen.
set abruf_text ""
set abruf_warn 0
# ReGa und Tcl verwenden dieselbe lokale CCU-Zeitzone.
# Die doppelte lokale Stunde bei Zeitumstellung ist nicht epocheneindeutig.
set abruf_ts [parse_ts $abruf_raw]
set abruf_roundtrip ""
set abruf_display ""
if {$abruf_ts > 0} {
    catch {set abruf_roundtrip [clock format $abruf_ts -format "%Y-%m-%d %H:%M:%S"]}
    catch {set abruf_display [format_ts $abruf_ts]}
}
if {[string equal $abruf_raw ""]} {
    set abruf_text "Abrufzeit unbekannt"
    set abruf_warn 1
} elseif {$abruf_ts <= 0 || ![string equal $abruf_roundtrip $abruf_raw] || [string equal $abruf_display ""]} {
    set abruf_text "Abrufzeit ung&uuml;ltig"
    set abruf_warn 1
} else {
    set abruf_now 0
    catch {set abruf_now [clock seconds]}
    set abruf_age [expr {$abruf_now - $abruf_ts}]
    if {$abruf_age < 0} {
        set abruf_text "Abrufzeit ung&uuml;ltig"
        set abruf_warn 1
    } else {
        set abruf_text "Letzter Wetterabruf: <strong>$abruf_display</strong>"
        if {$abruf_age > 10800} {
            append abruf_text ": <strong class=\"hk-warn\">Wetterabruf veraltet</strong>"
            set abruf_warn 1
        }
    }
}

# Temperaturzeile (Wetterhinweis): Text sammeln, Ausgabe oberhalb der Raumtabelle.
set hk_hint_html ""
if {![string equal $aussentemp_str ""]} {
    set at_line "Au&szlig;entemperatur (gleitender Durchschnitt): <strong>$aussentemp_str</strong>"
    if {![string equal $at_akt_str ""]} {
        append at_line " / Aktuell: <strong>$at_akt_str</strong>"
    }
    if {![string equal $at_min_str ""]} {
        append at_line " / Min. Prognose 12h: <strong>$at_min_str</strong>"
    }
    append at_line " / $abruf_text"
    set hk_hint_html [hk_note_trusted_html $at_line]
} elseif {![string equal $abruf_raw ""]} {
    # Keine Temperatur, aber ein Abrufwert ist gesetzt: Diagnose trotzdem zeigen
    set hk_hint_html [hk_note_trusted_html "Au&szlig;entemperatur: nicht verf&uuml;gbar / $abruf_text"]
}

# Schalter fuer Termindetails nur bei Raeumen mit mehreren Terminen.
# Ohne wirksames JavaScript bleibt er versteckt; alle Details sind dann offen.
set hk_multi_termine 0
foreach r $raeume {
    if {[llength [entries_for_room [lindex $r 0] sl_by_room]] > 1} {
        set hk_multi_termine 1
        break
    }
}

# Kopfzelle der Terminspalte; bei Mehrfachterminen mit Checkbox fuer alle Termindetails.
# Das Label bleibt ohne wirksames JavaScript versteckt; der Titel bleibt sichtbar.
set termin_th "<th class=\"col-sl-termin\">Termin"
if {$hk_multi_termine} {
    append termin_th "<label id=\"hk-termine-control\" class=\"hk-termin-kopf-control\" hidden><input type=\"checkbox\" id=\"hk-termine-toggle\" checked aria-controls=\"hk-termine-tabelle\"> Alle aufklappen</label>"
}
append termin_th "</th>"

# Temperaturzeile (Wetterhinweis) einmal oberhalb der Raumtabelle bzw. Leermeldung
if {![string equal $hk_hint_html ""]} {
    puts $hk_hint_html
}

if {[llength $raeume] == 0} {
    puts {  <p class="hk-empty">Keine Raum-Systemvariablen (HKG-Raum-*) gefunden.</p>}
} else {
    puts {  <div class="hk-table-scroll"><table id="hk-termine-tabelle" class="hk-table hk-schaltliste-table hk-has-header">}
    puts {    <colgroup>
      <col class="col-sl-status">
      <col class="col-sl-raum">
      <col class="col-sl-isttemp">
      <col class="col-sl-humi">
      <col class="col-sl-vorlauf">
      <col class="col-sl-heizenab">
      <col class="col-sl-termin">
      <col class="col-sl-temp">
      <col class="col-sl-modus">
    </colgroup>}
    puts "    <tr><th>Status</th><th>Raum</th><th>Ist-Temp.</th><th>Luftfeuchte</th><th>Vorlauf</th><th>Heizen ab</th>${termin_th}<th>Wohlf&uuml;hltemperatur</th><th>Modus</th></tr>"

    foreach r $raeume {
        set varname [lindex $r 0]
        set status  [lindex $r 1]
        set modus   [lindex $r 2]
        set wtemp   [lindex $r 3]
        set rname   [string range $varname [expr {[string length $addon_prefix] + 9}] end]

        set entries [entries_for_room $varname sl_by_room]
        set entry   {}
        if {[llength $entries] > 0} {
            set entry [lindex $entries 0]
        }

        switch -- $status {
            0 { set status_label "Aus" }
            1 { set status_label "Ein" }
            2 { set status_label "Dauer-Aus" }
            3 { set status_label "Dauer-Ein" }
            default { set status_label "Unbekannt" }
        }

        set rowclass ""
        if {[string equal $status "1"] || [string equal $status "3"]} {
            set rowclass " class=\"hk-sl-aktiv\""
            set status_cell "<td class=\"hk-sl-status-aktiv\"><span>&#9632;</span> $status_label"
        } else {
            set status_cell "<td class=\"hk-sl-status-inaktiv\"><span>&#9675;</span> $status_label"
        }
        set ein_str ""
        set aus_str ""

        if {[llength $entry] > 0} {
            set ein_i [lindex $entry 0]
            set aus_i [lindex $entry 1]
            set ein_str [format_ts $ein_i]
            set aus_str [format_ts $aus_i]
        }
        set isttemp_raw [lookup_isttemp $varname ist_temps]
        set isttemp_str ""
        if {![string equal $isttemp_raw ""]} {
            set t 0.0
            catch {set t [expr {double($isttemp_raw)}]}
            set isttemp_str "[format "%.1f" $t] ${deg}C"
        }
        set isttemp_raw2 [lookup_isttemp $varname ist_humi]
        set humi_str ""
        if {![string equal $isttemp_raw2 ""]} {
            set h 0.0
            catch {set h [expr {double($isttemp_raw2)}]}
            if {$h > 0} { set humi_str "[format "%.0f" $h] %" }
        }
        set wtemp_str ""
        if {![string equal $wtemp ""]} {
            set wt 0.0
            catch {set wt [expr {double($wtemp)}]}
            if {$wt > 0} { set wtemp_str "[format "%.1f" $wt] ${deg}C" }
        }

        # Termin-Spalte: ein - aus, bei mehreren Eintraegen als <details> aufklappbar
        # Anforderung aus HK4-Frostschutz: nur Warnsymbol vor dem Termin, keine Aussage zum Aktorzustand.
        set frost_on [frost_requested $varname $frost_requests]
        set frost_mark ""
        if {$frost_on} {
            set frost_mark "<span class=\"hk-frost-mark\" role=\"img\" aria-label=\"Frostschutz angefordert\" title=\"Frostschutz angefordert\">[hk_alerts_icon_warning]</span>"
        }
        if {[llength $entries] > 1} {
            set first_termin "$frost_mark[format_phase_termin [lindex $entries 0]]"
            set termin_cell "<details class=\"hk-termin-details\" open><summary>$first_termin</summary>"
            foreach e [lrange $entries 1 end] {
                set t [format_phase_termin $e]
                append termin_cell "<div>$t</div>"
            }
            append termin_cell "</details>"
        } elseif {[llength $entries] == 1} {
            set termin_cell "$frost_mark[format_phase_termin $entry]"
        } else {
            set termin_cell $frost_mark
        }
        if {$frost_on} {
            set termin_cell "<div class=\"hk-frost-request\">$termin_cell</div>"
        }

        set modus_str [format_hsflag $modus]
        set vorlauf_str ""
        set heiab_str ""
        if {[llength $entry] >= 3} {
            set heiab_t [lindex $entry 2]
            if {$heiab_t > 0} {
                set heiab_str [htmlquote [format_ts $heiab_t]]
                if {[lindex $entry 0] > 0} {
                    set vmin [expr {int(([lindex $entry 0] - $heiab_t) / 60.0)}]
                    if {$vmin != 0} { set vorlauf_str "[htmlquote $vmin]&nbsp;min" }
                }
            }
        }
        puts "    <tr${rowclass}>$status_cell</td><td>[htmlquote $rname]</td><td>$isttemp_str</td><td>[htmlquote $humi_str]</td><td>$vorlauf_str</td><td>$heiab_str</td><td class=\"col-sl-termin\">$termin_cell</td><td>$wtemp_str</td><td>[htmlquote $modus_str]</td></tr>"
    }
    puts {  </table></div>}
    puts [hk_note_trusted_html {Die Spalten &bdquo;Vorlauf&ldquo; und &bdquo;Heizen ab&ldquo;
    werden alle 5&nbsp;Minuten neu berechnet, bis die Heizphase beginnt. Ab
    Heizbeginn bleiben die Werte eingefroren und zeigen den tats&auml;chlichen Heizbeginn.}]
}

puts {</div>
</body>
</html>}
