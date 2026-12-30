# KOF98Access – Accessibility mod for The King of Fighters '98 Ultimate Match Final Edition

English first · [Deutsch weiter unten](#deutsch)

**KOF98Access** makes the Steam version of **The King of Fighters '98 Ultimate Match Final Edition** playable for blind and visually impaired players. Menus, mode, fighter and order selection are spoken, and stereo tones tell you where your opponent is and what happens in the fight.

> **Preview version 0.2.0.** Menus, selection and arcade fights were tested in the game with version 0.1.1. The functions new in 0.2.0 have only been checked in a simulation so far, not yet on a real Windows PC. Reports are welcome under [Issues](https://github.com/grybyx/KOF98Access/issues).

**[Download and release notes](https://github.com/grybyx/KOF98Access/releases)** · [Installation](#installation) · [Known limitations](#known-limitations)

## About the game

[**The King of Fighters '98 Ultimate Match Final Edition** on Steam](https://store.steampowered.com/app/222420/) – by SNK and Code Mystics, on Steam since December 2014.

The final edition of the 2008 remake of SNK's 1998 "dream match". Teams of three fighters face each other one after another, and the winner stays in. 64 fighters and three power systems: Advanced (power stocks), Extra (charge the gauge yourself) and Ultimate (mix both). The Steam version adds rollback online play with lobbies, practice, challenges and the original 1998 arcade game as Neo Geo mode.

## Features

- **Talking menus:** main menu, Help & Options, settings, battle settings, controls, pause and practice menu, with position, values and messages.
- **Selection:** Advanced, Extra or Ultimate (with Dash, Evasion and Gauge), the fighter under the cursor, chosen fighters and the order of your team, with the **real button names** from the game's own controls.
- **Controls announcement** before your first mode select: the game waits while the mod tells you which button does what.
- **Neo Geo mode:** menu, character select, order select, options and screen texts of the original arcade game.
- **Opponent tone:** a repeating tone from the opponent's side. Faster means closer, lower means less health, clearly higher means jumping.
- **More tones:** fight start, side switch, low health, weak opponent, power stock, round won or lost. Every tone group has its own switch and volume.
- **Fight announcements:** who fights whom, the next fighter, who was defeated, perfect, double K.O., draw, continue and game over. Fight status on F5 or L3.
- **On Demand Scene Description** (optional, off by default): an AI on your own PC describes the picture.
- **Own speech output:** SAPI voices, on request OneCore voices or your screen reader. No screen reader is needed.

The mod speaks the language of the game (English, Japanese or Portuguese texts are read with a matching voice). The game has no German, so the mod speaks English; you can set German in the mod menu.

## Installation

1. Download `KOF98Access_0.2.0.zip` from the [releases page](https://github.com/grybyx/KOF98Access/releases).
2. In Steam, right-click the game, choose "Manage", then "Browse local files". `KingOfFighters98UM_x64.exe` is in that folder.
3. Unpack the contents of the ZIP into that folder and confirm replacing `XInput1_4.dll`.
4. Start the game through Steam, choose "Launch (64-bit)" if Steam asks. Before the game a small window with the spoken mod menu appears. "Save" starts the game.

**Uninstall:** delete the folder `KOF98Access`, `KOF98Access_README.txt` and `KOF98Access_Daten_sammeln.bat`, then let Steam "Verify integrity of game files" to restore the original `XInput1_4.dll`.

**Requirements:** Windows 10 or 11 (64-bit), the Steam version of the game, a SAPI voice (comes with Windows). Recommended: an Xbox-compatible controller.

## Most important keys

| Key | Controller | Action |
|---|---|---|
| F11 | View + R3 | mod menu |
| F5 | L3 | fight status |
| F9 | R3 | repeat |
| F2 | | read the screen |
| F3 | | repeat the selection |
| Shift+F4 | | mod keys and controls of the game |
| Shift+F11 | LB + RB + L3 + R3 | describe the scene, if turned on |
| Control | | stop speech |
| Alt+F4 | | end the game |

All keys, tones and menu entries are in `KOF98Access_README.txt` in the ZIP. In the mod menu, F1 or Y explains every entry.

## On Demand Scene Description

Turn it on at the main level of the mod menu and choose a model: LFM3 (1.25 GB, faster, recognition errors are quite possible) or Qwen (3.3 GB, more accurate, but slower depending on your PC). It is downloaded only after you confirm and accept the license. No picture is sent to the internet. The AI can be wrong. All mods by Grybyx share one copy in `%LOCALAPPDATA%\Grybyx\SceneAI`. The tested models are listed at [grybyx/SceneAI](https://github.com/grybyx/SceneAI).

## Known limitations

- Preview version: controls announcement, real button names, scene description, Alt+F4 and the new menu are not yet confirmed on a real PC.
- **Win quotes and story texts of the Ultimate Match screens are drawn as pictures and are not read.** The scene description can describe them. In Neo Geo mode the texts are read, Japanese ones are not.
- Not tested yet: the whole arcade run to the ending, time over, versus fights, a real double K.O., challenges.
- Only the 64-bit version (`KingOfFighters98UM_x64.exe`) of the current Steam release is supported. A game update can break functions. Steam's file check replaces the mod's `XInput1_4.dll`; unpack the mod again afterwards.
- The mod does not play for you: there are no assists such as invulnerability.

### Online play

- Mod menu, controls announcement and scene description pause the game and are therefore locked once the online menus were opened.
- Online fights with the mod have not been tested. Lobbies may be read only in part.
- The mod changes no game values and no inputs. It does announce your opponent's position and health, so tell your opponent if you agree on rules. SNK does not support mods; play online at your own risk.

## Building from source

`build.sh` needs MinGW-w64 (x86_64), Go and Mono (`mono-devel`). `package.sh <version>` builds the ZIP and needs [Prism](https://github.com/ethindp/prism) 0.18.4 (Windows x64) in the folder given by `PRISM`. No game files are part of this repository.

## License and thanks

[GPL-3.0](LICENSE). The scene description helper in `src/Scene` is a separate program under [AGPL-3.0](src/Scene/LICENSE), taken from [SFRLD-Access](https://github.com/grybyx/SFRLD-Access). See [third-party notices](THIRD_PARTY_NOTICES.md). The Neo Geo memory layout was checked against fbneo-training-mode.

This is a fan project, not affiliated with SNK or Code Mystics. You need your own copy of the game.

[More accessibility mods by Grybyx](https://github.com/grybyx/) · [Donation](https://buymeacoffee.com/blindretrogamer/)

---

# Deutsch

**KOF98Access** macht die Steam-Fassung von **The King of Fighters '98 Ultimate Match Final Edition** für blinde und sehbehinderte Spieler spielbar. Menüs, Modus, Kämpfer und Reihenfolge werden gesprochen, und Stereotöne sagen dir, wo dein Gegner steht und was im Kampf passiert.

> **Vorabversion 0.2.0.** Menüs, Auswahl und Arcade-Kämpfe wurden mit Version 0.1.1 im Spiel getestet. Die in 0.2.0 neuen Funktionen sind bisher nur in einer Simulation geprüft, noch nicht auf einem echten Windows-PC. Rückmeldungen gern unter [Issues](https://github.com/grybyx/KOF98Access/issues).

**[Download und Versionshinweise](https://github.com/grybyx/KOF98Access/releases)** · [Installation](#installation-1) · [Bekannte Einschränkungen](#bekannte-einschränkungen)

## Über das Spiel

[**The King of Fighters '98 Ultimate Match Final Edition** auf Steam](https://store.steampowered.com/app/222420/) – von SNK und Code Mystics, auf Steam seit Dezember 2014.

Die letzte Fassung des Remakes von 2008 zu SNKs „Dream Match“ von 1998. Teams aus drei Kämpfern treten nacheinander gegeneinander an, der Sieger bleibt im Ring. 64 Kämpfer und drei Power-Systeme: Advanced (Power-Vorrat), Extra (Leiste selbst aufladen) und Ultimate (beides gemischt). Die Steam-Fassung bringt Online-Kämpfe mit Rollback und Lobbys, Training, Challenges und das Original-Arcade-Spiel von 1998 als Neo-Geo-Modus.

## Funktionen

- **Sprechende Menüs:** Hauptmenü, Help & Options, Einstellungen, Kampfeinstellungen, Steuerung, Pause- und Trainingsmenü, mit Position, Werten und Meldungen.
- **Auswahl:** Advanced, Extra oder Ultimate (mit Dash, Evasion und Gauge), der Kämpfer unter dem Cursor, gewählte Kämpfer und die Reihenfolge deines Teams, mit den **echten Tastennamen** aus der Steuerung des Spiels.
- **Steuerungsansage** vor deiner ersten Moduswahl: Das Spiel wartet, während der Mod sagt, welche Taste was auslöst.
- **Neo-Geo-Modus:** Menü, Kämpferwahl, Reihenfolge, Optionen und Bildschirmtexte des Original-Arcade-Spiels.
- **Peilton:** ein wiederholter Ton von der Seite des Gegners. Schneller heißt näher, tiefer heißt weniger Energie, deutlich höher heißt, er springt.
- **Weitere Töne:** Kampfbeginn, Seitenwechsel, wenig Energie, Gegner geschwächt, Power-Vorrat, Runde gewonnen oder verloren. Jede Tongruppe hat eigenen Schalter und eigene Lautstärke.
- **Kampfansagen:** wer gegen wen kämpft, der nächste Kämpfer, wer besiegt ist, Perfect, Doppel-K.o., Unentschieden, Weiter und Game over. Kampfstatus mit F5 oder L3.
- **Szenenbeschreibung auf Abruf** (freiwillig, ab Werk aus): eine KI auf deinem eigenen PC beschreibt das Bild.
- **Eigene Sprachausgabe:** SAPI-Stimmen, auf Wunsch OneCore-Stimmen oder dein Screenreader. Ein Screenreader ist nicht nötig.

Der Mod spricht die Sprache des Spiels (englische, japanische oder portugiesische Texte mit passender Stimme). Das Spiel gibt es nicht auf Deutsch, der Mod spricht dann Englisch; Deutsch lässt sich im Mod-Menü einstellen.

## Installation

1. `KOF98Access_0.2.0.zip` von der [Release-Seite](https://github.com/grybyx/KOF98Access/releases) laden.
2. In Steam mit rechts auf das Spiel, „Verwalten“, dann „Lokale Dateien durchsuchen“. In diesem Ordner liegt `KingOfFighters98UM_x64.exe`.
3. Den Inhalt der ZIP in diesen Ordner entpacken und das Ersetzen von `XInput1_4.dll` bestätigen.
4. Das Spiel über Steam starten, bei Nachfrage „Spielen (64-Bit)“ wählen. Vor dem Spiel erscheint ein kleines Fenster mit dem gesprochenen Mod-Menü. „Speichern“ startet das Spiel.

**Deinstallieren:** den Ordner `KOF98Access`, `KOF98Access_README.txt` und `KOF98Access_Daten_sammeln.bat` löschen, dann in Steam „Spieldateien auf Fehler überprüfen“, damit die originale `XInput1_4.dll` zurückkommt.

**Voraussetzungen:** Windows 10 oder 11 (64 Bit), die Steam-Fassung des Spiels, eine SAPI-Stimme (gehört zu Windows). Empfohlen: ein Xbox-kompatibler Controller.

## Wichtigste Tasten

| Taste | Controller | Aktion |
|---|---|---|
| F11 | Ansicht + R3 | Mod-Menü |
| F5 | L3 | Kampfstatus |
| F9 | R3 | wiederholen |
| F2 | | Bildschirm vorlesen |
| F3 | | Auswahl wiederholen |
| Umschalt+F4 | | Tasten des Mods und Steuerung des Spiels |
| Umschalt+F11 | LB + RB + L3 + R3 | Szene beschreiben, wenn eingeschaltet |
| Strg | | Sprache stoppen |
| Alt+F4 | | Spiel beenden |

Alle Tasten, Töne und Menüeinträge stehen in `KOF98Access_README.txt` in der ZIP. Im Mod-Menü erklärt F1 oder Y jeden Eintrag.

## Szenenbeschreibung auf Abruf

Auf der Hauptebene des Mod-Menüs einschalten und ein Modell wählen: LFM3 (1,25 GB, schneller, Erkennungsfehler sind durchaus möglich) oder Qwen (3,3 GB, genauer, je nach Rechner aber langsamer). Geladen wird erst nach deiner Bestätigung und der Annahme der Lizenz. Es geht kein Bild ins Internet. Die KI kann sich irren. Alle Mods by Grybyx teilen sich eine Kopie in `%LOCALAPPDATA%\Grybyx\SceneAI`. Die geprüften Modelle stehen unter [grybyx/SceneAI](https://github.com/grybyx/SceneAI).

## Bekannte Einschränkungen

- Vorabversion: Steuerungsansage, echte Tastennamen, Szenenbeschreibung, Alt+F4 und das neue Menü sind auf einem echten PC noch nicht bestätigt.
- **Siegersprüche und Story-Texte der Ultimate-Match-Bildschirme sind Bilder und werden nicht gelesen.** Die Szenenbeschreibung kann sie beschreiben. Im Neo-Geo-Modus werden die Texte gelesen, japanische nicht.
- Noch nicht getestet: der ganze Arcade-Durchgang bis zum Abspann, Time over, Versus-Kämpfe, ein echter Doppel-K.o., Challenges.
- Nur die 64-Bit-Fassung (`KingOfFighters98UM_x64.exe`) der aktuellen Steam-Version. Ein Spiel-Update kann Funktionen stören. Die Dateiprüfung von Steam ersetzt die `XInput1_4.dll` des Mods; danach den Mod einfach neu entpacken.
- Der Mod spielt nicht für dich: Es gibt keine Hilfen wie Unverwundbarkeit.

### Online spielen

- Mod-Menü, Steuerungsansage und Szenenbeschreibung halten das Spiel an und sind deshalb gesperrt, sobald die Online-Menüs geöffnet waren.
- Online-Kämpfe mit dem Mod sind nicht getestet. Lobbys werden womöglich nur teilweise gelesen.
- Der Mod ändert keine Spielwerte und keine Eingaben. Er sagt aber Position und Energie des Gegners an; sprich das mit deinem Gegner ab, wenn ihr Regeln vereinbart. SNK unterstützt keine Mods; online spielen auf eigene Gefahr.

## Aus dem Quellcode bauen

`build.sh` braucht MinGW-w64 (x86_64), Go und Mono (`mono-devel`). `package.sh <Version>` baut die ZIP und braucht [Prism](https://github.com/ethindp/prism) 0.18.4 (Windows x64) im Ordner aus `PRISM`. Dateien des Spiels sind nicht Teil dieses Repositorys.

## Lizenz und Dank

[GPL-3.0](LICENSE). Das Hilfsprogramm der Szenenbeschreibung in `src/Scene` ist ein eigenes Programm unter [AGPL-3.0](src/Scene/LICENSE), übernommen aus [SFRLD-Access](https://github.com/grybyx/SFRLD-Access). Siehe [Hinweise zu Drittanbietern](THIRD_PARTY_NOTICES.md). Die Speicherbelegung des Neo-Geo-Spiels wurde mit fbneo-training-mode abgeglichen.

Ein Fanprojekt, nicht verbunden mit SNK oder Code Mystics. Du brauchst eine eigene Kopie des Spiels.

[Weitere Zugänglichkeits-Mods by Grybyx](https://github.com/grybyx/) · [Spenden](https://buymeacoffee.com/blindretrogamer/)
