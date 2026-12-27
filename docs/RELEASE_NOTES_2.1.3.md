# Klanggeist Lyrics Studio 2.1.3

Version 2.1.3 stabilisiert den Videoexport für sehr lange Sprach- und Lyrics-Dateien.

## Videoexport

- Lange Lyrics-Absätze werden automatisch in lesbare, zeitlich verteilte Seiten aufgeteilt.
- Große Mehrbild-Timelines verwenden eine externe FFmpeg-Filterdatei und deduplizieren wiederholt verwendete Bilder.
- Bei einem FAST-Render-Fehler erscheint eine klare Meldung; der speicherintensive native Langzeit-Fallback startet nicht mehr unbemerkt.
- Die Bildhelligkeit bleibt unverändert.
- Schriftgröße, Textfarbe und vertikale Position lassen sich direkt im Videoexport ändern. Ein Klick auf den Prozentwert setzt Größe beziehungsweise Position auf den Standard zurück.

## Validierung

- Der reale 24:18-Minuten-Fall wurde mit der vollständigen Lyrics-Datei, 17 Bildern und 150 Clips erfolgreich bis zum Ende gerendert.
- Der kritische lange Abschnitt bei 04:11 wurde im nativen Compositor und im FFmpeg-Lyrics-Pfad geprüft.
- Die MSI-Datei wurde mit WiX gebaut und validiert.

## Aktualisierung

Die MSI-Version 2.1.3 aktualisiert eine vorhandene 2.1.2-Installation. Klanggeist vor dem Start des Installers schließen. Bereits erzeugte Lyrics, Videos und der Whisper-Modellcache werden nicht als Bestandteil des MSI entfernt.
