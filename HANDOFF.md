# MOLLOCH - Stand 30.12.2026

Ambient-E-Gitarre in C-Standard mit leichtem Drive, Look Film noir. 1.0 vom 28.12.2026; 1.1 (Fingervibrato auf dem Rad, Tremolo wie im Amp, PR #2) am selben Tag abgenommen und freigegeben. 1.2 (HOLD, PR #3) ebenso. 1.3 (tote Toene, SLIDE ueber Akkorden, Slides klingen aus, TONE am Drive, klare Akkorde, PR #4) am 30.12.2026 freigegeben. Homepage-Karte, Manual und Discord-Post haengen am Release.

## Offen
- Markenregister zum Namen nicht geprueft (nur Websuche: kein Plugin, Amp oder Pedal gefunden).
- Zeichenzeit unter Windows nicht gemessen (hier, in Software: 12 ms fuer das ganze Fenster).
- Sein Urteil zu einzelnen Mustern, SIGNATURE-Klaengen und zur gerechneten Mittelstellung; Tempo seines Presets.
- Idee, noch nicht da: Frost, der mit HALL ueber die Gitarre waechst.

## Entscheidungen
- Name MOLLOCH (Moll + Moloch). NACHTSCHICHT verworfen: es gibt schon ein VST3/AU mit dem Namen.
- Stimmung C F A# D# G C = MIDI 36 41 46 51 55 60, 22 Buende. Kein Drop C, keine Powerchords, keine Flageoletts, kein Tremolo-Picking. Wichtig: Slides, Palm Mutes, Akkorde.
- Umschalttasten C0 bis B0 (24-35), D0/D#0 = Hals/Steg; Muster auf G-1 bis A#-1 (19-22); LOW KEYS schaltet alle ab.
- Hals fuer einzelne Toene, Steg fuer Akkorde und tiefe Toene; beide echt aufgenommen; Mitte aus dem Steg gerechnet (`MIDDLE` in voice.h), die Zwischenstellungen aus dem naeheren.
- Mod-Rad = Fingervibrato (`Rock`, `Guitarist::land/rock/shake`), eingemessen an 25 eigenen Toenen: Ton steht 0,35 bis 0,95 s, dann zieht der Finger ihn nur nach oben (ganz oben am Rad rund 48 Cent, zurueck bis 10 Cent darunter), 4,0 dann 4,7 Hz, jeder Schwung anders; bewegt man das Rad bei gehaltenem Ton, kommt es sofort, Aftertouch ebenso. Tremolo = Lautstaerke wie im Amp (MONO an ab Werk), nur ueber DEPTH; das Wandern von links nach rechts gibt es nur mit MONO aus. In 1.0 lag das wandernde Tremolo auf dem Rad: falsch, sein Urteil.
- Klangbank: jeder Anschlag muss klingen (`bank.py` prueft es beim Bauen, `ml_test` im Plugin). Bis 1.2 waren zwei leise Hals-Aufnahmen nur ein Klopfen vor dem Anschlag: tote Toene.
- MPE: eine fester gedrueckte Taste wackelt nur an ihrer Saite (`press/pd/pdTo` je Kanal in `voice.h`, `Band::pressAt`); ohne MPE alle. Am 2.1.2027 freigegeben. Auf einem echten Osmose noch nicht geprueft. Texte zu MPE im Manual (Homepage) ziehen per PR mit Label after-release mit.
- HOLD (Lampe rechts, auch Pedal und F#0): ein Muster laeuft nach dem Loslassen weiter; die naechste neue Taste macht den neuen Akkord aus allem, was in dem Moment gedrueckt ist (`Band::keep`, `Key::in`). Finger, die den alten Akkord bis 160 ms zu spaet verlassen, nehmen ihn mit. Stoppt der Song, stoppt HOLD. Nicht im Klang gespeichert, nur im Projekt.
- Die HOLD-Lampe steht nicht in `scene.py`: `assets.py` setzt sie aus der von LOW KEYS ein (`onemore`).
- Nichts wandert von selbst zwischen links und rechts (der Hall haelt beide Seiten gleich laut).
- TONE neben DRIVE (`SHADE`, id `drivetone`, `Shade` in board.h) faerbt nur den Drive, Mitte = aus, ohne Drive wirkungslos. Fader = gerade Gluehspule (`fader()` in scene.py, `RAIL` und `Control::slider`); ein Ring um DRIVE wurde verworfen.
- Akkorde mit viel Drive: ab DRIVE-Mitte laeuft ein Anteil jeder Saite durch ein eigenes Pedal (`Band::alone`, `SHARE` .7), sonst kaempfen die Saiten in den oberen Mitten. DRIVE bis zur Mitte und einzelne Toene unveraendert.
- Slide-Aufnahmen: `lift()` in bank.py schneidet, wo der Finger die Saite verlaesst, `goes_on()` laesst sie mit dem Ausklang derselben Saite weiterklingen. Test in ml_test.
- DRIVE in der Mitte = seine eigene Einstellung (an seinen Aufnahmen mit Drive eingemessen, im Mittel 1 bis 2 dB je Terz daneben), links cleaner, rechts dreckiger.
- Fremde Dateien (Amps, Boxen, Klaenge) gehoeren nie ins Repo. In oeffentlichen Texten steht nichts zum Aufnahmeweg, und es wird kein bestimmter Amp behauptet.
- Farben: Raum schwarz-weiss, einzige Leuchtfarbe Glut, nur die Gitarre behaelt ihre Farben (Charcoal Frost, Schlagbrett leicht creme).

## Karte
- `dsp/`: `voice.h` Saiten, `band.h` Spielhand und Tasten, `board.h` Drive (`Front`), Amp, Tremolo (`Sway`), Delay und Hall (`Behind`), `patterns.h`. Wer `Amp::box` oder `hp` aendert, muss `AMP` in `tools/sound/bank.py` mit aendern (INIT klingt sonst nicht mehr wie die Aufnahme).
- `src/`: `PluginProcessor` (Parameter in DEF, Klaenge in presets), `PluginEditor` (alles in ml_ui; Glut der Regler: `Control::ember`), `Places.h` schreibt `assets.py`.
- `tools/sound/bank.py ORDNER` baut `res/tones/` (1 bis 2 Minuten; Rohaufnahmen auf seinem Desktop, MOLLOCH REC/CLEAN und DRIVE, nie ins Repo).
- `tools/design/`: Push auf `art/...` rechnet die Teile aus `now.txt` auf GitHub (`jobs.txt`: a dunkel, b hell, s Schalter, m/g Masken), dann `join.py`, `assets.py DIR res/gui`.

## Test
- `cmake -B build-t -G Ninja -DCMAKE_BUILD_TYPE=Release -DML_TOOLS=ON -DML_FORMATS=VST3`, Ziel `ml_test`, `xvfb-run ml_test shots` (Klang, Tasten, Bilder). `tools/engine_test.cpp BANK.bin STROKES.s16` nur die Engine.
- Stand: alles gruen. In einer echten DAW noch nicht geprueft.
- SLIDE ueber gehaltenem Klang (`stays()`, `lineKey`, `SPLIT` in `dsp/band.h`, `split()` in `dsp/voice.h`): Was Pedal, F#0 oder ein gegriffener Akkord haelt, klingt weiter; der Slide laeuft als Kopie auf eigener Saite, und nur er wandert. Ohne Pedal rutscht ein einzelner Ton wie bisher. LUFTGITARRE hat noch die alte Logik. Beim Release den SLIDE-Text im Manual (Homepage) ziehen per PR mit Label after-release mit.

## MPE schaltet sich selbst ein (2.1.2027)
- `src/MpeEar.h` merkt, dass ein MPE-Keyboard spielt (zwei Finger auf eigenen Kanaelen 2 bis 16 mit eigenem Bend, ein dritter Kanal nacheinander, oder RPN 6), `mpeFound()` gibt jedem gehaltenen Ton seinen Kanal. Anlass: Osmose, Lampe aus, Punkt blieb stehen.
- Von Hand ausgeschaltet bleibt aus (`mpeEar` im Projekt). Projekte von vorher bleiben, wie sie waren. Ein normales Keyboard auf irgendeinem Kanal loest nichts aus. Test: `tools/mpe_ear_test.h`, gleich in LUFTGITARRE, BRUMMBAER, MOLLOCH.
