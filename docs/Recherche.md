# Alesis Ion Nachbau: Recherche-Dossier

Stand: 26. Dezember 2026

## Ergebnis: Der Nachbau ist machbar

Der Ion ist ungewöhnlich gut dokumentiert. Service-Manual mit Stückliste, DSP-Datenblatt, Referenz-Anleitung und ein Patchformat aus der Community sind öffentlich auffindbar. Nicht dokumentiert ist der DSP-Code, also genau das, was den Klang ausmacht. Diese Lücke schließen Messungen am Original.

| Weg | Was entsteht | Größte Hürde | Einschätzung |
| --- | --- | --- | --- |
| Software-Nachbau | Plugin oder Standalone-Synth, der Ion-Patches lädt | Filter und Oszillatoren dem Original angleichen | Bester Einstieg |
| Neue Hardware | Eigenes Gerät mit modernem Prozessor und 30 Endlosreglern | Zusätzlich Platinen, Gehäuse, Bedienfeld | Zweiter Schritt, nutzt denselben Klangkern |
| Emulation der Firmware | Original-Code läuft auf nachgebildeten Chips | Unbekannte FPGA-Logik, Firmware ist geschützt | Größte Klangtreue, hohes Risiko |
| Platinengetreue Kopie | Gerät mit den Original-Chips | Alte Spezialchips beschaffen, Firmware und FPGA-Inhalt nötig | Nicht empfohlen |

**Empfehlung:** zuerst den Klangkern in portablem C++ bauen und gegen das Original messen. Derselbe Kern lässt sich danach in ein Plugin oder in Hardware einsetzen.

## Technische Eckdaten

| Bereich | Wert | Quelle |
| --- | --- | --- |
| Stimmen | 8, vierfach multitimbral | [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion) |
| Pro Stimme | 3 Oszillatoren, 2 Filter, 3 Hüllkurven, 2 LFOs | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| Speicher | 512 Programme in vier Bänken | [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion) |
| Audioausgänge | 4 × 6,3 mm TRS, max. +18 dBu, 1 kΩ | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| Audioeingänge | 2 × 6,3 mm TRS, max. +5,2 dBu, 10 kΩ | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| Audioqualität | SNR über 95 dB(A), THD+N unter 0,005 % | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| Tastatur | 49 Tasten, Fatar TP/7BA, Velocity und Release-Velocity, kein Aftertouch | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/), [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion) |
| Bedienung | 30 Endlosregler, 70 Taster, 3 Räder, Display 160 × 160 | [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion) |
| Maße, Gewicht | 838 × 95 × 330 mm, 9 kg | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| Leistung | max. 12 W | [Service-Manual](https://manualmachine.com/alesis/ion/24437565-service-manual/) |

Widersprüchlich ist die Zahl der Setups: Das Service-Manual nennt 32, Sound On Sound 64. Dein Gerät zeigt, was stimmt.

## Klangerzeugung

![Signalweg einer Stimme bis zum Ausgang](signalweg.png)

Die Reihenfolge ist aus der [Referenz-Anleitung](https://manualmachine.com/alesis/ion/3444-user-manual) abgeleitet, nicht aus einem Blockschaltbild. Der Abgriff des Effekt-Sends ist noch am Gerät zu prüfen.

### Oszillatoren

- **Wellenformen:** Sinus, Tri/Saw und Puls, stufenlos verformbar von −100 bis +100 %.
- **Tonhöhe:** ±3 Oktaven, ±7 Halbtöne, ±99,5 Cent.
- **Sync:** Oszillator 1 ist immer Master. Hard Sync setzt den Slave zurück, Soft Sync kehrt seine Laufrichtung um.
- **FM:** 3→2→1, 3→1←2 oder 2→1. Linear bei 100 % ergibt Modulationsindex 32, exponentiell bis zu sechs Oktaven in jede Richtung.
- **Aliasing:** Mit OS 1.03 wurde die [Bandbegrenzung verbessert](https://forums.musicplayer.com/topic/73279-alesis-ion-os-update-fixes-aliasing/) und die höchste Grundfrequenz begrenzt. Das Verfahren selbst ist nicht veröffentlicht.

### Filtertypen

Die Vorbilder nennt Alesis nur als Kürzel. Die Zuordnung stammt aus [Kommentaren bei Matrixsynth](https://www.matrixsynth.com/2006/03/alesis-ion-filter-types.html) und ist unbestätigt.

| Typ | Aufbau | Vermutetes Vorbild oder Merkmal |
| --- | --- | --- |
| mg | Tiefpass, 4 Pole | Moog, schwingt selbst |
| ob | Tief-, Band- und Hochpass, je 2 Pole | Oberheim |
| op | Hochpass, 4 Pole | Vom mg-Modell abgeleitet, ab OS 1.03 |
| rp | Tiefpass, 4 Pole | ARP 2600 (fraglich), übersteuert bei hohem Pegel |
| tb | Tiefpass, 3 Pole | Roland TB-303 |
| jp | Tiefpass, 4 Pole | Laut Kommentar Roland JP-8000; die Beschreibung passt auch zum Jupiter-8 |
| 8-Pol | Tiefpass, 8 Pole | Eigenentwicklung |
| 8ve | 2 Bandpässe, je 2 Pole | Eine Oktave Abstand |
| 6-Pol | Bandpass, 6 Pole | Übersteigerter ob-Bandpass |
| Phase Warp | 8 Allpässe in Reihe | Analoger Phaser |
| Comb 1 und 2 | Kammfilter | Nr. 2 zusätzlich gefiltert |
| Comb 3 und 4 | Kammfilter | Tiefere Kerben, Nr. 4 mit negativer Rückkopplung, ab OS 1.03 |
| Formant 1 bis 3 | 3, 3 und 5 Bänder | Vokale ah/oo, oh/ee, fünfbandig |
| Band Limit | Hoch- und Tiefpass, je 2 Pole | Resonanz bestimmt die Bandbreite |

Das sind 20 Typen plus Bypass. Dazu passt der Wertebereich 0 bis 20 im [Patchformat](https://medias.audiofanzine.com/files/midi-sysex-472872.pdf).

### Modulation

| Baustein | Werte |
| --- | --- |
| Hüllkurven | Attack und Decay 0,5 ms bis 30 s, Release 2 ms bis 30 s, zusätzlich Sustain-Zeit, Loop, Freerun |
| Hüllkurvenform | Linear, exponentiell positiv oder negativ |
| LFOs | 0,01 bis 1000 Hz, Sinus, Dreieck, Säge, Rechteck, je mit 90°-Variante |
| Sample & Hold | Jede Modulationsquelle als Eingang, Glättung einstellbar |
| Matrix | 12 Verbindungen mit Stärke und Offset, 78 Ziele |
| Tracking Generator | 12 oder 16 Punkte je Seite, interpoliert oder gestuft |

Werte aus der [Referenz-Anleitung](https://manualmachine.com/alesis/ion/3444-user-manual), Zahl der Ziele aus [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion).

### Drive und Effekte

- **Drive pro Part:** Compressor, RMS Limiter, Tube Overdrive, Distortion, Tube Amp, Fuzz Pedal.
- **Master-Effekte:** Super Phaser, String Phaser, Theta Flanger, Thru Zero Flanger, Chorus, Slap Back bis 80 ms und 40-Band-Vocoder. Einen Hall gibt es nicht.

## Hardware

Neun AL3101-DSPs rechnen den Klang: laut [Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion) einer pro Stimme und einer für Effekte. Ein ColdFire-Prozessor steuert das Gerät.

| Funktion | Bauteil laut [Stückliste](https://manualmachine.com/alesis/ion/24437565-service-manual/) |
| --- | --- |
| Hauptprozessor | Motorola ColdFire MCF5206E, 54 MHz |
| Audio-DSPs | 9 × Alesis AL3101 (U21 bis U29) |
| FPGA | Altera EP1K30QC208-2 |
| A/D-Wandler | 1 × AL1101, 24 Bit |
| D/A-Wandler | 2 × AL1201, 24 Bit |
| Arbeitsspeicher | 2 × DRAM 256K × 16, 1 × SRAM 32K × 8 |
| Flash | 512K × 16 |
| Analogteil | TL084 und MC33079 |
| Reglerabfrage | 4 × CD4051 |
| Display | Hantronix 160 × 160 mit LED-Beleuchtung |
| Endlosregler | Doppelpotis 5 kΩ, 360° |
| Dateneingabe | Encoder mit 24 Rasten |
| Netzteil | Schaltnetzteil, +5 V, ±12 V und einstellbare Regler |

Die Platinen: Hauptplatine, Netzteil, Bedienfeld links, Bedienfeld rechts und die LED-Platine der Räder.

### Was der DSP über den Klang verrät

| Eigenschaft des AL3101 | Wert laut [Datenblatt](https://datasheet.datasheetarchive.com/originals/crawler/wavefrontsemi.com/498dad6d926b33b48be5fb77d7a8987c.pdf) | Folge für den Nachbau |
| --- | --- | --- |
| Programm | 1024 Befehle pro Sample | Eine ganze Stimme muss hineinpassen, die Algorithmen sind also kompakt |
| Datenspeicher | 1024 Worte zu 28 Bit | Bei 48 kHz höchstens 21 ms Verzögerung, das begrenzt die Kammfilter |
| Zahlenformat | Festkomma S3.24, Begrenzung bei ±8 | Internes Clipping ist hart und genau nachbildbar |
| Abtastrate | 30 bis 50 kHz, typisch 48 kHz | Die Rate des Ion ist nicht belegt und muss gemessen werden |
| Sonderbefehle | Logarithmus und Antilogarithmus | Naheliegend für Tonhöhen und Filterfrequenzen |

Die Spalte „Folge“ ist meine Ableitung. Offen ist, welche Aufgaben das FPGA übernimmt.

### Diagnosemodus

Beim Einschalten **PAGE <** und **PAGE >** gleichzeitig halten. Der Modus testet Regler, Tasten, Tastatur, MIDI, Audio und jede Stimme einzeln. Er enthält auch die Kalibrierung der Räder.

## MIDI, SysEx und NRPN

Jeder Patch lässt sich per MIDI abrufen und vollständig zerlegen. Grundlage ist die [Formatbeschreibung von Bernard Escaillas](https://medias.audiofanzine.com/files/midi-sysex-472872.pdf) von 2008. Voraussetzung ist [OS 1.06](https://drivers.softpedia.com/get/FIRMWARE/Others/Alesis-Ion-Micron-Firmware-106.shtml), das die Abfrage eingeführt hat.

| Zweck | Nachricht (hex) |
| --- | --- |
| Einzelnen Patch anfordern | F0 00 00 0E 22 41 0x 00 yy F7 |
| Ganze Bank anfordern | F0 00 00 0E 22 41 0x 01 00 F7 |

x ist die Bank: 0 Red, 1 Green, 2 Blue, 3 Yellow, 4 Edit. yy ist die Patchnummer von 00 bis 7F, in der Edit-Bank von 00 bis 03.

- **Länge:** Ein Patch kommt als 434 MIDI-Bytes, eine Bank als 46.154.
- **Kodierung:** Je 8 MIDI-Bytes enthalten 7 Datenbytes. Das erste Byte trägt die höchsten Bits der folgenden sieben.
- **Inhalt:** 378 Datenbytes, davon 315 für den Patch selbst.
- **Prüfung:** Kennung „Q01SYNTH“, 32-Bit-Prüfsumme und Größenangabe. Fehler bei Kennung oder Größe führen zur Ablehnung.
- **Byte-Reihenfolge:** Big-Endian, meist mit Vorzeichen.

Die Regler senden NRPNs über CC 98/99 und CC 38/6, seit OS 1.06 wahlweise auch normale CCs. Negative Werte sind Ion-spezifisch kodiert und sollten am Gerät mitgeschnitten werden.

Für den Nachbau heißt das: Er sollte das 315-Byte-Format intern abbilden. Dann laufen Original-Patches direkt, und der Vergleich mit dem Gerät lässt sich automatisieren.

### Befunde aus Firmware 1.06 und Gegenprobe

- **Aufbau:** Die Firmware ist eine einzige SysEx-Nachricht mit 711.618 Bytes, erstellt am 22.09.2004. Sie ist nicht verschlüsselt.
- **Filterliste:** Die Texte der Firmware bestätigen 20 Typen plus Bypass und ihre Nummern im Patchformat.
- **Bitfolge:** Beim Entpacken gehört das oberste Bit des Kopfbytes zum ersten Datenbyte. Damit stimmt die Prüfsumme eines echten Micron-Patches.
- **Korrekturen an der Formatbeschreibung:** Shape von Oszillator 3 liegt bei Index 95. Oktave und Halbton der drei Oszillatoren liegen bei 96, 100 und 101. Quelle dafür ist der Editor [micronau](https://github.com/retroware/micronau).
- **Schalter:** Sync, Unison, Portamento und LFO-Sync sind umgekehrt gespeichert, 0 bedeutet „an“.

Der DSP-Code der Firmware wurde nicht ausgewertet und fließt nicht in den Nachbau ein.

## Vorhandene Vorarbeiten

Eine fertige Emulation des Ion habe ich nicht gefunden, nur Editoren, die das echte Gerät steuern. Einige Projekte sparen trotzdem viel Arbeit.

| Projekt | Nutzen | Einschränkung |
| --- | --- | --- |
| [AIM-Editor](https://github.com/adamjvr/AIM-Editor) | JSON-Liste mit 217 Parametern, 190 mit SysEx-Feldern und 199 mit NRPN-Adressen verknüpft | Am Ion nicht geprüft, Lizenzangaben widersprüchlich |
| [Micronux](https://github.com/bergamote/micronux) | Python-Editor, nutzt den Patch-Dekoder von Alesis | Für den Micron |
| [ion-editor](https://www.hypersynth.com/ion-editor.html) | Editor für Ion und Micron, gut zum Vergleichen | Nur als Programm |
| [sst-filters](https://github.com/surge-synthesizer/sst-filters) | Ladder-, OB-Xd-, Dioden- und Kammfilter als C++-Ausgangspunkt für mg, ob, tb und Comb | GPL v3: Wer es weitergibt, muss den eigenen Code ebenfalls unter GPL stellen |
| [Midiverb-Emulator](https://github.com/thement/midiverb_emulator) | Zeigt, dass sich Alesis-DSP-Code nach C übersetzen lässt | Ältere, andere DSP-Familie |

Micron und Akai Miniak nutzen denselben Klangkern. Auch das [Service-Manual des Micron](https://www.polynominal.com/alesis-micron/assets/files/alesis-micron-service-manual.pdf) führt neun AL3101 auf. Unterlagen zu beiden Geräten helfen also weiter.

### Rechtliches

Die Firmware ist urheberrechtlich geschützt und gehört in keinen veröffentlichten Nachbau. Ein eigener Klangkern, der nur nach Messungen entsteht, ist der sauberere Weg. Name und Logo von Alesis sollten nicht verwendet werden. Für eine Veröffentlichung oder einen Verkauf ist anwaltlicher Rat sinnvoll, dies hier ist keine Rechtsberatung.

## Messplan am Original

Alle Messungen laufen über die Buchsen, das Gerät bleibt geschlossen. Im Inneren sitzt ein Netzteil mit lebensgefährlicher Netzspannung, das auch nach dem Ausstecken geladen sein kann.

Besonders nützlich ist der Audioeingang: Er führt durch die Filter. So lassen sich die Filter mit eigenen Testsignalen messen, ohne Einfluss der Oszillatoren.

1. OS-Version prüfen und alle vier Bänke per SysEx sichern.
2. Init-Patch bauen: Filter, Drive und Effekte auf Bypass, Analog Drift aus.
3. Oszillatoren aufnehmen, 24 Bit und möglichst 96 kHz.
4. Filter über den Audioeingang vermessen.
5. Hüllkurven, LFOs, Drive und Effekte erfassen.

| Baustein | Messung | Liefert |
| --- | --- | --- |
| Abtastrate | Spiegelfrequenzen sehr hoher Töne | Interne Taktung |
| Oszillatoren | Jede Wellenform, Shape in 25-%-Schritten, jede Oktave | Wellenform und Aliasing |
| Sync und FM | Feste Verhältnisse, FM bei 25, 50 und 100 % | Kennlinie des FM-Pegels |
| Filter, linear | Leiser Sinus-Sweep, mehrere Cutoff- und Resonanzwerte | Frequenzgang |
| Filter, nichtlinear | Derselbe Sweep mit steigendem Pegel | Sättigung, besonders bei mg, rp und Comb 4 |
| Cutoff-Regler | Selbstschwingung über den ganzen Bereich | Stimmung und Auflösung |
| Hüllkurven | Gehaltener Ton, alle Kurvenformen | Verlauf und Steuerrate |
| Drive | Sinus mit steigendem Pegel | Übertragungskennlinie |

Pegel beachten: Der Eingang verträgt höchstens +5,2 dBu, der Ausgang liefert bis +18 dBu.

## Offene Fragen

- [x] Welcher Weg: VST-Plugin
- [x] Welche OS-Version läuft auf dem Gerät: 1.06
- [ ] Welches Modell der Behringer U-Phoria, und hat es MIDI?
- [ ] Welche DAW, Windows oder Mac?
- [ ] Soll das Ergebnis privat bleiben oder veröffentlicht werden?
- [ ] Mit welcher Abtastrate und welcher Steuerrate arbeitet der Ion?
- [ ] Wie viele Oktaven bewegen Filter-Hüllkurve und Matrix bei 100 %?
- [ ] Welche Aufgaben hat das FPGA?

## Quellen

**Gelesen (automatisch ausgewertet)**

- [Service-Manual Alesis Ion (Q01)](https://manualmachine.com/alesis/ion/24437565-service-manual/)
- [Referenz-Anleitung Alesis Ion](https://manualmachine.com/alesis/ion/3444-user-manual), ohne die letzten Seiten mit den Effektparametern
- [Datenblatt AL3101/AL3102](https://datasheet.datasheetarchive.com/originals/crawler/wavefrontsemi.com/498dad6d926b33b48be5fb77d7a8987c.pdf)
- [SysEx-Format von Bernard Escaillas](https://medias.audiofanzine.com/files/midi-sysex-472872.pdf)
- [Testbericht Sound On Sound](https://www.soundonsound.com/reviews/alesis-ion)
- [Filtertypen bei Matrixsynth](https://www.matrixsynth.com/2006/03/alesis-ion-filter-types.html)
- [Forum zu OS 1.03 mit Aussagen von Alesis](https://forums.musicplayer.com/topic/73279-alesis-ion-os-update-fixes-aliasing/)
- [Firmware 1.06](https://drivers.softpedia.com/get/FIRMWARE/Others/Alesis-Ion-Micron-Firmware-106.shtml)
- [AIM-Editor](https://github.com/adamjvr/AIM-Editor)

**Nur als Suchtreffer gesehen, noch zu lesen**

- [Service-Manual Alesis Micron](https://www.polynominal.com/alesis-micron/assets/files/alesis-micron-service-manual.pdf)
- [Praxistipps bei Sound On Sound](https://www.soundonsound.com/techniques/alesis-ion-user-tips)
- [Micron-Archiv mit Firmware und NRPN-Liste](https://zine.r-massive.com/alesis-micron-archive/)
- [Micronux](https://github.com/bergamote/micronux), [ion-editor](https://www.hypersynth.com/ion-editor.html), [sst-filters](https://github.com/surge-synthesizer/sst-filters), [Midiverb-Emulator](https://github.com/thement/midiverb_emulator)

**Nicht erreichbar**

- [Fan-Wiki zu Ion, Micron und Miniak](https://ion-micron-miniak.fandom.com/wiki/Common_FAQ), laut Suchtreffer mit NRPN-Tabelle
