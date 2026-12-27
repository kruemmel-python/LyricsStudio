# Cinema Studio 2.2.6

- `KlanggeistCinemaSmoke project` speichert und lädt einen geschnittenen Film mit zwei Wappeneinsätzen sowie ein Musikvideo mit Bildfolge und Zusatzspur. Der Test vergleicht die Projektdaten, exportiert den Film und prüft die Fehlermeldung bei fehlendem Bild.
- `KlanggeistCinemaSmoke ui` prüft die Einsatzliste, das Kopieren und Entfernen von Einsätzen und den Speicherbefehl. Mit `kr 3` und `raven 6` lassen sich der Rabenflug und der Runenkreis exportieren.
- `scripts/bake_ravens.py` erzeugt in Blender die 20 Flugphasen für `assets/Ravens.krfx`. Die fertigen Daten liegen im Repository.


- `KlanggeistCinemaGpuSmoke` prüft die Shader, zehn Presets, acht Regiesignale, die Zeitkurve und den Softwarepfad WARP.
- `KlanggeistCinemaSmoke` öffnet den Dialog in einem Testfenster und prüft Standbilder, Wiedergabe und Export für vier Kombinationen. Die Fälle umfassen Originalton, stummes Hochformat, Einzelbild und Bilderfolge. Die Variante `mix` prüft Pegel und Tonfilter. `hd` exportiert die Bilderfolge in Full HD.
- `KlanggeistMovieSmoke` prüft den bestehenden Filmschnitt mit und ohne Ton. Der Test benötigt einen sechs Sekunden langen Film und einen freien Ausgabepfad.
- `tests/cinema_fixtures.ps1` legt die Testdaten mit einem FFmpeg mit lavfi in einem neuen Ordner an. Die Tests aus diesem Ordner starten. Die erzeugten MP4-Namen enden mit der Prozess-ID. `python tests/check_cinema_output.py <Prozess-ID>` mit absolutem Skriptpfad im Testordner prüft Laufzeiten, Bildanzahl und Randpixel aller vier Exporte.
- `scripts/bake_cinema.py` wird mit Blender im Hintergrund ausgeführt. Hinter `--` folgen der Pfad zu KR-Blender-Studio und der Zielordner assets. Das Projekt Flight.blend liegt unter projects/KlanggeistCinema220.

# Validierung von Version 2.1.3

Dieses Dokument hält die am 27. September 2026 ausgeführten Prüfungen fest.

## Prüfumgebung

- Windows 11 x64
- Visual Studio 2022, x64-Toolchain
- CMake mit Visual-Studio-2022-Generator
- WiX Toolset 7.0.0
- Python 3.12
- Klanggeist-FFmpeg `8.0.git-klanggeist`

## Quellcode- und Regressionstests

- C++-Hauptprogramm mit `/W4`, `/WX`, `/permissive-` und C++20: **bestanden**
- `KlanggeistVideoSmoke` mit dem realen 347 Zeichen langen Segment vom früheren Abbruchpunkt: **bestanden**
- `KlanggeistExportControllerSmoke`, einschließlich Fortschrittsereignis und sauberem Abbruch: **bestanden**
- `KlanggeistLyricsRefreshSmoke`: **bestanden**
- Python-Syntaxprüfung des Whisper-Workers: **bestanden**
- Zwei Python-Regressionstests für Ausgabeordner und Quellidentität: **bestanden**

## 24-Minuten-Regression

Verwendet wurden die reale 24:18-Lyrics-Datei und das zugehörige Audio aus dem gemeldeten Fehlerfall.

- Dauer: 24:18,90
- Bilder: 17
- Timeline: 150 Clips aus harten Schnitten und Crossfades
- Lyrics: 2.907 Segmente, einschließlich des langen Abschnitts bei 04:11
- Testprofil: H.264/AAC, 320 × 180, 10 FPS

Ergebnis:

- FFmpeg-Filtergraph wurde über eine externe Datei geladen: **bestanden**
- Wiederholt verwendete Bilder wurden auf 17 Eingaben dedupliziert: **bestanden**
- Der frühere Abbruchpunkt wurde überschritten und die MP4 bis zum Ende erstellt: **bestanden**
- Ausgabedauer 24:18,90, Video- und Audiostream vollständig vorhanden: **bestanden**
- Laufzeit des automatischen Funktionstests: 50,3 Sekunden

Das reduzierte Testprofil dient der schnellen Regression. Der produktive 1080p30-Pfad verwendet denselben Filtergraphen und dieselbe Lyrics-Timeline.

## Darstellungsprüfung

- Lange Lyrics werden wortweise auf mehrere zeitlich gewichtete Seiten verteilt: **bestanden**
- Schriftgröße, Textfarbe und vertikale Position erreichen nativen Vorschau- und FFmpeg-Renderer: **bestanden**
- Die drei Werte werden in `klanggeist_studio.json` gespeichert und beim nächsten Start begrenzt wieder geladen: **bestanden**
- Globale Abdunklung und Vignette stehen auf null; die Quellhelligkeit bleibt erhalten: **bestanden**

## MSI-Prüfung

- Datei: `KlanggeistLyricsStudio-2.1.3-x64.msi`
- Produkt- und EXE-Version: 2.1.3
- WiX-MSI-Validierung: **bestanden**
- Eigenes Klanggeist-Icon als MSI-/ARP-Icon und für beide Verknüpfungen eingebettet: **bestanden**

Die MSI-Datei wurde gebaut und strukturell validiert, aber im Rahmen dieser Prüfung nicht automatisch auf dem Benutzersystem installiert.

## Bekannte Veröffentlichungseigenschaft

Die MSI-Datei ist nicht mit einem kommerziellen Windows-Code-Signing-Zertifikat signiert. Eine SmartScreen-Rückfrage ist daher möglich und stellt für sich allein keinen Paketfehler dar.
