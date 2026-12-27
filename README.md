# Ion

Software-Nachbau des Synthesizers Alesis Ion als Plugin. Das Plugin heißt **Kation**. Es entsteht nur aus öffentlichen Unterlagen und Messungen am Gerät, ohne Code aus der Original-Firmware.

![Oberfläche von Kation](docs/oberflaeche.png)

> **Stand v0.1:** spielbar, aber noch nicht am Original kalibriert. Filterkurven, Regelbereiche und Sättigung sind vorläufige Annahmen. Sie sind im Code mit `CAL` markiert.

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
make plugin MACOS_UNIVERSAL=true
installer/macos.sh "$(cat VERSION)" bin Kation-macOS.pkg
```

Neue Version veröffentlichen: Nummer in `VERSION` ändern, dann unter [Releases](https://github.com/SQNZ-Music/Ion/releases/new) einen passenden Tag wie `0.2.0` anlegen und veröffentlichen. Die Installer werden danach automatisch gebaut und angehängt.

## Messen und kalibrieren

1. [`messpaket/Anleitung.html`](messpaket/Anleitung.html) herunterladen, im Browser öffnen und die drei Teile aufnehmen.
2. Aufnahme als WAV mit 48 kHz auswerten:

```sh
make messpaket
python3 tools/auswertung.py messpaket/segmente_A.json messpaket/pruef_A.wav aufnahme_A.wav ergebnis_A.json
```

Dafür braucht es Python mit `numpy` und `scipy`. Die Werte werden danach mit denen des eigenen Klangkerns verglichen, und die mit `CAL` markierten Stellen angepasst.

## Nächste Schritte

- [ ] Eine Bank vom echten Ion einlesen und das Patchformat bestätigen
- [ ] Teil A, B und C am Ion aufnehmen
- [ ] Oszillatoren, Filter, Hüllkurven und Drive kalibrieren
- [ ] Arpeggiator und Vocoder

## Rechtliches

Alesis und Ion sind Marken ihrer Inhaber. Dieses Projekt steht in keiner Verbindung zu Alesis oder inMusic. Die Firmware des Geräts ist urheberrechtlich geschützt und darf hier nicht eingestellt werden. Verwendete Software steht in [`THIRD_PARTY.md`](THIRD_PARTY.md). Für den eigenen Code ist noch keine Lizenz festgelegt.
