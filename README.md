# Ion

Software-Nachbau des Synthesizers Alesis Ion als Plugin. Das Plugin heißt **Kation**. Es entsteht nur aus öffentlichen Unterlagen und Messungen am Gerät, ohne Code aus der Original-Firmware.

![Oberfläche von Kation](docs/oberflaeche.png)

> **Stand v0.4:** Oszillatoren, Filter, Drive, Hüllkurven, LFO und Effekte sind an einem echten Ion mit OS 1.06 kalibriert. Nur der Phasenschieber im Theta Flanger ist noch angenähert. Messwerte: [27.12.](messungen/2026-12-27/README.md), [28.12.](messungen/2026-12-28/README.md), [Nachmessung](messungen/2026-12-28/Nachmessung.md)

## Was es kann

- 8 Stimmen, je 3 Oszillatoren mit Sync und FM, 2 Filter mit 20 Typen, 3 Hüllkurven, 2 LFOs und Sample & Hold
- Modulationsmatrix mit 12 Verbindungen, Tracking Generator, 6 Drive-Typen, 6 Effekte
- Lädt und speichert Patches im SysEx-Format von Ion und Micron, einzeln oder als Bank
- Audioeingang über den Sidechain

Es fehlen: Arpeggiator, Vocoder, Hall und Delay des Micron.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| [`src`](src) | Klangkern (`Engine.h`) und Patchformat (`IonParams.h`), ohne Abhängigkeiten |
| [`plugin`](plugin) | Plugin und Oberfläche |
| [`messpaket`](messpaket) | Testpatches, MIDI-Sequenzen und Anleitung zum Vermessen des Originals |
| [`messungen`](messungen) | Ergebnisse vom echten Gerät |
| [`tools`](tools) | Offline-Renderer, Erzeugung und Auswertung der Messungen |
| [`installer`](installer) | Installer für Windows (NSIS) und macOS (pkg) |
| [`tests`](tests) | Prüfung von Patchformat und Klangkern |
| [`docs/Recherche.md`](docs/Recherche.md) | Recherche zu Hardware, Klangerzeugung und SysEx |

## Installieren

Unter [Releases](https://github.com/SQNZ-Music/Ion/releases) liegen:

- **Windows:** `Kation-Windows-Setup.exe`. Es lässt sich über die Windows-Einstellungen wieder entfernen.
- **macOS:** `Kation-macOS.pkg` für Intel und Apple Silicon.
- **Linux:** `Kation-Linux.zip`

Die Installer sind nicht digital signiert, deshalb warnen Windows und macOS beim Öffnen. Was dann zu tun ist, steht in [`docs/INSTALLATION.txt`](docs/INSTALLATION.txt).

## Selbst bauen

```sh
git clone --recurse-submodules https://github.com/SQNZ-Music/Ion.git
cd Ion
make test     # Patchformat und Klangkern prüfen
make plugin   # Ergebnis liegt in bin/
```

Unter Linux werden die Entwicklungspakete von OpenGL, X11, Xext, Xrandr und Xcursor gebraucht. GitHub baut bei jeder Änderung alle drei Systeme und prüft die Installer unter Windows und macOS.

Mac-Installer auf dem eigenen Mac bauen (einmalig vorher `xcode-select --install`):

```sh
make plugin-mac
installer/macos.sh "$(cat VERSION)" bin Kation-macOS.pkg
```

Neue Version veröffentlichen: Nummer in `VERSION` ändern, dann unter [Releases](https://github.com/SQNZ-Music/Ion/releases/new) einen passenden Tag wie `0.4.0` anlegen und veröffentlichen. Die Installer werden danach automatisch gebaut und angehängt.

## Messen und kalibrieren

Ein Audioeingang am Ion wird nicht gebraucht. Die Schritte stehen in [`messpaket/ANLEITUNG.txt`](messpaket/ANLEITUNG.txt). Auswerten mit Python, `numpy`, `scipy` und `ffmpeg`:

```sh
python3 tools/auswertung.py messpaket/segmente_B.json aufnahme_B.wav ergebnis_B.json
```

## Nächste Schritte

- [x] Teil A und C aufgenommen: Oszillatoren, Pegel, Hüllkurven, LFO
- [x] Teil B: Filter
- [x] Teil D: Drive und Effekte
- [x] Teil E: Nachmessung (Effekte, Phase Warp, Compressor und Limiter)
- [ ] Eine Bank vom echten Ion einlesen und das Patchformat bestätigen
- [ ] Arpeggiator und Vocoder

## Rechtliches

Alesis und Ion sind Marken ihrer Inhaber. Dieses Projekt steht in keiner Verbindung zu Alesis oder inMusic. Die Firmware des Geräts ist urheberrechtlich geschützt und darf hier nicht eingestellt werden. Verwendete Software steht in [`THIRD_PARTY.md`](THIRD_PARTY.md). Für den eigenen Code ist noch keine Lizenz festgelegt.
