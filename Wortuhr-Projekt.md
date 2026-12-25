# Wortuhr-Projekt — Notizen & Spezifikation

Selbstgebaute Wortuhr (QLOCKTWO-Prinzip) mit österreichischem Dialekt, Datum, Wetter
und Minutenpunkten. Hinterleuchtete Front im Bilderrahmen.

---

## 1. Physischer Aufbau

| Element | Wert |
|---|---|
| LED-Panel | WS2812(B) **16×16** = 256 einzeln ansteuerbare RGB-LEDs |
| Rasterabstand | **10 mm (1 cm)** pro LED/Buchstabe (fix durch Panel) |
| Buchstabenfeld | 16 × 1 cm = **16 × 16 cm** |
| Front/Maske | **20,4 × 20,4 cm** (2,2 cm Rand ringsum), oder passend zum Rahmen |
| Glyphengröße | ca. **6,3 mm** hoch (mittig in der 1-cm-Zelle) |

### Schichtaufbau (vorne → hinten)
```
Glas / Acryl
Maske (bedrucktes Transparentpapier)   ← weiße Zeichen = Licht durch, Schwarz = blockt
Diffusor (Backpapier / Transparentpapier)
Trenngitter (eine Kammer pro Zeichen, ~10 mm hoch, innen weiß)
LED-Panel 16×16
Rückwand + ESP32
```

### Trenngitter (Steckgitter / „egg-crate")
- Verhindert, dass eine LED in Nachbarbuchstaben leuchtet (Blooming)
- 16×16 Kammern à 10×10 mm, Wandhöhe ~10–12 mm, innen weiß
- Bau: Laser-Cut (SVG, aus einer Vorlage mit der Maske) **oder** von Hand
  aus schwarzem Fotokarton (Streifen mit Schlitzen im 10-mm-Abstand ineinanderstecken)
- Ist von vorne **unsichtbar** (versteckt sich hinter den schwarzen Maskenstegen)

### Rahmen
- **20×20×3 cm** reicht knapp (auf flaches Panel + seitliche Kabelführung achten)
- Besser: **Objektrahmen / Boxrahmen** mit 4–5 cm Tiefe
  (Suchbegriffe: „Objektrahmen", „Trikotrahmen", „3D Bilderrahmen tief")
- Empfehlung: **IKEA SANNAHED 25×25** (~4,5 cm tief, mit Passepartout) —
  25 cm außen stört nicht, Passepartout-Öffnung muss min. 16×16 cm freilassen

---

## 2. Das Buchstaben-Layout (finale Maske, 16×16)

```
E S K I S T 2 2 F Ü N F Z E H N
Z W A N Z I G 1 5 3 0 1 1 2 6 L
V O R 1 8 1 3 N A C H N H A L B
D R E I V I E R T E L P Ü B E R
D R E I 2 9 2 0 F Ü N F E L F R
E I N S 1 7 V I E R Z W E I 2 4
S E C H S 1 0 A C H T U H R 3 1
S I E B E N Z W Ö L F 1 6 2 3 T
Z E H N 1 2 N E U N 2 8 1 9 2 5
G U T E N 1 4 2 1 M O R G E N K
A B E N D B T A G 2 7 N A C H T
M A I R O K T B U F E B K X S T
L D E Z T B A U G R J Ä N K X F
N O V D P A P R S J U L U R T B
B L M Ä R S S E P K J U N U H R
W A R M X B • • • • R S K A L T
```
`•` = Minutenpunkt · Einzelbuchstaben/Zahlen ohne Wortfunktion = Deko (leuchten nie)

---

## 3. Funktionen

### Uhrzeit (Zeilen 1–9)
- Standard-Wortuhr-Logik: **ES · IST** + Minuten + Beziehung + Stunde + **UHR**
- Minuten: FÜNF, ZEHN, VIERTEL (Teil von DREIVIERTEL, Z4 Buchst. 5–11), ZWANZIG, HALB, DREIVIERTEL
- Stunden EINS…ZWÖLF, „EIN" (ohne S) für „ein Uhr"

**Regeln für die Beziehungswörter:**
- **ÜBER** ausschließlich zusammen mit **VIERTEL** („viertel über zehn")
- **NACH** und **VOR** nur zu **HALB** und zu vollen Stunden
- Bezug immer auf den **näheren Anker** — volle Stunde oder halb.
  Also „zehn nach halb vier", nicht „zwanzig vor vier".
  Bei :15 und :45 ist der Abstand zu beiden gleich; dort gelten
  VIERTEL ÜBER bzw. DREIVIERTEL.

Daraus ergeben sich alle zwölf Fünf-Minuten-Schritte:
```
:00  ES IST <Stunde> UHR             :30  ES IST HALB <Stunde+1>
:05  ES IST FÜNF NACH <Stunde>       :35  ES IST FÜNF NACH HALB <+1>
:10  ES IST ZEHN NACH <Stunde>       :40  ES IST ZEHN NACH HALB <+1>
:15  ES IST VIERTEL ÜBER <Stunde>    :45  ES IST DREIVIERTEL <Stunde+1>
:20  ES IST ZEHN VOR HALB <+1>       :50  ES IST ZEHN VOR <Stunde+1>
:25  ES IST FÜNF VOR HALB <+1>       :55  ES IST FÜNF VOR <Stunde+1>
```

ℹ️ **ZWANZIG wird dadurch nie geschaltet.** Die sieben Zellen in Zeile 2
sind jetzt reine Deko. Falls du sie zurückgewinnen willst, wäre dort Platz
für weitere Tagesziffern.

⚠️ **Die Lesereihenfolge ist Teil des Layouts.** Man liest das Panel von
links oben nach rechts unten, also entscheidet die Position, nicht die
Reihenfolge im Code. Deshalb stehen `VOR` und `NACH` links von `HALB` in
Zeile 3, und `VIERTEL` links von `ÜBER` in Zeile 4. Wer diese Wörter
verschiebt, muss beide Bedingungen gleichzeitig erfüllen — sonst liest
sich z. B. „fünf halb vor drei". Der Simulator gibt die Wörter in
Lesereihenfolge aus, damit so etwas auffällt.

**UHR kommt zweimal vor** — Zeile 7 (Sp. 12–14) und Zeile 15 (Sp. 14–16).
Die Stundenwörter liegen über fünf Zeilen verteilt, ein einzelnes UHR könnte
also nie hinter allen stehen. Die Logik wählt automatisch das erste UHR, das
in Lesereihenfolge hinter dem Stundenwort liegt:

| Stunde | UHR |
|---|---|
| EINS · ZWEI · DREI · VIER · FÜNF · SECHS · ACHT · ELF | Zeile 7 |
| SIEBEN · ZWÖLF · NEUN · ZEHN | Zeile 15 |

Bei den vier unteren Stunden steht UHR damit hinter dem Gruß. Das fällt
nicht auf, weil Zeit und Gruß in verschiedenen Farben leuchten — liest man
nur die Zeit-Farbe, ergibt sich „ES IST SIEBEN UHR".

### Minutenpunkte (Zeile 16, Mitte, 4 Punkte)
- Wortuhr geht nur auf 5 Min genau → 1–4 Punkte zeigen die fehlenden Minuten (+1…+4)
- z. B. 10:17 = „VIERTEL ÜBER ZEHN" + 2 Punkte

### Grüße (Zeilen 10–11)
- GUTEN MORGEN / GUTEN TAG / GUTEN ABEND / GUTE NACHT (GUTE = GUTEN ohne N)

### Wetter (Zeile 16)
- **WARM** (links) · **KALT** (rechts) — je nach Temperatur (ESP32 holt's per WLAN oder Sensor)

### Datum
- **Tag (1–31):** als benachbarte Ziffern im Feld verstreut. Zwei nebeneinander
  leuchtende Ziffern ergeben die Zahl (z. B. „2"+„7" = 27). Alle Tage 1–31 abgedeckt.
- **Monat:** Kürzel JÄN, FEB, MÄR, APR, MAI, JUN, JUL, AUG, SEP, OKT, NOV, DEZ
  (Zeilen 12–15, absichtlich unregelmäßig/durchgemischt platziert)

Tag-Nummer → Zeile, in der die Ziffern nebeneinander stehen:
```
10:Z7  11:Z2  12:Z9  13:Z3  14:Z10 15:Z2  16:Z8  17:Z6
18:Z3  19:Z9  20:Z5  21:Z10 22:Z1  23:Z8  24:Z6  25:Z9
26:Z2  27:Z11 28:Z9  29:Z5  30:Z2  31:Z7   1–9: überall
```

---

## 4. Dateien

**Projektordner:** `/Users/jamai/work/jakob/wordClock/`

```
Wortuhr-Maske.svg      druckfertige Maske (204×204 mm, 16×16, 10-mm-Raster)
Wortuhr-Projekt.md     dieses Dokument
platformio.ini         Build-Konfiguration (esp32dev + sim)
tools/layout_data.py   ►  DIE Buchstaben-Matrix — einzige Wahrheitsquelle
tools/segments.py      Wortkoordinaten, im Raster gesucht statt hartkodiert
tools/gen_mask.py      erzeugt Wortuhr-Maske.svg
tools/gen_layout.py    erzeugt src/layout.h + src/layout_grid.h
tools/gen_web.py       erzeugt web/wortuhr.html
tools/web/             Vorlage + JS-Uhrlogik für die Webvorschau
tools/verify_web.js    vergleicht JS-Logik gegen C++-Logik (alle 1440 Minuten)
web/wortuhr.html       GENERIERT — Live-Vorschau im Browser
src/config.h           Pin, Helligkeit, Ausrichtung, Modus, Farben, Wetter
src/layout.h           GENERIERT — Wortkoordinaten (row, col, len)
src/layout_grid.h      GENERIERT — Glyphen, für Nachrichten und Simulator
src/mapping.cpp        Zeile/Spalte → LED-Index (Serpentine)
src/clock_words.cpp    Zeit/Datum/Wetter → Wortliste (hardware-unabhängig)
src/weather.cpp        Temperatur von Open-Meteo (ohne API-Key)
src/settings.cpp       Einstellungen im Flash (NVS), Standardwerte aus config.h
src/webui.cpp          Webserver der Uhr: Einstellungsseite + /api/settings
src/letter_text.cpp    Nachricht → Buchstaben der Maske (hardware-unabhängig)
src/settings.html      die Einstellungsseite (wird in die Firmware eingebettet)
src/main.cpp           Setup, Loop, Testmodi
src/sim/main.cpp       ASCII-Simulator für den Mac
src/secrets.h          WLAN-Zugangsdaten (git-ignored, aus .example kopieren)
```

⚠️ **Layout niemals direkt in `layout.h` oder der SVG ändern.** Beide werden
generiert. Änderung immer in `tools/layout_data.py`, danach beide Generatoren
laufen lassen:
```bash
python3 tools/gen_mask.py && python3 tools/gen_layout.py && python3 tools/gen_web.py
```
`gen_layout.py` sucht jedes Wort im Raster und bricht bei Nichtfinden,
Mehrdeutigkeit oder falscher Tagesziffer ab — ein Layoutfehler fällt damit
sofort auf, statt still die falschen LEDs anzusteuern.

### Drucken
- Papier: **lasergeeignetes Transparentpapier (~100–140 g/m²)** — bester Kompromiss
  (Alternative: Laser-Overheadfolie + Diffusor für schärferen Kontrast)
- **In 100 % / „Tatsächliche Größe" drucken — NICHT „An Seite anpassen"!**
- Passt auf **A4** (20,4×20,4 cm < 21×29,7 cm) — aber nur 3 mm Luft je Seite, randloser Druck oder Rand nachträglich schwärzen
- Nachmessen: 10 Zellen = genau 10 cm
- Schwarz satt: Tonerdichte auf Max, ggf. 2× deckungsgleich drucken
- Tipp: aus **PDF** drucken (Inkscape: Datei → Speichern unter → PDF)

---

## 5. Elektronik

### Controller: **ESP32**
- WLAN eingebaut → Uhrzeit per NTP (automatisch, inkl. Sommer-/Winterzeit) + Wetter per API
- Steuert die 256 LEDs über **eine Datenleitung** (ein GPIO-Pin)
- (Raspberry Pi 3 ginge auch, ist aber overkill/fummeliger → ESP32 bevorzugt)

### Stromversorgung
- **5-V-USB-Netzteil, 2–3 A** (normales Handy-Ladegerät) am ESP32
- Der ESP32 versorgt die Matrix mit (5V vom ESP32-5V/VIN-Pin → Matrix 5V)

**Durchgerechnet** (mit der echten Wortlogik über alle Minuten/Tage/Monate,
Datenblattwerte 20 mA je Kanal, 0,8 mA Ruhestrom je LED):

Worst Case ist **47 von 256 LEDs**, am 10. Jänner um 06:39 —
`ES IST FÜNF NACH HALB SIEBEN ●●●● GUTEN MORGEN 10 JÄN WARM`

| Helligkeit | Grundlast | LEDs | gesamt |
|---:|---:|---:|---:|
| 255 (100 %) | 205 mA | 1973 mA | 2178 mA |
| 120 (47 %) | 205 mA | 928 mA | 1133 mA |
| **60 (24 %)** ← eingestellt | 205 mA | 464 mA | **669 mA** |
| 40 (16 %) | 205 mA | 309 mA | 514 mA |

- Beide Effekte zählen: dass nur wenige LEDs leuchten (statt 15,4 A für
  „alles voll weiß"), **und** die Dimmung. Ohne Dimmung wären es 2,2 A.
- ⚠️ **Die Grundlast von ~205 mA lässt sich nicht wegdimmen** — jeder WS2812B
  zieht Strom für seinen Treiber-IC, auch dunkel. Bei Stufe 60 ist das fast
  ein Drittel des Gesamtstroms; weiteres Dimmen bringt entsprechend wenig.
- Der Strom fließt durch **USB-Stecker und Schutzdiode des ESP32-Boards**,
  nicht direkt vom Netzteil. Manche Devkits sichern diesen Pfad mit 500 mA ab.
  Deshalb zusätzlich `LED_MAX_MILLIAMPS = 800` in `config.h` — FastLED regelt
  die Helligkeit selbsttätig herunter, falls ein Bild darüber käme.
- Warnzeichen für zu viel Last: ESP32 startet neu / LEDs flackern / USB wird warm
  → dann 5 V direkt an der Matrix einspeisen (parallel zum ESP32).

### Verkabelung
```
USB-Netzteil (5V/2–3A) ──USB──► ESP32
                    ESP32 5V/VIN ──────► Matrix 5V
                    ESP32 GND    ──────► Matrix GND   (gemeinsame Masse!)
                    ESP32 D4   ─[330Ω]─► Matrix DIN
```
- Datenleitung auf die **DIN**-Seite des Panels (Pfeil beachten)
- **Datenpin ist D4 (GPIO 4)**, nicht D5: GPIO 5 hängt auf diesem Board fest auf
  HIGH und gibt kein Signal aus. Eingestellt über `LED_DATA_PIN` in `config.h`.
- Bauteile: **330–470 Ω** in Datenleitung, **1000 µF** Kondensator über 5V/GND am Panel
- Optional: Levelshifter **74HCT125** (3,3 V → 5 V Daten, für Zuverlässigkeit)

---

## 6. Software

**PlatformIO** (Core 6.1.19) in eigener pyenv-Umgebung `pio-310`,
verlinkt nach `~/.local/bin/pio`. Board `esp32dev`, Framework Arduino,
Bibliothek **FastLED 3.10.2**.

```bash
pio run                    # Firmware bauen
pio run -t upload          # flashen
pio device monitor         # serielle Ausgabe (115200 Baud)
pio run -e sim -t exec     # Uhr als ASCII am Mac rendern (ohne Hardware)
```

Der Simulator nimmt optional einen Zeitpunkt entgegen:
```bash
.pio/build/sim/program 15 45 6 8 22.5    # 15:45, 6. Aug, 22,5 °C
```

### Webanzeige
`web/wortuhr.html` — die Uhr als echte Anzeige: Panel bildschirmfüllend,
keine Bedienelemente, echte Wiener Zeit (`Intl`, Europe/Vienna, inkl.
Sommerzeit). Einzelne Datei, per Doppelklick zu öffnen. Klick oder `F`
schaltet auf Vollbild, ein Wake Lock hält ein Wandtablet wach.
Veröffentlicht unter <https://claude.ai/code/artifact/76da19a7-b20c-4a44-98f2-e2188b4d4ba3>.

Tab-Titel und Favicon laufen mit: der Titel zeigt die Wortzeit
(„Zehn vor halb vier · Wortuhr"), das Favicon zeichnet das Panel pixelgenau
nach — ein Pixel je LED, weil ein Favicon zufällig genau 16×16 ist.
Beides greift nur, wenn die Seite das Hauptdokument ist; im veröffentlichten
Artefakt läuft sie in einem iframe, dort gehört der Tab claude.ai.

Verstecke Parameter zum Prüfen der Wortregeln — ohne sichtbare Oberfläche:
```
?t=15:45     einen Zeitpunkt einfrieren
?demo=1      den Tag in Fünf-Minuten-Schritten durchlaufen
```

**Wetter:** Die Seite holt die Temperatur von Open-Meteo, genau wie die
Firmware. Als veröffentlichtes Artefakt greift eine CSP, die externe Hosts
blockiert — dort bleiben WARM/KALT dunkel. Von einem eigenen Webserver
ausgeliefert funktioniert der Abruf.

Die Wortlogik existiert damit zweimal (C++ für den ESP32, JS für den Browser)
und kann auseinanderlaufen. Dagegen gibt es einen Abgleich über alle
1440 Minuten eines Tages:
```bash
pio run -e sim && node tools/verify_web.js
```

### Einstellungsseite (auf der Uhr)

Die Uhr hat einen eigenen kleinen Webserver: im selben WLAN
**http://wortuhr.local** öffnen (oder die IP aus dem seriellen Log). Dort
lassen sich alle Farben, die Schalter für Begrüßung / Datum / WARM-KALT /
Temperatur / Minutenpunkte, die Helligkeit und der Nachtmodus ändern — die
Uhr übernimmt jede Änderung sofort.

Die Werte liegen im Flash (NVS) und überleben Stromausfall **und neu
Flashen**. Die Werte in `config.h` sind nur die Standardwerte; nach einer
Änderung dort auf der Seite „Auf Standard zurücksetzen" drücken. Kein
Passwort — jeder im WLAN kann die Seite öffnen.

### Nachrichten

Oben auf der Einstellungsseite: Text (max. 100 Zeichen), Farbe und auf Wunsch
eine Wiederholung. Die Uhr buchstabiert die Nachricht Wort für Wort mit den
Buchstaben der Maske: Sie leuchten nacheinander auf, das fertige Wort bleibt
kurz stehen, dann kommt das nächste. Nach zwei Durchgängen kehrt die Uhrzeit
zurück. „Stopp" bricht ab und beendet auch die Wiederholung. Im Nachtmodus
pausieren Wiederholungen; „Anzeigen" geht immer, dann gedimmt.

Mit „dauerhaft, bis Stopp" läuft die Nachricht ohne Pause weiter, auch nachts
(gedimmt) und nach einem Neustart. Die Uhrzeit ist so lange nicht zu sehen.
Über die API: `repeat=-1`.

Die Buchstaben eines Wortes liegen möglichst in Leserichtung und
nebeneinander. Geht das nicht auf, springen die letzten Buchstaben nach oben
zurück; Wörter über 16 Buchstaben werden auf mehrere Bilder geteilt. ß wird zu SS. **Q und Y fehlen auf der Maske**, dafür leuchten K und
I. Satzzeichen und Emojis fallen weg. Tempo: `MESSAGE_LETTER_MS`,
`MESSAGE_WORD_MS` und `MESSAGE_PASSES` in `config.h`.

Auch ohne Seite, z. B. aus einem Skript:
```bash
curl http://wortuhr.local/api/message --data-urlencode "text=Essen ist fertig!"
curl -X POST http://wortuhr.local/api/message/stop
.pio/build/sim/program text "Hallo"      # Wörter am Mac ansehen
```

### Panel-Ausrichtung bestimmen
Das Panel ist schlangenförmig (Zickzack) verdrahtet, und wo LED 0 sitzt,
ist von Hersteller zu Hersteller verschieden. `src/mapping.cpp` bildet alle
Varianten über vier Flags in `config.h` ab — kein Code muss angefasst werden:

| Flag | Bedeutung |
|---|---|
| `MATRIX_FLIP_X` | LED 0 liegt rechts in ihrer Zeile |
| `MATRIX_FLIP_Y` | LED 0 liegt in der untersten Zeile |
| `MATRIX_COLUMN_MAJOR` | Strip läuft spalten- statt zeilenweise |
| `MATRIX_SERPENTINE` | Zeilen wechseln die Richtung (Normalfall) |

Ablauf über `RUN_MODE` in `config.h`:
1. `TestFirstLed` — nur LED 0 leuchtet rot → **welche Ecke?** → `FLIP_X`/`FLIP_Y`
2. `TestOrientation` — LED 0…15 wandern → Laufrichtung, Zeile vs. Spalte,
   und ob die zweite Zeile (grün) vorwärts oder rückwärts läuft → `SERPENTINE`
3. `TestMapping` — Zeile 0 rot, Spalte 0 grün. Stimmen die Flags, liegt Rot
   oben, Grün links, und die Ecke oben links ist gelb.
4. `TestAllWords` — jedes Wort einzeln, zur Kontrolle gegen die Maske
5. `Clock` — Normalbetrieb

### Uhr-/Datum-/Wetter-Logik
`clock_words.cpp` — bewusst ohne Arduino-Abhängigkeiten, damit sie am Mac
testbar ist. Zeit → Wortliste (österr. Dialekt), Minutenpunkte, Grüße,
Tag+Monat, WARM/KALT. Zeit per NTP (`at.pool.ntp.org`, Zeitzone
Europe/Vienna inkl. Sommerzeit), Temperatur von **Open-Meteo** (kein
API-Key nötig, Koordinaten in `config.h`, Default Graz).

Helligkeit ist in `config.h` auf 60/255 (~24 %) begrenzt — nicht erhöhen,
solange die Matrix am 5-V-Pin des ESP32 hängt.

### Nächste Schritte
1. `src/secrets.h` mit WLAN-Zugangsdaten füllen
2. ESP32 + Panel verkabeln (DIN, 5V, GND, gemeinsame Masse)
3. `RUN_MODE = TestFirstLed` flashen → Ausrichtungs-Flags bestimmen (s. o.)
4. `RUN_MODE = TestAllWords` → Wortpositionen gegen die Maske prüfen
5. `RUN_MODE = Clock` → Normalbetrieb
6. Maske drucken, Trenngitter bauen, in Rahmen montieren
