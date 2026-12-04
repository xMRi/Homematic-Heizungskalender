#!/bin/tclsh
# Heizkalender-Addon: Heizkurvenkontrolle-Auswertung
# Zielplattform: CCU3, Tcl 8.2.3
#
# Verwendete Systemvariablen:
#   HKG-Raum-* - Raumvariablen; Suffix (z.B. "UG-Büro") wird als Raumname im
#                Dropdown verwendet und entspricht dem Raumname im Log-Format
#
# Ereignisdaten stammen NICHT aus Systemvariablen, sondern aus den HK-Log-Dateien
# auf dem USB-Stick (/media/usb0/HK-Log_*.log), gefiltert nach "HK-LogHeizkurvenkontrolle".
# Die Dateien werden von "HK-SystemProtokoll sichern.hsc" befuellt, das alle
# 29 Minuten laeuft. Die Anzeige im Addon kann daher bis zu 29 Minuten
# hinter dem aktuellen Geschehen zurueckliegen.

load tclrega.so
source [file join [file dirname [info script]] hkalerts.tcl]

proc htmlquote {s} {
    return [string map {& &amp; < &lt; > &gt; \" &quot;} $s]
}

proc extract_stdout {rega_raw} {
    set ob [format "%c" 123]
    set cb [format "%c" 125]
    set stdout_start [string first "STDOUT " $rega_raw]
    if {$stdout_start < 0} { return "" }
    set brace_start [expr {$stdout_start + 7}]
    if {![string equal [string index $rega_raw $brace_start] $ob]} { return "" }
    set depth 0
    set brace_end -1
    set rlen [string length $rega_raw]
    set j $brace_start
    while {$j < $rlen} {
        set ch [string index $rega_raw $j]
        if {[string equal $ch $ob]} { incr depth } \
        elseif {[string equal $ch $cb]} {
            incr depth -1
            if {$depth == 0} { set brace_end $j; break }
        }
        incr j
    }
    if {$brace_end > $brace_start} {
        return [string range $rega_raw [expr {$brace_start+1}] [expr {$brace_end-1}]]
    }
    return ""
}

proc fmt_delta {val} {
    if {$val >= 0} { return "+$val" }
    return $val
}

proc ereignis_class {ereignis delta rot_u gruen_v gruen_b rot_o} {
    # Nur Zieltemperatur-Ereignisse werden eingefaerbt (Issue #67).
    # Alle anderen Ereignisse nutzen den alternierenden Zeilenhintergrund.
    # Schwellwerte aus HK2-HKK-Zieltemperatur oder Defaults.
    if {[string equal $ereignis "Zieltemperatur"]} {
        set dval 0
        catch {
            set dstr [string map {min ""} $delta]
            set dval [expr {int($dstr)}]
        }
        if {$dval >= $gruen_v && $dval <= $gruen_b}  { return "hk-kurve-ziel-gruen" }
        if {($dval >= $rot_u && $dval < $gruen_v) || ($dval > $gruen_b && $dval <= $rot_o)} { return "hk-kurve-ziel-gelb" }
        return "hk-kurve-ziel-rot"
    }
    return ""
}

proc url_decode {s} {
    # Umlaute werden entfernt statt dekodiert. Grund: exec-Strings (Log-Daten
    # via grep) und Skript-Literale (\xfc) haben in Tcl 8.2 unterschiedliche
    # interne Repräsentationen, obwohl binary scan dasselbe Byte zeigt.
    # string first schlägt dann fehl. Lösung: Beide Seiten (filter_raum und
    # raumname) auf ASCII normalisieren via to_ascii; Vergleich ist dann
    # encoding-neutral.
    set s [string map {+ { }} $s]
    set s [string map {%FC {} %fc {} %E4 {} %e4 {} %F6 {} %f6 {}
                       %DC {} %dc {} %C4 {} %c4 {} %D6 {} %d6 {}
                       %DF {} %df {}} $s]
    regsub -all {%[0-9A-Fa-f]{2}} $s {} s
    return $s
}

proc to_ascii {s} {
    # Gegenstück zu url_decode: entfernt Non-ASCII aus exec-Strings damit
    # string first mit url_decode-Ergebnissen funktioniert.
    regsub -all {[^\x00-\x7f]} $s {} r
    return $r
}

proc log_raumname {logname} {
    # Extrahiert den Raumnamen aus dem Log-Format:
    #   "Resource(ID)"         -> Resource  (Raum = Ressource, Name wegoptimiert)
    #   "Resource(ID)-Raum"    -> Raum      (Multiraum, Raum != Ressource)
    # Damit filtert das Dropdown exakt auf den Raum, auch wenn der
    # Ressourcenname identisch zu einem Raumnamen ist (Issue #66).
    set cp [string first ")" $logname]
    if {$cp < 0} { return $logname }
    set rest [string range $logname [expr {$cp+1}] end]
    if {[string length $rest] > 1 && [string equal [string index $rest 0] "-"]} {
        return [string range $rest 1 end]
    }
    set op [string first "(" $logname]
    if {$op > 0} {
        return [string range $logname 0 [expr {$op-1}]]
    }
    return $logname
}

# ---------------------------------------------------------------------------
# Query-Parameter
# ---------------------------------------------------------------------------
set filter_raum "alle"
set filter_tage "1"
set filter_ereignis "alle"
set zeige_raumtemp 0

set query_string ""
catch {set query_string $env(QUERY_STRING)}

foreach param [split $query_string "&"] {
    set eqpos [string first "=" $param]
    if {$eqpos < 0} { continue }
    set key [string range $param 0 [expr {$eqpos-1}]]
    set val [string range $param [expr {$eqpos+1}] end]
    set val [url_decode $val]
    if {[string equal $key "raum"]} { set filter_raum $val }
    if {[string equal $key "ereignis"]} { set filter_ereignis $val }
    if {[string equal $key "raumtemperatur"]} {
        if {[string equal $val "1"]} { set zeige_raumtemp 1 } else { set zeige_raumtemp 0 }
    }
    if {[string equal $key "tage"]} {
        if {[string equal $val "0"] || [string equal $val "1"] || [string equal $val "24"] || [string equal $val "7"] || [string equal $val "30"] || [string equal $val "90"]} {
            set filter_tage $val
        }
    }
}

# ---------------------------------------------------------------------------
# Datums-Untergrenze (und ggf. Obergrenze)
# ---------------------------------------------------------------------------
# Bei tage=1 ("Heute"): ab Mitternacht des heutigen Tages, nicht "jetzt minus 24h"
# Bei tage=0 ("Gestern"): genau der gestrige Tag (datum_ab = gestern, datum_bis = heute)
# Bei tage=24 ("Letzte 24h"): exakter Timestamp-Vergleich, nicht Tagesgrenze
set datum_bis ""
set ts_ab ""
if {[string equal $filter_tage "0"]} {
    set gestern [expr {[clock seconds] - 86400}]
    set datum_ab  [clock format $gestern -format "%Y-%m-%d"]
    set datum_bis [clock format [clock seconds] -format "%Y-%m-%d"]
} elseif {[string equal $filter_tage "24"]} {
    set vor24h [expr {[clock seconds] - 86400}]
    set datum_ab [clock format $vor24h -format "%Y-%m-%d"]
    set ts_ab    [clock format $vor24h -format "%Y-%m-%d %H:%M:%S"]
} elseif {[string equal $filter_tage "1"]} {
    set datum_ab [clock format [clock seconds] -format "%Y-%m-%d"]
} else {
    set tage_secs [expr {int($filter_tage) * 86400}]
    set datum_ab [clock format [expr {[clock seconds] - $tage_secs}] -format "%Y-%m-%d"]
}

# ---------------------------------------------------------------------------
# USB-Stick: alle Log-Dateien im Zeitraum (neueste zuerst)
# ---------------------------------------------------------------------------
# Datei einschließen wenn Dateiname >= datum_ab minus 7 Tage. Wochendateien
# (Dateiname = Startdatum der Woche) können bis zu 7 Tage jüngere Einträge
# enthalten als der Dateiname andeutet. Die Zeilenebene filtert dann genau.
set usb_dir "/media/usb0"
set log_files {}
if {[file isdirectory $usb_dir]} {
    set tage_fuer_filter [expr {[string equal $filter_tage "0"] ? 1 : ([string equal $filter_tage "24"] ? 1 : int($filter_tage))}]
    set datei_filter_ab [clock format [expr {[clock seconds] - ($tage_fuer_filter + 7) * 86400}] -format "%Y-%m-%d"]
    foreach f [lsort -decreasing [glob -nocomplain "$usb_dir/HK-Log_*.log"]] {
        set fname [file tail $f]
        set fdate [string range $fname 7 16]
        if {$fdate >= $datei_filter_ab} {
            lappend log_files $fname
        }
    }
}

set hkk_src "HK-LogHeizkurvenkontrolle"

# ---------------------------------------------------------------------------
# Raumliste + optionale Zieltemperatur-Schwellen via ReGa
# Der Raumname im Log entspricht dem Suffix der HKG-Raum-*-Variable (z.B. "UG-Büro").
# HK2-HKK-Zieltemperatur (optional): "Kritisch-vor;Perfekt-von;Perfekt-bis;Kritisch-nach"
#   Default: -45;-20;5;15
# ---------------------------------------------------------------------------
set hkg_raw ""
if {[catch {set hkg_raw [extract_stdout [rega_script {
    string addonPrefix = "";
    var addonSelection = dom.GetObject("HK-Addon-Prefix");
    if (addonSelection) { addonPrefix = addonSelection.Value(); }
    WriteLine("===PREFIX===" # addonPrefix);
    string result = "";
    string id;
    foreach(id, dom.GetObject(ID_SYSTEM_VARIABLES).EnumUsedIDs()) {
        var sv = dom.GetObject(id);
        if (!sv) { continue; }
        string name = sv.Name();
        if (name.StartsWith(addonPrefix # "HKG-Raum-")) {
            result = result # name # "\n";
        }
    }
    WriteLine(result);
    var zs = dom.GetObject(addonPrefix # "HK2-HKK-Zieltemperatur");
    if (zs) {
        WriteLine("ZS:" # zs.Value());
    }
}]]} err]} {
    puts "Content-Type: text/html; charset=iso-8859-1\r\n\r\n"
    puts "<html><head><meta charset=\"iso-8859-1\"></head><body><p>Fehler: ReGa nicht erreichbar. ([htmlquote $err])</p></body></html>"
    return
}

# alle_raeume: Suffix von HKG-Raum-* (= Raumname im Log), nach Name sortiert
set addon_prefix ""
if {[string equal [string range $hkg_raw 0 11] "===PREFIX==="]} {
    set prefix_end [string first "\n" $hkg_raw]
    set addon_prefix [string trimright [string range $hkg_raw 12 [expr {$prefix_end - 1}]] "\r"]
    set hkg_raw [string range $hkg_raw [expr {$prefix_end + 1}] end]
}
set hkk_src "${addon_prefix}HK-LogHeizkurvenkontrolle"
# Zieltemperatur-Schwellen: Defaults nach Martins Vorgabe
set ziel_rot_unten -45
set ziel_gruen_von -20
set ziel_gruen_bis 5
set ziel_rot_oben  15

set alle_raeume {}
foreach line [split $hkg_raw "\n"] {
    set line [string trim $line]
    if {[string equal $line ""]} { continue }
    # Optionale Schwellwerte aus HK2-HKK-Zieltemperatur parsen
    if {[string match "ZS:*" $line]} {
        catch {
            set zsval [string range $line 3 end]
            set parts [split $zsval ";"]
            if {[llength $parts] == 4} {
                set ziel_rot_unten [expr {int([lindex $parts 0])}]
                set ziel_gruen_von [expr {int([lindex $parts 1])}]
                set ziel_gruen_bis [expr {int([lindex $parts 2])}]
                set ziel_rot_oben  [expr {int([lindex $parts 3])}]
            }
        }
        continue
    }
    set rname [string range $line [expr {[string length $addon_prefix] + 9}] end]
    if {[string equal $rname ""]} { continue }
    lappend alle_raeume [list $rname $rname]
}
set alle_raeume [lsort -index 1 $alle_raeume]

# ---------------------------------------------------------------------------
# Ereignisse einlesen (nur nach Submit, via grep)
# ---------------------------------------------------------------------------
set alle_ereignisse {}

if {[llength $log_files] > 0} {
    # grep liefert nur die relevanten Zeilen; das spart 99% der Laufzeit
    set fpaths {}
    foreach lf $log_files { lappend fpaths "$usb_dir/$lf" }
    set grep_lines {}
    catch {
        set grep_out [eval exec grep -h -F -- [list $hkk_src] $fpaths]
        set grep_lines [split $grep_out "\n"]
    }

    foreach line $grep_lines {
        set line [string trim $line]
        set parts [split $line "\t"]
        if {[llength $parts] < 3} { continue }
        set ts   [lindex $parts 0]
        set qsrc [lindex $parts 1]
        if {![string equal $qsrc $hkk_src]} { continue }
        set msg  [join [lrange $parts 2 end] "\t"]

        # Datum-Feinfilter
        set datum [string range $ts 0 9]
        if {![string equal $ts_ab ""]} {
            if {$ts < $ts_ab} { continue }
        } elseif {![string equal $datum_ab ""] && $datum < $datum_ab} { continue }
        if {![string equal $datum_bis ""] && $datum >= $datum_bis} { continue }

        set raumname   ""
        set ereignis   ""
        set delta      ""
        set ist        ""
        set ziel       ""
        set max_val    ""
        set at_val     ""

        set sep [string first " - " $msg]
        set dp  [string first ":" $msg]

        if {$sep >= 0 && ($dp < 0 || $dp > $sep)} {
            # Neues Format: "RaumName - Ereignis: ..."
            set raumname [string range $msg 0 [expr {$sep-1}]]
            set rest     [string range $msg [expr {$sep+3}] end]
        } else {
            set sp [string first " " $msg]
            if {$sp > 0 && ($dp < 0 || $sp < $dp)} {
                set raumname [string range $msg 0 [expr {$sp-1}]]
                set rest     [string range $msg [expr {$sp+1}] end]
            } else {
                set raumname ""
                set rest     ""
            }
        }

        if {![string equal $raumname ""] && ![string equal $rest ""]} {
            set cdp [string first ":" $rest]
            if {$cdp == 0} {
                # Fehler-Format: "RaumName - : Fehlermeldung"
                set ereignis "Fehler"
                set delta    [string trim [string range $rest 1 end]]
            } elseif {$cdp > 0} {
                set ereignis [string trim [string range $rest 0 [expr {$cdp-1}]]]
                set detail   [string trim [string range $rest [expr {$cdp+1}] end]]
                set c1 [string first "," $detail]
                if {[string equal $ereignis "Fehler"] || [string equal $ereignis "Termin entfernt"]} {
                    set delta $detail
                } elseif {$c1 < 0} {
                    set delta $detail
                } elseif {$c1 > 0} {
                    set delta [string trim [string range $detail 0 [expr {$c1-1}]]]
                    set rest2 [string trim [string range $detail [expr {$c1+1}] end]]
                    set ip [string first "Ist:" $rest2]
                    if {$ip >= 0} {
                        set after [string trim [string range $rest2 [expr {$ip+4}] end]]
                        set sp2 [string first " " $after]
                        if {$sp2 > 0} { set ist [string range $after 0 [expr {$sp2-1}]] } else { set ist $after }
                        set ist [string trimright $ist ","]
                    }
                    set zp [string first "Ziel:" $rest2]
                    if {$zp >= 0} {
                        set after [string trim [string range $rest2 [expr {$zp+5}] end]]
                        set c2 [string first "," $after]
                        if {$c2 > 0} { set ziel [string range $after 0 [expr {$c2-1}]] } else { set ziel $after }
                    }
                    set mp [string first "Max.:" $rest2]
                    if {$mp >= 0} {
                        set after [string trim [string range $rest2 [expr {$mp+5}] end]]
                        set sp4 [string first " " $after]
                        if {$sp4 > 0} { set max_val [string range $after 0 [expr {$sp4-1}]] } else { set max_val $after }
                        set max_val [string trimright $max_val ","]
                    }
                    set ap [string first "AT:" $rest2]
                    if {$ap >= 0} {
                        # AT ist immer das letzte Feld: alles nach "AT:" uebernehmen
                        set at_val [string trim [string range $rest2 [expr {$ap+3}] end]]
                    }
                }
            }
        } elseif {$dp > 0 && [string equal $raumname ""]} {
            set raumname [string range $msg 0 [expr {$dp-1}]]
            set ereignis "Fehler"
            set delta    [string trim [string range $msg [expr {$dp+1}] end]]
        } else {
            continue
        }

        set raumname [string trim $raumname]
        if {[string equal $raumname ""]} { continue }

        if {![string equal $filter_raum "alle"]} {
            if {![string equal $filter_raum [to_ascii [log_raumname $raumname]]]} { continue }
        }
        if {!$zeige_raumtemp && [string equal $ereignis "Raumtemperatur"]} { continue }
        if {![string equal $filter_ereignis "alle"] && ![string equal $ereignis $filter_ereignis]} { continue }

        lappend alle_ereignisse [list $raumname $ts $ereignis $delta $ist $ziel $max_val $at_val]
    }
}

set alle_ereignisse [lsort -index 1 $alle_ereignisse]

# ---------------------------------------------------------------------------
# HTML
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
puts "  <title>Heizkurvenkontrolle | Heizkalender ${hk_version}</title>"
puts {  <link rel="stylesheet" href="heizkalender.css">
  <link rel="apple-touch-icon" sizes="180x180" href="apple-touch-icon.png">
  <link rel="icon" type="image/png" sizes="32x32" href="favicon-32x32.png">
  <link rel="icon" type="image/png" sizes="16x16" href="favicon-16x16.png">
  <link rel="manifest" href="site.webmanifest">
</head>
<body>
<div id="content">
  <div class="hk-header">
    <img src="hk-logo-200.png" height="50" alt="Heizkalender-Logo" class="hk-header-logo">
    <h1>Heizkalender</h1>
  </div>
  <nav class="hk-nav">
    <a href="index.cgi">Raum&uuml;bersicht</a>
    <a href="hkkurve.cgi" class="active">Heizkurve</a>
    <a href="hkrechner.cgi">Rechner</a>
    <a href="hkconfig.cgi">Einstellungen</a>
    <a href="hklog.cgi">HK-Log</a>
    <a href="syslog.cgi">Syslog</a>
    <a href="sysvars.cgi">Systemvariablen</a>
  </nav>}
puts [hk_alerts_render]

puts {  <div class="hk-log-controls">}
puts "    <form method=\"get\" action=\"hkkurve.cgi\">"
puts {      <fieldset>}
puts {        <legend>Filter</legend>}
puts "        <label>Zeitraum: <select name=\"tage\">"
foreach {tval tlabel} {1 "Heute" 0 "Gestern" 24 "Letzte 24 Stunden" 7 "Letzte 7 Tage" 30 "Letzte 30 Tage" 90 "Letzte 90 Tage"} {
    set sel [expr {[string equal $tval $filter_tage] ? " selected" : ""}]
    puts "          <option value=\"$tval\"${sel}>$tlabel</option>"
}
puts "        </select></label> &nbsp;"
puts "        <label>Raum: <select name=\"raum\">"
set sel [expr {[string equal $filter_raum "alle"] ? " selected" : ""}]
puts "          <option value=\"alle\"${sel}>Alle R&auml;ume</option>"
foreach pair $alle_raeume {
    set name [lindex $pair 0]
    set sel [expr {[string equal [to_ascii $name] $filter_raum] ? " selected" : ""}]
    puts "          <option value=\"[htmlquote $name]\"${sel}>[htmlquote $name]</option>"
}
puts "        </select></label> &nbsp;"
puts "        <label>Ereignis: <select name=\"ereignis\">"
foreach {eval elabel} {
    alle        "Alle Ereignisse"
    Heizbeginn  "Heizbeginn"
    Terminbeginn "Terminbeginn"
    Zieltemperatur "Zieltemperatur"
    Heizende    "Heizende"
    Terminende  "Terminende"
    {Termin entfernt} "Termin entfernt"
    Fehler      "Fehler"
} {
    set sel [expr {[string equal $eval $filter_ereignis] ? " selected" : ""}]
    puts "          <option value=\"[htmlquote $eval]\"${sel}>[htmlquote $elabel]</option>"
}
puts "        </select></label> &nbsp;"
set chk [expr {$zeige_raumtemp ? " checked" : ""}]
puts "        <label><input type=\"checkbox\" name=\"raumtemperatur\" value=\"1\"${chk}> Raumtemperatur anzeigen</label> &nbsp;"
puts "        <button type=\"submit\">Anzeigen</button>"
puts {      </fieldset>}
puts "    </form>"
puts {  </div>}

if {[llength $log_files] == 0} {
    puts {  <p class="hk-empty">Kein USB-Stick gefunden oder keine HK-Log-Dateien vorhanden.</p>}
} elseif {[llength $alle_ereignisse] == 0} {
    puts {  <p class="hk-empty">Keine Eintr&auml;ge f&uuml;r den gew&auml;hlten Zeitraum.</p>}
} else {
    set deg "&deg;"
    set n_dateien [llength $log_files]
    puts "  <p class=\"hk-log-info\">[llength $alle_ereignisse] Eintr&auml;ge aus $n_dateien Datei(en) im gew&auml;hlten Zeitraum</p>"
    puts {  <div class="hk-table-scroll"><table class="hk-table hk-kurve-table hk-has-header">}
    puts {    <colgroup>
      <col class="col-kurve-raum">
      <col class="col-kurve-ts">
      <col class="col-kurve-ereignis">
      <col class="col-kurve-delta">
      <col class="col-kurve-ist">
      <col class="col-kurve-ziel">
      <col class="col-kurve-max">
      <col class="col-kurve-at">
    </colgroup>}
    puts {    <tr><th>Raum</th><th>Zeitpunkt</th><th>Ereignis</th><th>&Delta; min (Terminbeginn)</th><th>Ist-Temperatur</th><th>Ziel-Temperatur</th><th>Max.-Temperatur</th><th>Au&szlig;entemperatur</th></tr>}

    foreach ev $alle_ereignisse {
        set raumname   [lindex $ev 0]
        set ts         [lindex $ev 1]
        set ereignis   [lindex $ev 2]
        set delta      [lindex $ev 3]
        set ist        [lindex $ev 4]
        set ziel       [lindex $ev 5]
        set max_val    [lindex $ev 6]
        set at_val     [lindex $ev 7]

        set eclass [ereignis_class $ereignis $delta $ziel_rot_unten $ziel_gruen_von $ziel_gruen_bis $ziel_rot_oben]
        set rowcls [expr {![string equal $eclass ""] ? " class=\"$eclass\"" : ""}]

        set ist_str  [expr {![string equal $ist  ""] ? "$ist ${deg}C" : ""}]
        set ziel_str [expr {![string equal $ziel ""] ? "$ziel ${deg}C" : ""}]
        set max_str  [expr {![string equal $max_val ""] ? "$max_val ${deg}C" : ""}]
        set at_str ""
        if {![string equal $at_val ""]} {
            set at_str "${at_val} ${deg}C"
        }
        set delta_str $delta
        if {[string equal $ereignis "Fehler"] || [string equal $ereignis "Termin entfernt"]} {
            set max_str ""
        }

        # Indikator: Dreieck in der Ist-Temperatur-Spalte
        set indikator ""
        if {([string equal $ereignis "Terminbeginn"] || [string equal $ereignis "Terminende"]) \
                && ![string equal $ist ""] && ![string equal $ziel ""]} {
            set ist_num  0
            set ziel_num 0
            catch {set ist_num  [expr {double($ist)}]}
            catch {set ziel_num [expr {double($ziel)}]}
            if {$ist_num < $ziel_num} {
                set indikator { <span class="hk-ind-err">&#9660;</span>}
            } else {
                set indikator { <span class="hk-ind-ok">&#9650;</span>}
            }
        }

        puts "    <tr${rowcls}>"
        puts "      <td>[htmlquote $raumname]</td>"
        puts "      <td>[htmlquote $ts]</td>"
        puts "      <td>[htmlquote $ereignis]</td>"
        if {[string equal $ereignis "Fehler"] || [string equal $ereignis "Termin entfernt"]} {
            puts "      <td colspan=\"5\">[htmlquote $delta_str]</td>"
        } else {
            puts "      <td>[htmlquote $delta_str]</td>"
            puts "      <td>${ist_str}${indikator}</td>"
            puts "      <td>${ziel_str}</td>"
            puts "      <td>${max_str}</td>"
            puts "      <td>${at_str}</td>"
        }
        puts "    </tr>"
    }
    puts {  </table></div>}
}

puts [hk_note_trusted_html {<strong>&Delta; min (Terminbeginn):</strong> Minuten relativ zum Terminbeginn: negativ = p&uuml;nktlich (vor Terminbeginn), positiv = versp&auml;tet (nach Terminbeginn).<br>Beispiel: Terminbeginn -15min bedeutet, der Raum war 15 Minuten vor dem Termin auf Temperatur.<br>Beispiel: Heizende +90min bedeutet, die Heizung schaltete 90 Minuten nach Terminbeginn ab (nicht die Termindauer, da VorzeitAus abgezogen wird).}]
puts [hk_note_trusted_html {Da <em>HK-SystemProtokoll sichern.hsc</em> alle 29 Minuten l&auml;uft, kann die Anzeige bis zu 29 Minuten hinter dem aktuellen Geschehen zur&uuml;ckliegen.}]
puts {  <fieldset class="hk-legende-fieldset">}
puts {    <legend>Legende</legend>}
puts "    <p class=\"hk-sl-legende\">"
puts "      <span class=\"hk-kurve-ziel-gruen hk-kurve-badge\">Zieltemp. perfekt ([fmt_delta $ziel_gruen_von]&hellip;[fmt_delta $ziel_gruen_bis] min)</span>"
puts "      <span class=\"hk-kurve-ziel-gelb hk-kurve-badge\">Zieltemp. akzeptabel ([fmt_delta $ziel_rot_unten]&hellip;[fmt_delta $ziel_gruen_von] oder [fmt_delta $ziel_gruen_bis]&hellip;[fmt_delta $ziel_rot_oben] min)</span>"
puts "      <span class=\"hk-kurve-ziel-rot hk-kurve-badge\">Zieltemp. kritisch (&lt; [fmt_delta $ziel_rot_unten] oder &gt; [fmt_delta $ziel_rot_oben] min)</span>"
puts "    </p>"
puts {  </fieldset>}

puts {</div>
</body>
</html>}
