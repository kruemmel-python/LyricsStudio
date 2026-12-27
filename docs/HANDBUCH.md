# UI-Handbuch – Klanggeist Lyrics Studio 2.2.6

Dieses Handbuch beschreibt die Oberfläche, jeden Button und einen vollständigen Arbeitsablauf vom Song bis zum fertigen Lyrics-Video.

## Videoprojekt speichern und öffnen

Im **Video Editor** unter **Projekt** mit **Strg+S** als `.kgvideo` speichern. **Strg+Umschalt+S** legt eine neue Version an. **Strg+O** öffnet ein Projekt. Im Cinema Studio übernimmt **Projekt speichern** den aktuellen Stand einschließlich der Abspielposition in den Editor und schreibt ihn in die Projektdatei. Das Fenster bleibt offen.

Das Projekt speichert Schnittbereiche, IN und OUT, Bildfolge mit Übergängen, Textgröße, Position und Farbe, Tonmischung, Zusatzspuren, Effekte, Regieschalter, Keyframes und Emblem-Einsätze. Medien und Lyrics-JSON bleiben über ihre Dateipfade verknüpft. Die Dateien am bisherigen Ort aufbewahren. Änderungen an diesen Quelldateien wirken sich beim erneuten Öffnen aus. Die Rückgängig-Liste gilt für die laufende Sitzung. Vor dem Schließen des Programms oder einem Projektwechsel fragt der Editor bei ungespeicherten Bearbeitungen nach. Zum Sichern einer neuen Abspielposition erneut speichern.

## Ein Emblem mehrfach einsetzen

1. Im **Cinema Studio** über **Atmos.** das Wappen wählen. An der ersten gewünschten Stelle **+ Hier einsetzen** drücken und die Animation wählen.
2. Zur nächsten Stelle gehen und erneut **+ Hier einsetzen** drücken. Die Kopie übernimmt Animation, Tempo, Größe und zeitlich verschobene Keyframes. Änderungen gelten nur für den gewählten Einsatz.
3. Über **Einsätze** zu einem bestimmten Start springen. **Start hier** verschiebt ihn und **Entfernen** löscht ihn. Striche über dem Zeitregler zeigen die Startpunkte des gewählten Wappens.
4. Eine neue Startzeit desselben Wappens beendet die vorherige Wiedergabe. Bei gleicher Startposition wählt **+ Hier einsetzen** den bestehenden Eintrag aus. KR und Rabenbund können gleichzeitig laufen. Für zwei vollständige Durchläufe bei 100 % Tempo mindestens acht Sekunden Abstand lassen.

## Cinema Studio öffnen

Im **Video Editor** entweder **Video laden** wählen oder im Lyrics Editor einen Song öffnen, die Videoerstellung starten und Bilder wählen. **Cinema Studio** öffnet in beiden Fällen dieselbe Effektliste mit Vorschau.

1. Oben einen Look auswählen. **Anwenden** ersetzt die Bild- und Kameraeffekte. **+ Kombinieren** ergänzt einen zweiten Look. Tonspuren und Regieschalter bleiben erhalten. **Zurücksetzen** entfernt alle Cinema-Einstellungen einschließlich der zusätzlichen Tonspuren.
2. Links mit **Bild**, **Atmos.**, **Ton** und **Spuren** durch die Liste springen. Ein Doppelklick oder **Aktiv** schaltet eine Ebene ein oder aus. Mehrere Ebenen können gleichzeitig laufen. **Feuer**, **Nebel** und **Glitzer** im Filmfenster greifen auf dieselben Einstellungen zu.
3. Intensität und Deckkraft wählen. Farbe, Tempo und Größe stehen passend zum Effekt zur Verfügung. Bei **Schärfezone** das Fokuszentrum als X- und Y-Wert zwischen 0 und 100 Prozent angeben.
4. Zum ersten Bild gehen und **Start hier** wählen. Am letzten gewünschten Bild **Ende hier** drücken. Zeitangaben und Fade-Längen sind in Sekunden. Ende 0 gilt bis zum Filmende. **Ganzer Film** löscht die Zeitgrenzen.
5. Für einen Verlauf die Intensität einstellen und **Setzen** drücken. An einer anderen Stelle mit neuer Intensität wiederholen. Die Liste springt zum gewählten Keyframe, **Löschen** entfernt ihn. Bei vorhandenen Keyframes wird zwischen ihren Werten interpoliert. Außerhalb der Marken gilt der nächstgelegene Wert.
6. Mit **Play** vorhören und ansehen. **Übernehmen** bringt die Änderungen in den Editor. **Abbrechen** verwirft die Änderungen seit dem Öffnen oder letzten Speichern im Fenster. **Exportieren** schreibt eine MP4 mit FAST FFmpeg. Für die spätere Bearbeitung mit **Projekt speichern** eine Projektdatei anlegen.

### Kinobalken

**Kinobalken · 2,39:1** erzeugt bei voller Stärke und Größe 100 % auf einem 16:9-Bild eine sichtbare Fläche im Format 2,39:1. Auf bereits breiteren Bildern werden keine zusätzlichen horizontalen Balken benötigt. Die Höhe wird auf gerade Pixel gerundet und bei extremen Formaten begrenzt. Änderungen der Stärke bewegen die Kanten. Die Balken bleiben schwarz und deckend. Sie liegen über allen Motiven, Lichtern, Partikeln und Texten. Der Textbereich wird vorher nach innen versetzt. Bei Hochformat nimmt das breite Sichtfenster nur einen kleinen Teil der Bildhöhe ein.

### Looks und Bewegung

- **Dark Fantasy**, **Viking Legends**, **Gothic Night** und **Apocalypse** kombinieren Nachtfarben, Nebel, Feuer, Asche, Schnee und Licht.
- **Epic Hollywood** kombiniert Filmfarben mit Lichtstrahlen, Bloom, Lens Flares und Kinobalken.
- **Cyberpunk**, **Cosmic Journey** und **Heavy Metal** bieten Neon, Regen, Glitches, Sternenstaub, Schockwellen, Kamerabewegungen und Funken.
- **Romantic Dream** und **Angelic Light** arbeiten mit warmem Licht, Blüten, Glitzer, Staub und weichen Lichthöfen.

Die Schärfezone simuliert Tiefenschärfe um einen wählbaren Mittelpunkt. Die Stabilisierung korrigiert kleine Kameraverschiebungen und vergrößert das Bild am Rand. Die Speed Ramp bremst Bild und Originalton ab und beschleunigt beide anschließend bis zur Endmarke. Die Tonhöhe folgt dem Tempo. Der Film behält seine Länge. Soundspuren beziehen sich auf die Ausgabezeit. Für einen gezielten Effekt zuerst schneiden und anschließend die Zeitmarken festlegen.

### Musik und Ton

Die acht Schalter unter **TATARUS** lassen sich einzeln aktivieren. Bassimpulse steuern Kamerastöße, Kick-Impulse den Zoom, Refrains Licht und Farbe, leise Passagen Nebel und Kamerafahrt, Instrumentalpassagen die Funken, Drops eine Welle mit Lichtimpuls, der Aufbau die Partikel und das Outro den Ausklang. Bei Songs nutzt die Regie die Songstruktur. Im Film schätzt sie die Ereignisse aus Pegel, Frequenzanteilen und Impulsen. Eine Solopassage wird dabei angenähert. **Musikreaktiv** moduliert den ausgewählten Effekt zusätzlich. Blitz, Drop und Glitch können schnelle Helligkeitswechsel erzeugen.

- Originalton von −60 bis +9 dB, Stummschaltung, Dreiband-EQ mit ±12 dB je Band, Bass, Raumhall, Kompressor und dynamischer Lautheitsausgleich. Eine weiche Begrenzung fängt hohe Ausgangsspitzen ab.
Für **Rabenbund · 3D-Emblem** und **KR-Emblem** gibt es jeweils sechs neue Animationen. Im **Cinema Studio** über **Atmos.** zum Wappen scrollen, es auswählen und unter **Animation** eine Variante wählen. Die Auswahl aktiviert das Wappen. Mit **Start hier** den Einsatz setzen. Beide Wappen haben getrennte Einstellungen.

| Animation | Ablauf |
|---|---|
| Münzflug · Original | Das Emblem dreht sich beim Anflug. |
| Flüssiges Gold | Eine Welle aus flüssigem Gold füllt die Kontur und gibt die Gravur frei. |
| Lavaschmiede | Die Oberfläche glüht auf und kühlt nach drei Schmiedeschlägen ab. |
| Zwei Raben | Zwei Raben kreuzen ihre Flugbahnen vor dem Wappen. |
| Steinwand | Steinbrocken brechen aus der Wand und fliegen auf die Kamera zu. |
| Goldsplitter · Aufbau | Goldene Splitter setzen sich zum Wappen zusammen. Es blendet am Ende weich aus. |
| Brennender Runenkreis | Das Wappen erscheint in einem drehenden Ring aus Feuer und Runen. |

Bei 100 % Tempo dauert der Auftritt drei Sekunden, der Stillstand drei Sekunden und der Ausklang zwei Sekunden. Bis auf den Aufbau aus Goldsplittern enden die Animationen mit einer Explosion. Die drei Sekunden Stillstand bleiben bei geändertem Tempo erhalten. Die Animationen enthalten keinen Ton. Die Kinobalken bleiben im Vordergrund. Bei gleichzeitigem Einsatz liegt das KR-Wappen über dem Rabenbund.

- Unter **Cinema Studio → Ton** stehen vier neue Effekte zur Wahl. **Weinendes Kind**, **Wolfsheulen**, **Clownsmelodie** und **Lachen** lassen sich einzeln oder gleichzeitig aktivieren. Mit **Start hier** den Einsatz festlegen. Jeder Klang spielt einmal. **Wiederholen** lässt ihn bis zur Endmarke oder zum Filmende laufen. Intensität und Ein- und Ausblendzeiten gelten pro Effekt. Die drei freien Soundspuren bleiben verfügbar.
- Für Donner und knisterndes Holzfeuer sind zwei Stereo-Klänge enthalten. Das Feuer läuft in einer nahtlosen Schleife. Wind, Regen und Übergangsrauschen werden lokal erzeugt. Donner folgt bei aktivem Blitz dessen Takt. Das Übergangsrauschen reagiert auf die Startmarke und auf Schnitte.
- Unter **Spuren** bis zu drei eigene Tondateien wählen. Start, Ende, Pegel, Tempo, Ein- und Ausblenden und Wiederholung pro Spur einstellen. **Stumm** schaltet nur den Originalton ab. Auch zu stummen Videos lassen sich Geräusche hinzufügen.

### Technik

Die Cinema-Vorschau verarbeitet eine verkleinerte Darstellung. FAST FFmpeg decodiert das Ausgangsmaterial und schreibt H.264 mit 30 Bildern pro Sekunde und bei Ton AAC. Für die Effekte nutzt das Programm Direct3D 11 und bei Bedarf den Softwaretreiber WARP. Komplexe Kombinationen können langsamer laufen. Die Tonmischung braucht während des Exports etwa 11 MiB temporären Speicher pro Minute. KR Blender Studio hat die räumlichen Texturen, Blattansichten und animierten Atmosphären vorproduziert. Die Installation enthält die erforderlichen Daten. Blender wird beim Abspielen und Exportieren nicht gestartet.

## Vorhandene Videos bearbeiten

1. **Video Editor → Video laden** öffnet einen Film samt erster Tonspur. Auch stumme Videos sind möglich. Eine Lyrics-Datei ist dafür nicht erforderlich.
2. Auf die Zeitleiste klicken. Mit den Pfeiltasten jeweils ein Bild vor oder zurück gehen. Die Leertaste startet und pausiert die Wiedergabe.
3. Mit **IN** und **OUT** oder den Tasten **I** und **O** den Anfang und das Ende markieren. OUT steht für das erste Bild außerhalb der Auswahl.
4. **Nur Auswahl** kürzt den Film auf den markierten Bereich. **Ausschneiden** entfernt ihn und verbindet die übrigen Teile. Erst dieser Schritt wendet die Marken an. Weitere Schnitte sind bis zu 100 verbleibenden Abschnitten möglich.
5. Mit **−** und **+** die Lautstärke in 1-dB-Schritten von −60 bis +9 dB einstellen. 0 dB entspricht der Originallautstärke. Bei Verstärkung begrenzt ein Limiter laute Spitzen. **Stumm** schaltet die Tonspur aus. **Ein- / Ausblenden** wirkt auf Bild und Ton.
6. **Feuer**, **Nebel** und **Glitzer** lassen sich einzeln und gemeinsam einschalten. Dazu kommen Schwarzweiß, Lebendig, Vignette und Spiegeln. Ohne Zeitgrenzen gelten Effekte für den gesamten verbleibenden Film.
7. **Rückgängig** oder **Strg+Z** nimmt die letzte Bearbeitung zurück. **Original** stellt die vollständige Quelle wieder her.
8. **Video-Ordner** legt das Ziel fest. **Exportieren** erzeugt mit FAST FFmpeg eine eigene MP4-Datei mit dem Zusatz `_bearbeitet`. Bereits vorhandene Dateien erhalten keinen neuen Inhalt. Bei Namenskonflikten wird die neue Datei nummeriert.

Die Bearbeitung läuft auf einem Raster von 30 Bildern pro Sekunde. Die Vorschau zeigt eine verkleinerte Ansicht. Die Ausgabe behält das Bildformat bei und verwendet H.264 sowie bei vorhandenem Ton AAC. Weitere Tonspuren und Untertitel werden nicht übernommen. Änderungen vor dem Laden eines anderen Films, dem Wechsel zu einem Songprojekt oder dem Beenden exportieren.

## 1. Programmaufbau

Links befindet sich die Navigation mit vier Bereichen:

| Bereich | Aufgabe |
|---|---|
| `TRANSKRIBIEREN` | Audio-/Videodateien mit Whisper in Lyrics-Dateien umwandeln |
| `LYRICS EDITOR` | Segmente anhören, prüfen, korrigieren und speichern |
| `VIDEO EXPORT` | Bilder planen, TATARUS anwenden, Vorschau ansehen und MP4 exportieren |
| `SETTINGS` | Aktive Backend-, Cache- und Ausgabeinformationen anzeigen |

Unten links zeigt der Backend-Status:

- `OFFLINE`: Der Whisper-Worker läuft nicht. Das ist normal, solange keine Transkription gestartet wurde.
- `MODELL LÄDT`: Python und das gewählte Whisper-Modell werden gestartet.
- `WHISPER BEREIT`: Das Modell ist geladen und kann Queue-Einträge verarbeiten.

## 2. Erster Start

### Transkription vorbereiten

1. Python 3.12 installieren.
2. Im Programmordner `INSTALL_BACKEND.bat` einmal ausführen.
3. Klanggeist starten.
4. Im Bereich `TRANSKRIBIEREN` den gewünschten Ausgabeordner festlegen.

Der erste Start eines Whisper-Modells kann länger dauern, weil mehrere Gigabyte in den lokalen `.hf`-Ordner geladen werden. Spätere Starts verwenden diesen Cache.

### Ohne Transkription arbeiten

Wer bereits passende `.lyrics.json`-Dateien besitzt, kann diese über den Lyrics-Ausgabeordner laden und Editor sowie Videoexport ohne laufendes Python-Backend verwenden.

## 3. TRANSKRIBIEREN

### `+ DATEI`

Öffnet eine Dateiauswahl und fügt genau eine Audio- oder Videodatei zur Queue hinzu.

Unterstützte Eingaben:

- MP3, WAV, FLAC
- M4A, AAC
- OGG, OPUS, WMA
- MP4, MKV, WEBM

Die Datei wird noch nicht sofort transkribiert. Erst `START` verarbeitet die Queue.

### `+ ORDNER`

Wählt einen Musikordner. Klanggeist durchsucht ihn einschließlich aller Unterordner nach unterstützten Medien und fügt noch nicht bekannte Dateien zur Queue hinzu.

Der gewählte Ordner wird zugleich als Watch-Ordner gespeichert.

### `AUSGABE`

Legt den Basisordner für TXT, LRC, SRT und JSON fest. Bei einem importierten Ordner bleibt dessen Unterordnerstruktur in der Ausgabe erhalten.

Klanggeist prüft den Ordner sofort auf Schreibbarkeit und speichert die Auswahl unmittelbar. Beim Start wird dieses Ziel fest an alle wartenden Queue-Einträge gebunden. Während einer laufenden Transkription kann es deshalb nicht versehentlich geändert werden.

Beispiel:

```text
Quelle:  D:\Musik\Album\Titel.wav
Ausgabe: D:\Lyrics

D:\Lyrics\Album\Titel.lyrics.txt
D:\Lyrics\Album\Titel.lyrics.lrc
D:\Lyrics\Album\Titel.lyrics.srt
D:\Lyrics\Album\Titel.lyrics.json
```

### `START`

Startet den persistenten Python-Worker, lädt das ausgewählte Whisper-Modell einmal und verarbeitet anschließend alle wartenden Queue-Einträge der Reihe nach.

Der Worker bleibt für die gesamte Queue aktiv. Dadurch wird ein großes Modell nicht für jeden Song erneut geladen.

Unterhalb der Queue steht zunächst `Ziel dieser Queue`, während eines Auftrags `Schreibe nach` und nach Abschluss `Gespeichert` mit dem vollständigen Pfad der erzeugten `.lyrics.json`. Der Editor öffnet anschließend genau diese Datei. Wurde eine gleichnamige Datei ersetzt, wird ihr Inhalt neu von der Festplatte geladen.

### `STOP`

Beendet den Whisper-Worker und markiert einen gerade laufenden Job als abgebrochen. Bereits vollständig gespeicherte Ergebnisse bleiben erhalten.

### `QUEUE LEEREN`

Entfernt die angezeigten Queue-Einträge, solange kein Job aktiv ist. Bereits erzeugte Dateien werden nicht gelöscht.

### Einstellungs-Chips

Ein Klick wechselt jeweils zyklisch zur nächsten Option.

#### `MODEL`

| Wert | Charakteristik |
|---|---|
| `large-v3` | Höchste der angebotenen Genauigkeiten, größter Speicher- und Zeitbedarf |
| `turbo` | Schneller Whisper-Ableger mit gutem Verhältnis aus Tempo und Genauigkeit |
| `medium` | Kleineres Modell, weniger Ressourcenbedarf |
| `small` | Schnellstes und kompaktestes angebotenes Modell, geringere Genauigkeit möglich |

#### `DEVICE`

- `cpu`: Inferenz auf dem Prozessor.
- `cuda`: Inferenz auf einer kompatiblen NVIDIA-GPU.

Beim Gerätewechsel setzt Klanggeist automatisch einen passenden Standard für `PRECISION`.

#### `PRECISION`

CPU:

- `int8`: Speicher- und meist zeitsparend; Standard.
- `float32`: Höhere Rechengenauigkeit, deutlich mehr Ressourcenbedarf.

CUDA:

- `float16`: Typischer GPU-Standard.
- `int8_float16`: Gemischte Quantisierung zur Reduktion des Ressourcenbedarfs.

#### `LANG`

- `auto`: Whisper erkennt die Sprache selbst.
- `de`: Deutsch erzwingen.
- `en`: Englisch erzwingen.

Eine fest vorgegebene Sprache kann Fehlentscheidungen der automatischen Erkennung vermeiden, ist bei mehrsprachigen Songs aber möglicherweise ungeeignet.

#### `WATCH ON` / `WATCH OFF`

Bei `WATCH ON` scannt Klanggeist den zuletzt gewählten Musikordner alle zehn Sekunden erneut. Neue unterstützte Dateien werden der Queue hinzugefügt. Ein bereits bekannter Pfad wird nicht doppelt eingereiht.

#### `SKIP AKTUELL` / `OVERWRITE`

- `SKIP AKTUELL`: Überspringt einen Song, wenn alle vier Ausgabedateien existieren und Dateigröße, Änderungszeit sowie Whisper-Modell noch übereinstimmen.
- `OVERWRITE`: Transkribiert auch aktuelle Dateien erneut und ersetzt ihre Ausgabe.

### Queue-Status

| Status | Bedeutung |
|---|---|
| `WARTET` | Noch nicht verarbeitet |
| `LÄUFT` | Aktive Transkription |
| `FERTIG` | Erfolgreich gespeichert |
| `SKIP` | Vorhandene Ausgabe war aktuell |
| `FEHLER` | Verarbeitung oder Backend ist fehlgeschlagen |

## 4. LYRICS EDITOR

Der Editor besteht aus Songliste, Segmentliste und Bearbeitungsbereich.

### Songliste

Sie enthält alle `*.lyrics.json`-Dateien im aktuellen Lyrics-Ausgabeordner und dessen Unterordnern. Ein Klick lädt Song, Audioquelle, Zeitsegmente und Confidence-Metadaten. Dateien in Unterordnern werden mit ihrem relativen Pfad angezeigt, damit gleichnamige Songs eindeutig unterscheidbar bleiben.

### Segmentliste

Jede Zeile zeigt Startzeit und Text. Orange markierte Zeiten weisen auf eine automatische Prüfstelle hin. Eine Prüfstelle ist ein Hinweis auf unsichere Whisper-Metadaten, kein sicherer Transkriptionsfehler.

### Texteingabe

Nach Auswahl eines Segments erscheint dessen Text rechts in einem nativen Windows-Textfeld. Änderungen befinden sich zunächst nur im Eingabefeld.

### `ÜBERNEHMEN`

Überträgt den Text aus dem Eingabefeld in das geladene Dokument. Die Dateien auf der Festplatte werden erst durch `SPEICHERN` aktualisiert.

### `ÜBERNEHMEN + NÄCHSTE`

Übernimmt den Text und öffnet direkt das nächste Segment.

### `▶ SEGMENT`

Spielt das ausgewählte Segment mit ungefähr 0,65 Sekunden Kontext davor und danach.

### `▶ -5 SEK`

Startet fünf Sekunden vor dem ausgewählten Segment und endet kurz hinter dessen Ende. Das hilft bei schwer verständlichen Einsätzen.

### `■ STOP`

Beendet die aktuelle Audiowiedergabe.

### Editor-Timeline

Ein Klick auf eine freie Position startet etwa zehn Sekunden Wiedergabe ab dieser Songposition. Der helle Marker zeigt den aktuellen Cursor.

### `NÄCHSTE PRÜFSTELLE`

Springt zyklisch zur nächsten automatisch als auffällig markierten Stelle.

### `ALLE SEGMENTE` / `NUR PRÜFSTELLEN`

Filtert die Segmentliste. Die Daten selbst werden nicht verändert.

### `REFRESH`

Liest die Songliste und das ausgewählte, unveränderte Dokument erneut aus dem Lyrics-Ausgabeordner ein. Dadurch werden auch extern oder durch eine neue Transkription ersetzte gleichnamige Dateien aktualisiert. Nicht gespeicherte Editoränderungen bleiben geschützt und werden nicht ungefragt verworfen.

### `SPEICHERN`

Schreibt die bearbeiteten Inhalte synchron in:

- `.lyrics.txt`
- `.lyrics.lrc`
- `.lyrics.srt`
- `.lyrics.json`

Die Schreibvorgänge verwenden temporäre Dateien und anschließendes Ersetzen, damit keine halbfertigen Dokumente zurückbleiben.

### `VIDEO ERSTELLEN`

Speichert bei Bedarf das aktuelle Dokument und übergibt Audioquelle, Lyrics-JSON und Songdauer an den Bereich `VIDEO EXPORT`.

### Tastatur im Editor

| Taste | Funktion |
|---|---|
| `Ctrl+Enter` im Textfeld | Text übernehmen und nächstes Segment öffnen |
| `F5` | Songliste aktualisieren |
| `Leertaste` außerhalb des Textfelds | Ausgewähltes Segment abspielen |
| Mausrad über Songliste | Songliste scrollen |
| Mausrad über Segmentliste | Segmentliste scrollen |

## 5. VIDEO EXPORT

Der aktuelle Song muss zuvor im Lyrics Editor geöffnet worden sein.

### Automatische Cover-Suche

Beim Öffnen sucht Klanggeist in dieser Reihenfolge:

1. neben der Audiodatei,
2. neben der Lyrics-Datei,
3. im zuletzt verwendeten Bilderordner.

Gesucht werden zuerst Dateien mit demselben Basisnamen wie der Song, danach Dateien namens `cover`. Unterstützt werden PNG, JPEG, BMP, TIFF und WebP.

### `BILDER WÄHLEN`

Öffnet eine Mehrfachauswahl. Alle ausgewählten Bilder werden analysiert und bilden den Pool für die visuelle Timeline.

Analysierte Bildeigenschaften sind Helligkeit, Kontrast, Sättigung, Wärme, Kantendichte, Format, Dunkelheit und Lebendigkeit. Die Originalbilder werden nicht verändert.

### `★ ALBUMCOVER`

Wählt eines der bereits geladenen Bilder als verbindliches Albumcover. Es wird im Bildpool nach vorne gestellt und bei `TATARUS PRODUCE` als erster Clip gesperrt.

### `✓ ALLE BILDER MINDESTENS 1×`

Aktiviert den Diversity-Lock. `TATARUS PRODUCE` muss jedes Nicht-Cover-Bild mindestens einmal verwenden, bevor Wiederholungen erlaubt sind. Falls die automatisch erzeugte Timeline zu wenige Slots enthält, werden die längsten Slots geteilt.

Ein Klick schaltet auf `FREIE TATARUS-BILDWAHL`. Dann darf TATARUS sofort ausschließlich nach Kontextscore, Wiederverwendungskosten und Cooldown auswählen.

### `⚡ SMART`

Erzeugt eine deterministische Timeline mit genau einem Clip pro geladenem Bild. Die ungefähre Gleichverteilung wird auf geeignete Onsets und Pausenenden verschoben. Bildreihenfolge und Standardstil bleiben erhalten.

SMART lernt nicht und verändert `tatarus_visual_brain.json` nicht.

### `🧠 TATARUS`

Erzeugt ebenfalls ungefähr einen Clip pro Bild, bewertet mögliche Schnittpunkte aber mit dem TATARUS Visual Brain. Zusätzlich werden Bilder, Cut/Crossfade sowie Zoom-, Drift- und Lyrics-Gewichtung kontextabhängig bestimmt.

Gelernte persönliche Präferenzen werden berücksichtigt. Das explizit gewählte Albumcover bleibt im ersten Clip.

### `TATARUS PRODUCE`

Erstellt einen vollständigen Produktionsentwurf statt nur einer Bildverteilung:

1. Song in Intro, Verse, Pre-Chorus, Chorus, Bridge, Instrumental und Outro gliedern.
2. Abschnittsabhängig unterschiedlich lange Clips anlegen.
3. Clipgrenzen an nahe Onsets rücken.
4. Albumcover als Intro sichern.
5. Bilder bewerten und unter Diversity-/Cooldown-Regeln verteilen.
6. Übergänge, Zoom, Drift und Lyrics-Größe pro Abschnitt festlegen.

Nach dem Klick zeigt der Status Anzahl der Clips sowie verwendete und geladene Bilder.

### Analyseanzeige

- `Onsets`: erkannte positive Energieflanken bzw. mögliche Beat-/Einsatzpunkte.
- `Pausen`: mindestens 350 ms unter der adaptiven Energieschwelle.
- `Bereiche`: heuristisch erkannte Songabschnitte.
- `Training`: Zähler für Cut-, Stil- und Bild-Lernsignale.

### Vorschau und Timeline

`▶ PLAY` startet die Audio-/Bildvorschau an der weißen Cursorposition. `■ STOP` beendet sie. Die Leertaste schaltet Wiedergabe ebenfalls ein oder aus.

Die Timeline enthält:

- graue Wellenform: lokale Audioenergie,
- kleine orange Marker: Onsets,
- obere Farblinie: Songbereiche,
- untere cyan/violette Blöcke: visuelle Clips,
- weißen Marker: Vorschauposition.

#### Timeline-Bedienung und TATARUS-Training

| Eingabe | Wirkung |
|---|---|
| Einfacher Linksklick | Vorschauposition setzen |
| `Shift` + Linksklick | Nächste Clipgrenze an die Klickposition verschieben und diese Cut-Präferenz lernen |
| `Ctrl` + Linksklick | Übergang des betroffenen Clips zwischen Hard Cut und Crossfade umschalten und lernen |
| `Alt` + Linksklick | Motion-/Zoom-/Lyrics-Profil zwischen intensiv und ruhig umschalten und lernen |
| Rechtsklick | Bevorzugtes Bild für diesen Songkontext auswählen, einsetzen und als Bildpräferenz lernen |

Die Cut-Korrektur lässt links und rechts mindestens eine Sekunde Platz. Aktionen ohne ausreichende Timeline- oder Audiodaten haben keine Wirkung.

### `VIDEO-ORDNER`

Legt den Zielordner fest. Der Dateiname wird automatisch aus dem Namen der Audioquelle erzeugt. Der vollständige Zielpfad wird direkt darunter angezeigt und beim Start des Exports erneut aus dem aktuell gewählten Ordner aufgebaut.

### Preset

Version 2.2.6 verwendet das Preset `Klanggeist Lyrics Video` mit direkt einstellbarer Lyrics-Darstellung:

- MP4
- 1920 × 1080
- 30 FPS
- H.264, CRF 20, Preset `veryfast`
- AAC, 192 kbit/s
- zentrierte vorherige, aktuelle und nächste Lyrics-Zeile
- atmosphärischer Zoom und Drift
- Schriftgröße von 60 bis 170 Prozent
- frei wählbare Textfarbe
- vertikale Textposition von 18 bis 86 Prozent der Bildhöhe
- unveränderte Helligkeit des gewählten Bildmaterials

### `EXPORTIEREN`

Startet den Export im Hintergrund. Die bevorzugte FAST Render Engine erstellt einen FFmpeg-Filtergraph aus Bildern, Schnitten, Crossfades, Bewegung und ASS-Lyrics. Die MP4 wird zunächst unter einem temporären Namen geschrieben und nach erfolgreichem Abschluss atomar auf den angezeigten Zielpfad verschoben.

Falls der gebündelte FFmpeg-Pfad fehlschlägt oder fehlt, zeigt Klanggeist jetzt einen klaren Fehler an. Ein unbemerkter Wechsel auf den sehr speicherintensiven nativen Langzeit-Renderer findet nicht mehr statt.

### `ABBRECHEN`

Beendet einen laufenden FFmpeg- oder nativen Export. Die unvollständige temporäre MP4 wird entfernt; eine bereits vorhandene fertige Zieldatei bleibt bis zur erfolgreichen Veröffentlichung unangetastet.

## 6. SETTINGS

Diese Seite ist eine Statusübersicht, kein eigener Einstellungsdialog. Angezeigt werden:

- aktives Whisper-Modell,
- CPU/CUDA-Gerät,
- Compute-Typ,
- Sprache,
- erwarteter Modellcache,
- Video-Ausgabeordner,
- zuletzt verwendeter Bilder-/Coverordner.

Die Werte werden auf den jeweiligen Arbeitsseiten geändert.

## 7. Lokale Konfigurationsdateien

Neben der EXE können entstehen:

| Pfad | Zweck |
|---|---|
| `klanggeist_studio.json` | UI-Einstellungen und zuletzt verwendete Ordner |
| `tatarus_visual_brain.json` | Persönliche TATARUS-Gewichte und Trainingszähler |
| `.hf/` | Whisper-Modellcache |
| `lyrics/` | Standardausgabe, falls kein anderer Lyrics-Ordner gewählt wurde |
| `videos/` | Standardvideoausgabe, falls kein anderer Video-Ordner gewählt wurde |

Portable Installationen sollten deshalb in einem beschreibbaren Ordner liegen.

## 8. Häufige Probleme

### `OFFLINE` bleibt sichtbar

Das ist außerhalb einer Transkriptionsqueue normal. Falls `START` sofort fehlschlägt, Python 3.12 prüfen und `INSTALL_BACKEND.bat` erneut ausführen.

### CUDA-Start schlägt fehl

Vorübergehend auf `cpu` und `int8` wechseln. Danach CUDA-, Treiber- und CTranslate2-Kompatibilität getrennt prüfen.

### Song erscheint nicht im Editor

- Richtigen Lyrics-Ausgabeordner wählen.
- Prüfen, ob eine `*.lyrics.json` existiert.
- `REFRESH` oder `F5` verwenden.

### Video wird langsam gerendert

Der Status sollte `FAST Render` melden. Ein nativer Fallback ist deutlich langsamer. Prüfen, ob `tools/ffmpeg.exe`, seine DLLs und `klanggeist-ffmpeg.reuse` vollständig neben der Anwendung liegen.

### Video ist nicht im erwarteten Ordner

Den vollständigen Pfad unter `VIDEO-ORDNER` kontrollieren. Version 2.1.1 berechnet das Ziel beim Klick auf `EXPORTIEREN` nochmals aus diesem Ordner und zeigt nach Abschluss den vollständigen Pfad.

### Windows warnt beim Download

Die veröffentlichten Binärdateien sind nicht kommerziell codesigniert. SHA-256 mit `SHA256SUMS.txt` vergleichen und die Datei ausschließlich vom offiziellen GitHub-Release beziehen.
