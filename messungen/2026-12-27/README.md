# Messung vom 27.12.2026

Alesis Ion, OS 1.06, 48 kHz / 24 Bit. Die Aufnahme enthält Teil A (Beginn bei −1,99 s) und Teil C (Beginn bei etwa 172,55 s) der ersten Messsequenz. Die Aufnahme selbst liegt nicht im Repository.

| Baustein | Ergebnis am Gerät |
| --- | --- |
| Pegelregler, Velocity, Amp-Hüllkurve | `(16^x − 1) / 15`, Abweichung höchstens 0,05 dB über 11 Punkte (x ab 0,25) |
| Program Level | linear |
| Panorama | linear, −6 dB in der Mitte |
| Hüllkurvenzeiten | `0,5 ms · 60000^(x/255)`: bei x = 150 gemessen 324 ms, berechnet 323 ms |
| Exponentielle Hüllkurve | `1 − e^(−k·t)` mit k = 6 · ln 2 |
| Tri/Saw | Shape verschiebt den Scheitel: ±100 Sägezahn, 0 Dreieck |
| Puls | Breite `50 % ± 37,5 %`, bei ±100 also 12,5 % |
| Sinus mit Shape s | `sin` hoch `1 + 4·s²`, bei ±100 die fünfte Potenz |
| Oszillator-Höhen | fester Abfall: −1 dB bei 8 kHz, −2,8 dB bei 10,5 kHz, −8 dB bei 15,7 kHz |
| Hohe Töne | ab etwa 1,5 kHz zusätzlich dunkler, bei 4,2 kHz fast ein Sinus |
| Höchster Grundton | 4,2 kHz geht, 6,3 kHz wird eine Oktave tiefer gespielt |
| FM linear | Modulationsindex 32 bei 100 % |
| FM exponentiell | 6 Oktaven bei 100 % |
| Soft Sync | Slave startet bei Phase 0, läuft eine Master-Periode vorwärts, eine rückwärts |
| LFO | `0,01 Hz · 100000^(x/1023)`: bei 600 gemessen 8,56 Hz |
| Matrix: Tonhöhe und Filterfrequenz | 10 Oktaven bei 100 % |
| Filter-Hüllkurve | 10 Oktaven bei 100 % |
| Matrix ohne Quelle | der Offset wirkt nicht |
| Unison Detune 100 | 8 Stimmen gleichmäßig von −100 bis +100 Cent |
| Filterfrequenz | `20 Hz · 1000^(x/1023)`, mg-Filter pfeift nach oben hin zu hoch (+7,7 % bei 5 kHz) |

Offen: Die Aufnahme verliert unter 200 Hz Pegel (−3 dB bei 100 Hz, −7 dB bei 33 Hz). Ob das vom Gerät oder vom Aufnahmeweg kommt, ist nicht geklärt und im Klangkern nicht nachgebildet.
