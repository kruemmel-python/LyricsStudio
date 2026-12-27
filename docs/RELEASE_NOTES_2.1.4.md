# Klanggeist Lyrics Studio 2.1.4

## Vorhandene Videos bearbeiten

1. **Video Editor → Video laden** öffnet einen Film samt erster Tonspur. Auch stumme Videos sind möglich. Eine Lyrics-Datei ist dafür nicht erforderlich.
2. Auf die Zeitleiste klicken. Mit den Pfeiltasten jeweils ein Bild vor oder zurück gehen. Die Leertaste startet und pausiert die Wiedergabe.
3. Mit **IN** und **OUT** oder den Tasten **I** und **O** den Anfang und das Ende markieren. OUT steht für das erste Bild außerhalb der Auswahl.
4. **Nur Auswahl** kürzt den Film auf den markierten Bereich. **Ausschneiden** entfernt ihn und verbindet die übrigen Teile. Erst dieser Schritt wendet die Marken an. Weitere Schnitte sind bis zu 100 verbleibenden Abschnitten möglich.
5. Mit **−** und **+** die Lautstärke in 1-dB-Schritten von −60 bis +9 dB einstellen. 0 dB entspricht der Originallautstärke. Bei Verstärkung begrenzt ein Limiter laute Spitzen. **Stumm** schaltet die Tonspur aus. **Ein- / Ausblenden** wirkt auf Bild und Ton.
6. **Feuer**, **Nebel** und **Glitzer** lassen sich einzeln und gemeinsam einschalten. Dazu kommen Schwarzweiß, Lebendig, Vignette und Spiegeln. Effekte gelten für den gesamten verbleibenden Film.
7. **Rückgängig** oder **Strg+Z** nimmt die letzte Bearbeitung zurück. **Original** stellt die vollständige Quelle wieder her.
8. **Video-Ordner** legt das Ziel fest. **Exportieren** erzeugt mit FAST FFmpeg eine eigene MP4-Datei mit dem Zusatz `_bearbeitet`. Bereits vorhandene Dateien erhalten keinen neuen Inhalt. Bei Namenskonflikten wird die neue Datei nummeriert.

Die Bearbeitung läuft auf einem Raster von 30 Bildern pro Sekunde. Die Vorschau zeigt eine verkleinerte Ansicht. Die Ausgabe behält das Bildformat bei und verwendet H.264 sowie bei vorhandenem Ton AAC. Weitere Tonspuren und Untertitel werden nicht übernommen. Änderungen vor dem Laden eines anderen Films, dem Wechsel zu einem Songprojekt oder dem Beenden exportieren.
