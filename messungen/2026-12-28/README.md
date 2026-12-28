# Messung vom 28.12.2026: Filter, Drive, Effekte

Alesis Ion, OS 1.06, 48 kHz / 24 Bit. Teil B beginnt bei 2,01 s, Teil D bei 350,01 s. Ausgewertet wurde der rechte Kanal, der linke ist etwa 6 dB leiser. Die Aufnahme ist insgesamt sehr leise, unterhalb von etwa −25 dB gegenüber dem Durchlassbereich verschwindet das Signal im Rauschen. Die Aufnahme selbst liegt nicht im Repository.

## Nummern der Filtertypen im Patch

0 Bypass, 1 mg, 2 ob LP, 3 ob BP, 4 ob HP, 5 rp, 6 tb, 7 jp, 8 8-pol, 9 8ve BP, 10 6-pol BP, 11 Phase Warp, 12 Comb 1, 13 Comb 2, 14 bis 16 Formant 1 bis 3, 17 Band Limit, 18 op HP, 19 Comb 3, 20 Comb 4. Bis Version 0.2 waren die Nummern 9 bis 20 in Kation falsch zugeordnet.

## Abweichung Kation zu Ion

Effektivwert in dB über alle Frequenzbänder, die sich vom Rauschen abheben. Rosa Rauschen bei Freq 579 (etwa 1 kHz).

| Filter | Res 0 | Res 50 | Res 90 |
| --- | --- | --- | --- |
| mg 4-pol LP | 0,9 | 0,9 | 1,4 |
| ob 2-pol LP | 0,6 | 0,6 | 0,9 |
| ob 2-pol BP | 1,8 | 1,5 | 1,1 |
| ob 2-pol HP | 0,6 | 2,6 | 0,4 |
| rp 4-pol LP | 1,3 | 1,5 | 5,6 |
| tb 3-pol LP | 1,0 | 1,0 | 1,7 |
| jp 4-pol LP | 0,7 | 0,9 | 1,3 |
| 8-pol LP | 0,8 | 1,7 | 3,7 |
| 8ve Dual BP | 4,7 | 2,5 | 2,9 |
| 6-pol BP | 1,4 | 0,8 | 0,7 |

Comb 1 bis 4: 0,7 bis 2,7 dB. Formanten: 1,6 bis 2,5 dB. op HP: 0,4 bis 2,9 dB. Band Limit: 1,6 bis 6,4 dB. Phase Warp: 7,8 bis 9,0 dB, dieser Typ ist noch nicht nachgebildet.

Eigenschwingung: mg ab Res 91, nicht oberhalb von etwa 5,5 kHz; tb erst bei 100; die übrigen getesteten Typen nie.

## Drive

Grundton in dB, bezogen auf einen Oszillator mit vollem Pegel (131 Hz Sinus). Bei Drive 0 lassen alle Typen das Signal unverändert durch.

| Eingang | −20,6 | −13,9 | −7,8 | −3,5 | 0 |
| --- | --- | --- | --- | --- | --- |
| Compressor 50 | −8,6 | −3,2 | −1,0 | 1,7 | 4,1 |
| Compressor 100 | −3,9 | −1,2 | 0,7 | 3,1 | 5,3 |
| Limiter 50 | −10,5 | −8,4 | −4,7 | −1,5 | 1,4 |
| Limiter 100 | −9,9 | −7,5 | −4,0 | −1,0 | 1,7 |
| Tube Overdrive 50 | −13,8 | −7,1 | −1,2 | 3,0 | 6,3 |
| Tube Overdrive 100 | 1,2 | 4,2 | 5,6 | 6,6 | 8,1 |
| Distortion 50 | −28,7 | −20,4 | −12,2 | −6,0 | −0,9 |
| Distortion 100 | 4,7 | 3,5 | 0,7 | −4,9 | −20,5 |
| Tube Amp 50 | −14,0 | −7,2 | −1,2 | 3,1 | 6,6 |
| Tube Amp 100 | 0,1 | 1,6 | 3,8 | 6,1 | 8,5 |
| Fuzz 50 | −13,9 | −7,1 | −1,0 | 3,3 | 6,7 |
| Fuzz 100 | 1,8 | 3,1 | 4,9 | 6,9 | 9,0 |

Kation trifft Tube Overdrive und Tube Amp auf etwa 0,6 dB, Compressor auf 0,5 dB, Limiter auf 1,7 dB, Distortion und Fuzz auf bis zu 3,5 dB.

## Effekte

Jeweils bei nur einer Einstellung gemessen (A, B, D = 50, C = 60). Der Verlauf über den ganzen Reglerweg ist daraus geschätzt.

| Effekt | Ergebnis |
| --- | --- |
| Super Phaser, String Phaser | 8 Kerben, also 16 Allpass-Stufen, Hub etwa ±0,4 Oktaven |
| Theta Flanger | Verzögerung wandert zwischen etwa 3,5 und 5,8 ms |
| Thru Zero Flanger | feste Verzögerung 5,0 ms, wird vom bewegten Signal abgezogen |
| Chorus | Verzögerung 6,9 bis 7,3 ms |
| Slap Back | A in Millisekunden: 50,1 ms bei 50, Signal invertiert |

## Offen

- mg, rp und jp liegen im Drive-Test (Teil D) 8 bis 11 dB unter dem Wert, den Teil B für dieselben Filter ergibt. Ursache unbekannt, Kation folgt Teil B.
- Der Kontrollpatch „Leiter Bypass" und der Startton fehlen in Teil D.
- Phase Warp; Attack und Release von Compressor und Limiter; Reglerverläufe der Effekte.
- Der Bassverlust unter 200 Hz aus der Messung vom 27.12. tritt hier bei 131 Hz nicht auf und kam deshalb wahrscheinlich vom Aufnahmeweg.
