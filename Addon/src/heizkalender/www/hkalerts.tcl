# Heizkalender-Addon: Anzeige der Heizkalender-Alarme und Hinweise
# Zielplattform: CCU3, Tcl 8.2.3
#
# Rein lesende HTML-Ausgabe direkt unter dem Menue (nav.hk-nav).
# Die Daten liefert hkalerts-data.tcl ueber hk_alerts_read.
# Feste Ausgabetexte und Icons sind ASCII-basiert (SVG und Entities).
# Deutsche Umlaute externer Texte werden als ASCII-HTML-Entities ausgegeben.

set hk_alerts_dir [file dirname [info script]]

# Eigene Maskierung, kollidiert nicht mit htmlquote der CGI-Seiten.
proc hk_alerts_htmlquote {s} {
    # Ein Durchlauf: erzeugte Entities nicht erneut maskieren, rohe Entities bleiben Text.
    # Unicode-Escapes vermeiden Nicht-ASCII-Literale im Tcl-Quelltext der Ausgabe.
    return [string map [list & &amp\; < &lt\; > &gt\; \" &quot\; \
        \u00e4 &auml\; \u00f6 &ouml\; \u00fc &uuml\; \
        \u00c4 &Auml\; \u00d6 &Ouml\; \u00dc &Uuml\; \u00df &szlig\;] $s]
}

proc hk_alerts_icon_warning {} {
    return {<svg class="hk-alert-icon" viewBox="0 0 16 16" width="16" height="16" aria-hidden="true" focusable="false"><path fill="currentColor" d="M8 1L0.5 14.5h15L8 1zm-0.75 4.5h1.5v4.5h-1.5V5.5zm0 5.75h1.5v1.5h-1.5v-1.5z"/></svg>}
}

proc hk_alerts_icon_note {} {
    return {<svg class="hk-alert-icon" viewBox="0 0 16 16" width="16" height="16" aria-hidden="true" focusable="false"><path fill="currentColor" d="M0 8a8 8 0 1 1 16 0A8 8 0 0 1 0 8Zm8-6.5a6.5 6.5 0 1 0 0 13 6.5 6.5 0 0 0 0-13ZM6.5 7.75A.75.75 0 0 1 7.25 7h1a.75.75 0 0 1 .75.75v2.75h.25a.75.75 0 0 1 0 1.5h-2a.75.75 0 0 1 0-1.5h.25v-2h-.25a.75.75 0 0 1-.75-.75ZM8 6a1 1 0 1 1 0-2 1 1 0 0 1 0 2Z"/></svg>}
}

# Anzeigename je bekanntem Alarm (feste Liste, HTML mit Entities).
# Unbekannte Namen erscheinen unveraendert (maskiert).
proc hk_alerts_title_html {name} {
    switch -exact -- $name {
        "HK-Alarm-Protokollsicherung" { return "Alarm Protokollsicherung" }
        "HK-Alarm-Aussentemperatur"   { return "Alarm Au&szlig;entemperatur" }
        "HK-Alarm-Termineinlesen"    { return "Alarm Termineinlesen" }
        "HK-Alarm-Temperaturabfrage"  { return "Alarm Temperaturabfrage" }
        "HK4-Alarm-Frostschutz"         { return "Alarm Frostschutz" }
    }
    return [hk_alerts_htmlquote $name]
}

# Warnboxen: alarms = Liste aus {name description}, nur aktive HK-Alarme.
# Jeder Alarm erhaelt eine eigene Box. Leere Liste ergibt keine Ausgabe.
# Texte sind externe Rohwerte und werden maskiert.
proc hk_alerts_html {alarms} {
    set out ""
    foreach alarm $alarms {
        set name [lindex $alarm 0]
        set desc [string trim [lindex $alarm 1]]
        set title [hk_alerts_title_html $name]
        if {![string equal $out ""]} { append out "\n" }
        append out "<div class=\"hk-alert hk-alert-warning\" role=\"region\" aria-label=\"$title\">\n"
        append out "  <p class=\"hk-alert-title\">[hk_alerts_icon_warning]<span>$title</span></p>\n"
        if {![string equal $desc ""]} {
            append out "  <p class=\"hk-alert-text\">[hk_alerts_htmlquote $desc]</p>\n"
        }
        append out "</div>"
    }
    return $out
}

# Hinweisblock (blau, i): allgemeiner Hinweis, message ist ein Rohtext.
proc hk_note_html {message} {
    return [hk_alerts_note_block [hk_alerts_htmlquote $message]]
}

# Wie hk_note_html, erwartet aber fertig maskiertes HTML (nur feste Texte).
proc hk_alerts_note_block {html} {
    set out "<div class=\"hk-alert hk-alert-note\" role=\"note\" aria-label=\"Hinweis\">\n"
    append out "  <p class=\"hk-alert-title\">[hk_alerts_icon_note]<span>Hinweis</span></p>\n"
    append out "  <p class=\"hk-alert-text\">$html</p>\n"
    append out "</div>"
    return $out
}

# Hinweis mit (i) fuer bestehende Seitenhinweise. Erwartet fertig
# formatiertes HTML (feste Texte der Seite, externe Werte vorher mit
# htmlquote maskieren). Keine Eingabe von Benutzerdaten ungeprueft uebergeben.
proc hk_note_trusted_html {html} {
    set out "<div class=\"hk-alert hk-alert-note hk-alert-hint\" role=\"note\" aria-label=\"Hinweis\">\n"
    append out "  [hk_alerts_icon_note]\n"
    append out "  <div class=\"hk-alert-body\">$html</div>\n"
    append out "</div>"
    return $out
}

# Wrapper fuer die Seiten: liest die Alarme und liefert fertiges HTML.
# ReGa-Fehler ergeben nur eine generische Meldung, keine Rohdaten.
proc hk_alerts_render {} {
    global hk_alerts_dir
    set alarms {}
    set failed [catch {
        if {[llength [info commands hk_alerts_read]] == 0} {
            source [file join $hk_alerts_dir hkalerts-data.tcl]
        }
        set alarms [hk_alerts_read]
    }]
    if {$failed} {
        return [hk_alerts_note_block "Technische Abfrage der Heizkalender-Alarme nicht m&ouml;glich."]
    }
    return [hk_alerts_html $alarms]
}
