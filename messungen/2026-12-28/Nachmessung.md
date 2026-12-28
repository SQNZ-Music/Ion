# Nachmessung vom 28.12.2026: Teil E

Alesis Ion, OS 1.06, 48 kHz / 24 Bit, ausgewertet am rechten Kanal. Start- und Endton sind auf 0,1 dB gleich laut. Der linke Kanal ist durchgehend 3 dB leiser.

## Phase Warp

`0,375 · (x + P)`, dabei ist P die Kette aus 8 gleichen Allpässen erster Ordnung mit Rückkopplung `s = 0,6 + 0,3 · Res`, ein Sample verzögert. Der Allpass-Koeffizient bei 48 kHz ist `−0,875 + 0,00095 · Freq` (Rohwert 0 bis 1023), höchstens 0. Abweichung über 13 Einstellungen: 0,8 bis 1,0 dB, vorher 8 bis 9 dB.

## Filter mg, rp, jp

- Der Grundton bei 131 Hz passt bei allen vier geprüften Filtern (mg, rp, jp, ob LP) auf 2 dB oder besser.
- Der rp-Filter erzeugt als einziger starke geradzahlige Obertöne: bei Res 60 liegt der zweite Oberton 9,5 dB unter dem Grundton. Kation bildet das mit einer gleichrichtenden Eingangsstufe und unsymmetrischer Begrenzung nach. Bei Res 60 passt der zweite Oberton auf etwa 1 dB, der dritte fehlt noch um etwa 8 dB. Bei Res 0 sind die Obertöne 9 bis 20 dB zu leise.

## Compressor und Limiter

Pegelsprung um 20 dB. Zeitkonstante des Pegelmessers: Compressor etwa 35 ms für beide Richtungen, Limiter 3 ms Attack und 7 ms Release (quadratischer Mittelwert). Bei leisen Signalen liegen Teil D und Teil E um 1 bis 3 dB auseinander, Kation nimmt den Mittelwert.

## Effekte

| Effekt | Ergebnis |
| --- | --- |
| Super Phaser | 4 bis 64 gleiche Allpässe, Koeffizient `−0,054 − 0,868 · B`, Rückkopplung um das gemischte Signal |
| String Phaser | 16 Allpässe, gleicher Koeffizient, auch bei A = 0 etwas Rückkopplung |
| Phaser-LFO | bewegt den Koeffizienten linear um ±0,21 bei D = 100 |
| Thru Zero | `Original + bewegter Abgriff − fester Abgriff`, fest 5,0 ms, bewegt 0 bis 9,9 ms über B |
| Theta Flanger | Abgriff 0 bis 9,2 ms über B, dahinter ein Phasenschieber, der noch angenähert ist |
| Chorus | drei Abgriffe bei 0,90 / 1,00 / 1,05 mal 4,6 bis 9,2 ms, der LFO verlängert nur |
| Slap Back | A in Millisekunden (geprüft 20 und 50), Echo invertiert, Rückkopplung = B |
| LFO-Tempo | C = 40: 0,064 Hz, 75: 0,365 Hz, 90: 0,80 Hz |

Abweichung im Frequenzgang bei stehendem LFO: Thru Zero 0,8 bis 1,5 dB, Chorus 1,3 bis 2,1 dB, String Phaser 1,6 bis 3,5 dB, Super Phaser 1,6 bis 4,4 dB (vor allem in der Tiefe der Kerben), Theta Flanger 1,9 bis 4,1 dB.

## Offen

- Phasenschieber im Theta Flanger, Obertöne des rp-Filters bei wenig Resonanz.
- LFO-Hub von Theta Flanger und Thru Zero bei D = 100 (aus der Messung bei D = 50 hochgerechnet).
- Slap Back mit A = 1 und A = 80: der kurze Klick kam nach dem Patchwechsel nicht rechtzeitig.
