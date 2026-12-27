# Änderungsverlauf

## 2.2.6

Mehrere unabhängig bearbeitbare Einsätze je Wappen und speicherbare Videoprojekte für Filme und Musikvideos. [Anleitung](RELEASE_NOTES_2.2.6.md)

## 2.2.5

Für **Rabenbund · 3D-Emblem** und **KR-Emblem** gibt es jeweils sechs neue Animationen. Im **Cinema Studio** über **Atmos.** zum Wappen scrollen, es auswählen und unter **Animation** eine Variante wählen. Die Auswahl aktiviert das Wappen. Mit **Start hier** den Einsatz setzen. Beide Wappen haben getrennte Einstellungen. [Anleitung](RELEASE_NOTES_2.2.5.md)

## 2.2.4

Unter **Cinema Studio → Atmos.** steht **KR-Emblem** direkt unter **Rabenbund · 3D-Emblem**. Das goldene Wappen mit Krone lässt durch die Öffnungen den Film erkennen. Beide Embleme lassen sich unabhängig voneinander einsetzen. Bei gleichzeitiger Wiedergabe liegt das KR-Wappen vorn. [Anleitung](RELEASE_NOTES_2.2.4.md)

## 2.2.3

Unter **Cinema Studio → Atmos.** den Effekt **Rabenbund · 3D-Emblem** am Ende der Atmosphärenliste auswählen. Mit **Start hier** den Einsatz setzen und **Aktiv** einschalten. Bei 100 % Tempo fliegt die Münze drei Sekunden lang ins Bild, steht drei Sekunden frontal still und zerbricht dann in 1.000 Splitter. Nach acht Sekunden ist die Animation vorbei. Bei anderem Tempo bleiben die drei Sekunden Stillstand erhalten. Größe und Deckkraft sind regelbar. Liegt die Endmarke oder das Filmende zu früh, wird die Animation abgeschnitten. Für einen kürzeren Anflug das Tempo erhöhen. Die Kinobalken bleiben im Vordergrund.

## 2.2.2

Unter **Cinema Studio → Ton** stehen vier neue Effekte zur Wahl. **Weinendes Kind**, **Wolfsheulen**, **Clownsmelodie** und **Lachen** lassen sich einzeln oder gleichzeitig aktivieren. Mit **Start hier** den Einsatz festlegen. Jeder Klang spielt einmal. **Wiederholen** lässt ihn bis zur Endmarke oder zum Filmende laufen. Intensität und Ein- und Ausblendzeiten gelten pro Effekt. Die drei freien Soundspuren bleiben verfügbar.

## 2.2.1

Das Cinema Studio verwendet jetzt die Farben und Schriften des Hauptprogramms. Aktive Effekte und die ausgewählte Ebene sind türkis markiert. Unter **Ton** gibt es neuen Donner mit langem Nachrollen und ein Holzfeuer mit unregelmäßigem Knistern. Der Donner stammt aus „Effect Thunder And Storm.wav“. Beide Klänge sind offline verfügbar. [Anleitung](RELEASE_NOTES_2.2.1.md)

## 2.2.0

Cinema Studio für die Videoerstellung und den Filmschnitt. Zehn Looks, 33 kombinierbare Bildeffekte, drei zusätzliche Tonspuren und acht TATARUS-Regieschalter. Der Vordergrund enthält die deckenden Kinobalken. [Anleitung](RELEASE_NOTES_2.2.0.md)

## 2.1.4

Direkter Videoschnitt mit Ton, Lautstärke, kombinierbaren Effekten und FAST-FFmpeg-Export. [Anleitung](RELEASE_NOTES_2.1.4.md)

## 2.1.3 – 2026-09-27

### Behoben

- Sehr lange Lyrics-Segmente werden automatisch auf mehrere zeitlich gewichtete Textseiten verteilt. Ein einzelner Absatz kann den Videoexport dadurch nicht mehr mit „Lyrics-Textlayout konnte nicht erstellt werden“ abbrechen.
- Große TATARUS-Timelines übergeben den FFmpeg-Filtergraphen über eine Datei und laden jedes Quellbild nur einmal. Damit bleibt der Export auch bei 24 Minuten, 17 Bildern und rund 150 Clips unter dem Windows-Befehlszeilenlimit.
- Ein Fehler der FAST Render Engine startet nicht mehr unbemerkt den speicherintensiven nativen Ersatz-Renderer. Stattdessen erscheint eine konkrete Diagnose.
- Die Originalhelligkeit der Bilder bleibt im Export und in der Vorschau erhalten.

### Neu

- Schriftgröße, Textfarbe und vertikale Position der Lyrics können im Videoexport geändert werden.
- Die Einstellungen wirken sofort in der Vorschau und werden für den nächsten Programmstart gespeichert.
- Ein automatischer Langzeittest deckt den realen 24:18-Minuten-Fall mit 150 Clips und allen 17 Bildern ab.

## 2.1.2 – 2026-09-04

### Behoben

- Nach einer erneuten Transkription eines gleichnamigen Songs lädt der Lyrics Editor die vom Worker gerade geschriebene JSON-Datei neu, statt eine ältere Version aus dem Arbeitsspeicher weiter anzuzeigen.
- Der vom Whisper-Worker gemeldete vollständige `json_path` wird dem zugehörigen Queue-Auftrag zugeordnet und als einziges Ziel für die automatische Editor-Auswahl verwendet.
- Der gewählte Lyrics-Ausgabeordner wird beim Start einer Queue auf Existenz und Schreibbarkeit geprüft und für jeden Auftrag fest gespeichert. Eine spätere UI-Zustandsänderung kann das Ziel eines laufenden Auftrags nicht mehr umleiten.
- Der `START`-Button verarbeitet neue Queue-Einträge auch dann, wenn der persistente Whisper-Worker nach einer vorherigen Queue bereits bereitsteht.

### Oberfläche und Prüfung

- Der vollständige Zielpfad erscheint während der Verarbeitung sowie nach `Gespeichert` oder `Vorhanden` sichtbar unterhalb der Queue.
- Gleichnamige Lyrics in verschiedenen Unterordnern werden in der Songliste mit ihrem relativen Pfad unterschieden.
- Die Auswahl über `AUSGABE` wird unmittelbar gespeichert; während eines aktiven Auftrags ist ein Zielwechsel gesperrt.
- Automatische Tests prüfen den gewählten Ausgabeordner und verhindern, dass eine gleichnamige Datei mit abweichender Quelle fälschlich als aktuell übersprungen wird.
- Portable-Paketierung verwendet eine feste Freigabeliste, damit lokale Zusatzdateien nicht versehentlich in ein Release gelangen.

## 2.1.1 – 2026-09-04

### Behoben

- Mehrbild-Exporte verwenden für alle Bildströme eine einheitliche FFmpeg-Zeitbasis. Mischungen aus hartem Schnitt und Crossfade laufen dadurch stabil.
- Standbilder werden im Filtergraphen wiederverwendet, statt dieselbe PNG-Datei für jedes Videobild neu zu dekodieren. Der reale Test mit 1:54 Minuten Audio und sechs Bildern sank von ungefähr 20 Minuten auf rund 21 Sekunden.
- Der unter `VIDEO-ORDNER` ausgewählte Zielordner wird unmittelbar vor jedem Export neu ausgewertet und zuverlässig verwendet.
- Fortschritts- und Abschlussmeldungen zeigen den vollständigen Zielpfad statt nur des Dateinamens.

### Veröffentlichung

- Reproduzierbares Skript für Portable-ZIP, MSI, FFmpeg-Quellpaket und SHA-256-Prüfsummen ergänzt.
- MSI-Paket auf Version 2.1.1 aktualisiert und um Handbuch, technische Dokumentation sowie sämtliche mitgelieferten Lizenztexte erweitert.
- GitHub-taugliche Ignore-Regeln verhindern die Veröffentlichung persönlicher Einstellungen, Songs, Lyrics, Videos, Whisper-Modelle und TATARUS-Lerndaten.
- Vollständiges UI-Handbuch sowie separate Dokumentationen für TATARUS, Architektur, Build, FFmpeg und Validierung ergänzt.

## 2.1.0 – 2026-08-30

- FAST Render Engine mit lokalem Klanggeist-FFmpeg eingeführt.
- Mehrbild-Timeline, harte Schnitte, Crossfades, Zoom, Drift und Albumcover-Sperre ergänzt.
- TATARUS Diversity Planner und Produktionsplanung aus Songabschnitten erweitert.
- Abbruch, Fortschrittsanzeige und atomare Veröffentlichung des fertigen Videos ergänzt.

## 2.0.0 bis 2.0.2

- Video-Exportbereich mit nativer Vorschau und Lyrics-Compositor eingeführt.
- Audioanalyse für Energie, Onsets, Pausen und Bereiche ergänzt.
- SMART-Planer und TATARUS Visual Brain integriert.
- Fehlerkorrekturen für Pfade, Zeitlinien und Media-Foundation-Verarbeitung.

## 1.9.0

- Lyrics Editor um segmentbezogene Wiedergabe, Confidence-Prüfstellen und strukturierte Korrektur erweitert.

## 1.8.0

- Native Audiowiedergabe und synchronisierte Segmentnavigation ergänzt.

## 1.7.0

- Lokalen Whisper-Worker als dauerhaften, getrennten Python-Prozess eingeführt.
- Fortschritt, Abbruch und Wiederaufnahme stabilisiert.

## 1.6.0

- Stapelverarbeitung, Ordnerüberwachung und Skip-/Resume-Metadaten ergänzt.

## 1.5.0

- Erste zusammenhängende native Windows-Oberfläche für Transkription und Lyrics-Bearbeitung.
- Ausgabe als TXT, LRC, SRT und strukturiertes JSON.
