# Klanggeist Lyrics Studio 2.2.4

Unter **Cinema Studio → Atmos.** steht **KR-Emblem** direkt unter **Rabenbund · 3D-Emblem**. Das goldene Wappen mit Krone lässt durch die Öffnungen den Film erkennen. Beide Embleme lassen sich unabhängig voneinander einsetzen. Bei gleichzeitiger Wiedergabe liegt das KR-Wappen vorn. Mit **Start hier** den Einsatz setzen und **Aktiv** einschalten. Bei 100 % Tempo fliegt die Münze drei Sekunden lang ins Bild, steht drei Sekunden frontal still und zerbricht dann in 1.000 Splitter. Nach acht Sekunden ist die Animation vorbei. Bei anderem Tempo bleiben die drei Sekunden Stillstand erhalten. Größe und Deckkraft sind regelbar. Liegt die Endmarke oder das Filmende zu früh, wird die Animation abgeschnitten. Für einen kürzeren Anflug das Tempo erhöhen. Die Kinobalken bleiben im Vordergrund.

Unter **Cinema Studio → Ton** stehen vier neue Effekte zur Wahl. **Weinendes Kind**, **Wolfsheulen**, **Clownsmelodie** und **Lachen** lassen sich einzeln oder gleichzeitig aktivieren. Mit **Start hier** den Einsatz festlegen. Jeder Klang spielt einmal. **Wiederholen** lässt ihn bis zur Endmarke oder zum Filmende laufen. Intensität und Ein- und Ausblendzeiten gelten pro Effekt. Die drei freien Soundspuren bleiben verfügbar.

## Cinema Studio öffnen

Im **Video Editor** entweder **Video laden** wählen oder im Lyrics Editor einen Song öffnen, die Videoerstellung starten und Bilder wählen. **Cinema Studio** öffnet in beiden Fällen dieselbe Effektliste mit Vorschau.

1. Oben einen Look auswählen. **Anwenden** ersetzt die Bild- und Kameraeffekte. **+ Kombinieren** ergänzt einen zweiten Look. Tonspuren und Regieschalter bleiben erhalten. **Zurücksetzen** entfernt alle Cinema-Einstellungen einschließlich der zusätzlichen Tonspuren.
2. Links mit **Bild**, **Atmos.**, **Ton** und **Spuren** durch die Liste springen. Ein Doppelklick oder **Aktiv** schaltet eine Ebene ein oder aus. Mehrere Ebenen können gleichzeitig laufen. **Feuer**, **Nebel** und **Glitzer** im Filmfenster greifen auf dieselben Einstellungen zu.
3. Intensität und Deckkraft wählen. Farbe, Tempo und Größe stehen passend zum Effekt zur Verfügung. Bei **Schärfezone** das Fokuszentrum als X- und Y-Wert zwischen 0 und 100 Prozent angeben.
4. Zum ersten Bild gehen und **Start hier** wählen. Am letzten gewünschten Bild **Ende hier** drücken. Zeitangaben und Fade-Längen sind in Sekunden. Ende 0 gilt bis zum Filmende. **Ganzer Film** löscht die Zeitgrenzen.
5. Für einen Verlauf die Intensität einstellen und **Setzen** drücken. An einer anderen Stelle mit neuer Intensität wiederholen. Die Liste springt zum gewählten Keyframe, **Löschen** entfernt ihn. Bei vorhandenen Keyframes wird zwischen ihren Werten interpoliert. Außerhalb der Marken gilt der nächstgelegene Wert.
6. Mit **Play** vorhören und ansehen. **Übernehmen** bringt die Änderungen in den Editor. **Abbrechen** verwirft die Änderungen seit dem Öffnen des Fensters. **Exportieren** schreibt eine MP4 mit FAST FFmpeg. Vor dem Schließen oder einem Projektwechsel exportieren. Die Einstellungen gelten für die laufende Bearbeitung.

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
- Für Donner und knisterndes Holzfeuer sind zwei Stereo-Klänge enthalten. Das Feuer läuft in einer nahtlosen Schleife. Wind, Regen und Übergangsrauschen werden lokal erzeugt. Donner folgt bei aktivem Blitz dessen Takt. Das Übergangsrauschen reagiert auf die Startmarke und auf Schnitte.
- Unter **Spuren** bis zu drei eigene Tondateien wählen. Start, Ende, Pegel, Tempo, Ein- und Ausblenden und Wiederholung pro Spur einstellen. **Stumm** schaltet nur den Originalton ab. Auch zu stummen Videos lassen sich Geräusche hinzufügen.

### Technik

Die Cinema-Vorschau verarbeitet eine verkleinerte Darstellung. FAST FFmpeg decodiert das Ausgangsmaterial und schreibt H.264 mit 30 Bildern pro Sekunde und bei Ton AAC. Für die Effekte nutzt das Programm Direct3D 11 und bei Bedarf den Softwaretreiber WARP. Komplexe Kombinationen können langsamer laufen. Die Tonmischung braucht während des Exports etwa 11 MiB temporären Speicher pro Minute. KR Blender Studio hat die räumlichen Texturen, Blattansichten und animierten Atmosphären vorproduziert. Die Installation enthält die erforderlichen Daten. Blender wird beim Abspielen und Exportieren nicht gestartet.
