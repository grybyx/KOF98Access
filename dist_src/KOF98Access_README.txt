KOF98Access 0.2.0 – Accessibility mod for The King of Fighters '98 Ultimate Match Final Edition
==============================================================================================

English first, German below. / Deutsch weiter unten.

This is a preview version. / Dies ist eine Vorabversion.

Game on Steam: https://store.steampowered.com/app/222420/


New in version 0.2.0
--------------------
- Real button names: order select and mode select name the buttons that are set in the game's own controls (keyboard or controller), not the default layout any more.
- Controls announcement: before your first mode select the game pauses and the mod tells you which button does what, following the game's current button setup. Any button continues, R3 or F9 repeats. Can be set to "off", "first time" or "every start" under Controller; available any time on the main level of the mod menu and with Shift+F4.
- On Demand Scene Description: Shift+F11, or LB, RB and both sticks together. The game pauses and an AI on your PC describes the picture. See below.
- Alt+F4 now always ends the game, also inside the mod menu and during announcements.
- Mod menu: the list wraps around at the top and bottom. Every tone group in the fight has its own volume (0 to 200 percent).
- Neo Geo mode texts can be turned off under Reading.
- Double K.O. is announced (the fight screen was lost when both fighters had no health).
- New installations start with verbose logging off.

Earlier versions: 0.1.2 Neo Geo mode select, order and options, calmer side switch bells. 0.1.1 fight start, K.O., power stock, continue and game over. 0.1.0 first test version.


What the mod does
-----------------
- Mod menu with all switches, shown before the game on first start (and once again after an update with new entries).
- Mod language follows the game language. The game offers English, Japanese and Portuguese, so the mod speaks English there. German can be selected in the mod menu. Game texts are read with a voice of the game language.
- Game menus: page title, selected item with position ("Arcade Play, 1 of 16"), values and their changes, prompts and messages. Main menu, Help & Options, Settings, Battle Setting, Controls, pause menu, practice menu.
- Mode select (Advanced, Extra, Ultimate with Dash, Evasion and Gauge), character select (name under the cursor, chosen fighters; F3 gives row, column and team), order select (which button belongs to which fighter, the opponents, each assignment, the final order).
- Before the fight: "You: Kyo Kusanagi. Opponent: Shermie." and the new opponent for every new fighter.
- Neo Geo mode (the original '98 version inside the game): menu, character select, order select, options and texts on screen.
- In the fight: fight start tone, opponent tone, side switch bells, low health warning, "opponent weak", power stock, round won or lost, perfect, double K.O., draw, continue and game over. F5 or L3: health, power, direction and distance.


Installation
------------
1. Open the game folder: in Steam right-click The King of Fighters '98 Ultimate Match Final Edition, Manage, Browse local files. KingOfFighters98UM_x64.exe is located there.
2. Unpack the content of this ZIP file into that folder and confirm replacing the file. Afterwards you find there:
   - XInput1_4.dll (next to KingOfFighters98UM_x64.exe; replaces the game's file of the same name)
   - the folder KOF98Access
   - this manual and KOF98Access_Daten_sammeln.bat (collect data)
   When updating from 0.1.x you can delete the old file KOF98Access_LIESMICH.txt; the German manual is now in this file.
3. Start the game through Steam as usual. If Steam asks how to launch, choose "Launch (64-bit)". The 32-bit version starts without the mod.

On first start, a small setup window with the spoken mod menu appears before the game. The game starts only after "Save" (or F11 or Start).

Uninstall: delete the folder KOF98Access and in Steam choose Properties, Installed Files, "Verify integrity of game files". Steam then restores the original XInput1_4.dll.
Note: this check also replaces the mod's XInput1_4.dll after a Steam update. Simply unpack the mod again afterwards.


Keys in game
------------
Ctrl (alone)        Stop speech
F10                 Stop speech
F9                  Repeat last announcement
F2                  Read the screen (in the fight: fight status)
F3                  Repeat last selection (character select: fighter, row, column, team)
F4                  Game key bar (Shift+F4: mod keys and the controls)
F5                  Fight status: health, power stock, power gauge, direction, distance
F7 / Shift+F7       Speech rate faster / slower
F11                 Open mod menu (the game pauses while it is open; locked online)
Shift+F11           On Demand Scene Description (when turned on)
F12                 Write a marker into the log (when something seems wrong)
Ctrl+F12            Marker with all values (for development, writes a large file)
Alt+F4              End the game

Controller (changeable in the mod menu)
View and R3 together        Open mod menu
L3 (press left stick)       Fight status
R3 (press right stick)      Repeat last announcement
LB, RB, L3 and R3 together  On Demand Scene Description (when turned on)
PlayStation names: View = Share/Create, LB/RB = L1/R1, L3/R3 = press sticks.

Game keyboard (default, player 1): arrow keys move, Space = Start, Backspace = Select, Enter confirms in menus. 7 = light punch (A), 8 = strong punch (C), 9 = light kick (B), 0 = strong kick (D). The mod reads your own setup from the game, so after remapping it names the new keys.
Note: the E key is Start for player 2. Pressing it brings player 2 into the fight ("Here comes a new challenger").


Mod menu
--------
Keyboard: arrow up/down selects, arrow left/right changes, Enter or Space toggles or opens, F1 explains the entry, Backspace goes back, F11 saves and closes.
Controller: d-pad or left stick selects and changes, A toggles, Y explains, B goes back, Start saves and closes.
Main level: Language and voice, Reading, Fight, Tones and volume, Controller, Advanced, Announce the controls, On Demand Scene Description, Set up scene description, Donation, Accessibility Mods by Grybyx, Save, Discard.


Tones
-----
Fight start         two rising tones: you can fight
Opponent tone       short tone from the opponent's direction; faster = closer, lower = less health, clearly higher = jumping
Side switch         three bright bell tones from the opponent's new side
Low health          two low hard tones
Opponent weak       falling tone from the opponent's side
Power stock         bright two-tone: your power stock has risen
Round won / lost    three rising / three falling tones
All tones can be played with explanations in the mod menu: Tones and volume, Play all tones.


Speech output
-------------
Under Language and voice: SAPI voices (default), Windows OneCore voices, or Screen reader (NVDA, JAWS or another running screen reader, braille too). OneCore and screen reader use the Prism library.
For Japanese or Portuguese game texts, a voice of that language is used if one is installed, otherwise the English one.


On Demand Scene Description
---------------------------
Turn it on at the main level of the mod menu. Choose a model (LFM3, 1.25 GB, faster, recognition errors are quite possible; or Qwen, 3.3 GB, more accurate, but slower depending on your PC), confirm the download and accept the license. Then in the game: Shift+F11, or LB, RB and both sticks pressed together. The game pauses, the description is spoken, any key continues. F9 or R3 repeats.
No picture is sent to the internet. The AI can be wrong. The picture is taken from the game window; if the description only says the picture is black or one color, switch the game to windowed or borderless mode. All mods by Grybyx share one copy in %LOCALAPPDATA%\Grybyx\SceneAI; uninstalling this mod leaves it in place. Needs 64-bit Windows and about 2.6 GB (LFM3) or 6 GB (Qwen) of free memory. Locked online.


Known limitations
-----------------
- Preview version. Checked: menus, mode select, character select, order select, arcade fights, continue screen, practice, Neo Geo menus.
- Not checked yet: the whole arcade run to the ending, time over, versus fights, a real double K.O., online fights. Please press F12 when something is wrong.
- The Ultimate Match screens draw win quotes and story texts as pictures. The mod cannot read them; the On Demand Scene Description can describe them. In Neo Geo mode the texts are read, but not Japanese ones.
- 64-bit version of the game only.
- Main menu: the first two rows have three columns (Arcade Play, Team 2P VS, Team CPU VS and Single Play, Single 2P VS, Single CPU VS). Left and right switch the column; to the right of the lower items are Online, Leaderboards, Achievements, Help & Options and Language.
- Neo Geo mode: up and down select, right and left change values. In order select, up and down rotate your fighters, confirm puts the front one on the next place.
- No game setting needs to be changed for the mod.


Online play
-----------
- The game has no anti-cheat system. The mod changes no game data, no fight values and no inputs sent to other players; it only reads values and plays sounds.
- The mod menu, the controls announcement and the scene description pause the game. As soon as the online menus were opened they are locked until you are back in the main menu. All other keys work online.
- Online fights with the mod are not tested. Playing online is at your own risk: SNK does not support mods.


Sending test data
-----------------
First turn on "Verbose logging" under Advanced in the mod menu. After the test, double-click KOF98Access_Daten_sammeln.bat in the game folder. It puts a ZIP file with date and time on your desktop. Please send it together with a short note on what was wrong (best with the time).
The mod's files are in the folder KOF98Access (settings KOF98Access.ini, log KOF98Access.log, subfolder Protokolle). If the game folder is read-only, they are in %LOCALAPPDATA%\KOF98Access.


About the game
--------------
The King of Fighters '98 Ultimate Match Final Edition (SNK and Code Mystics, Steam release December 2014) is the final edition of the 2008 remake of the 1998 "dream match" fighting game. Teams of three fight one after another; 64 fighters, Advanced, Extra and Ultimate mode with different power systems. The Steam version adds rollback online play with lobbies, practice, challenges and the original arcade game as Neo Geo mode.


Links and license
-----------------
Donation: https://buymeacoffee.com/blindretrogamer/
Accessibility Mods by Grybyx: https://github.com/grybyx/
Source code: https://github.com/grybyx/KOF98Access
KOF98Access is licensed under the GNU General Public License v3.0 (KOF98Access\LICENSE.txt). Copyright (c) 2026 Christian Ohrens (Grybyx). Third-party licenses: KOF98Access\THIRD_PARTY_NOTICES.txt and KOF98Access\licenses.
The King of Fighters '98 Ultimate Match belongs to SNK. The mod changes no game files except replacing XInput1_4.dll.


=====================================================================================
DEUTSCH
=====================================================================================

KOF98Access 0.2.0 – Zugänglichkeits-Mod für The King of Fighters '98 Ultimate Match Final Edition

Spiel auf Steam: https://store.steampowered.com/app/222420/


Neu in Version 0.2.0
--------------------
- Echte Tastennamen: Reihenfolge und Moduswahl nennen die Tasten, die in der Steuerung des Spiels eingestellt sind (Tastatur oder Controller), nicht mehr die Standardbelegung.
- Steuerungsansage: Vor der ersten Moduswahl hält das Spiel an, und der Mod sagt, welche Taste was auslöst, nach der aktuellen Belegung des Spiels. Eine beliebige Taste setzt fort, R3 oder F9 wiederholt. Unter Controller auf „aus“, „beim ersten Mal“ oder „bei jedem Start“ einstellbar; jederzeit auf der Hauptebene des Mod-Menüs und mit Umschalt+F4.
- Szenenbeschreibung auf Abruf: Umschalt+F11, oder LB, RB und beide Sticks zusammen. Das Spiel hält an, und eine KI auf deinem PC beschreibt das Bild. Siehe unten.
- Alt+F4 beendet das Spiel jetzt immer, auch im Mod-Menü und während Ansagen.
- Mod-Menü: Die Liste läuft oben und unten im Kreis. Jede Tongruppe im Kampf hat ihre eigene Lautstärke (0 bis 200 Prozent).
- Texte im Neo-Geo-Modus lassen sich unter Vorlesen abschalten.
- Doppel-K.o. wird angesagt (der Kampfbildschirm ging verloren, wenn beide keine Energie mehr hatten).
- Neue Installationen starten mit ausgeschaltetem ausführlichem Protokoll.

Frühere Versionen: 0.1.2 Neo-Geo-Moduswahl, Reihenfolge und Optionen, ruhigere Seitenwechsel-Glocken. 0.1.1 Kampfbeginn, K.o., Power-Vorrat, Weiter und Game over. 0.1.0 erste Testversion.


Was der Mod macht
-----------------
- Mod-Menü mit allen Schaltern, beim ersten Start vor dem Spiel (und nach einem Update mit neuen Einträgen noch einmal).
- Die Mod-Sprache folgt der Spielsprache. Das Spiel gibt es auf Englisch, Japanisch und Portugiesisch, der Mod spricht dann Englisch. Deutsch lässt sich im Mod-Menü einstellen. Spieltexte werden mit einer Stimme der Spielsprache gelesen.
- Menüs des Spiels: Seitentitel, gewählter Punkt mit Position („Arcade Play, 1 von 16“), Werte und ihre Änderungen, Rückfragen und Meldungen. Hauptmenü, Help & Options, Settings, Battle Setting, Controls, Pausemenü, Trainingsmenü.
- Moduswahl (Advanced, Extra, Ultimate mit Dash, Evasion und Gauge), Kämpferwahl (Name unter dem Cursor, gewählte Kämpfer; F3 nennt Zeile, Spalte und Team), Reihenfolge (welche Taste zu welchem Kämpfer gehört, die Gegner, jede Zuordnung, die fertige Reihenfolge).
- Vor dem Kampf: „Du: Kyo Kusanagi. Gegner: Shermie.“ und bei jedem neuen Kämpfer der neue Gegner.
- Neo-Geo-Modus (die Original-Version von '98 im Spiel): Menü, Kämpferwahl, Reihenfolge, Optionen und Texte auf dem Bildschirm.
- Im Kampf: Ton bei Kampfbeginn, Peilton, Seitenwechsel-Glocken, Warnung bei wenig Energie, „Gegner geschwächt“, Power-Vorrat, Runde gewonnen oder verloren, Perfect, Doppel-K.o., Unentschieden, Weiter und Game over. F5 oder L3: Energie, Power, Richtung und Abstand.


Installation
------------
1. Spielordner öffnen: In Steam mit rechts auf The King of Fighters '98 Ultimate Match Final Edition, Verwalten, Lokale Dateien durchsuchen. Dort liegt KingOfFighters98UM_x64.exe.
2. Den Inhalt dieser ZIP-Datei in diesen Ordner entpacken und das Ersetzen bestätigen. Danach liegen dort:
   - XInput1_4.dll (neben KingOfFighters98UM_x64.exe; ersetzt die gleichnamige Datei des Spiels)
   - der Ordner KOF98Access
   - diese Anleitung und KOF98Access_Daten_sammeln.bat (Daten sammeln)
   Beim Update von 0.1.x kannst du die alte Datei KOF98Access_LIESMICH.txt löschen; die deutsche Anleitung steht jetzt in dieser Datei.
3. Das Spiel wie gewohnt über Steam starten. Fragt Steam nach der Startart, „Spielen (64-Bit)“ wählen. Die 32-Bit-Version startet ohne Mod.

Beim ersten Start erscheint vor dem Spiel ein kleines Einrichtungsfenster mit dem gesprochenen Mod-Menü. Das Spiel beginnt erst nach „Speichern“ (oder F11 oder Start).

Deinstallieren: Den Ordner KOF98Access löschen und in Steam unter Eigenschaften, Installierte Dateien „Spieldateien auf Fehler überprüfen“ wählen. Steam stellt dann die originale XInput1_4.dll wieder her.
Hinweis: Diese Prüfung ersetzt nach einem Steam-Update auch die XInput1_4.dll des Mods. Den Mod danach einfach noch einmal entpacken.


Tasten im Spiel
---------------
Strg (allein)       Sprache stoppen
F10                 Sprache stoppen
F9                  Letzte Ansage wiederholen
F2                  Bildschirm vorlesen (im Kampf: Kampfstatus)
F3                  Letzte Auswahl wiederholen (Kämpferwahl: Kämpfer, Zeile, Spalte, Team)
F4                  Tastenleiste des Spiels (Umschalt+F4: Tasten des Mods und die Steuerung)
F5                  Kampfstatus: Energie, Power-Vorrat, Power-Leiste, Richtung, Abstand
F7 / Umschalt+F7    Sprechtempo schneller / langsamer
F11                 Mod-Menü öffnen (das Spiel hält solange an; online gesperrt)
Umschalt+F11        Szenenbeschreibung auf Abruf (wenn eingeschaltet)
F12                 Markierung ins Protokoll schreiben (wenn etwas nicht stimmt)
Strg+F12            Markierung mit allen Werten (für die Entwicklung, schreibt eine große Datei)
Alt+F4              Spiel beenden

Controller (im Mod-Menü änderbar)
Ansicht und R3 zusammen     Mod-Menü öffnen
L3 (linken Stick drücken)   Kampfstatus
R3 (rechten Stick drücken)  Letzte Ansage wiederholen
LB, RB, L3 und R3 zusammen  Szenenbeschreibung auf Abruf (wenn eingeschaltet)
PlayStation-Namen: Ansicht = Share/Create, LB/RB = L1/R1, L3/R3 = Sticks drücken.

Tastatur des Spiels (Standard, Spieler 1): Pfeiltasten bewegen, Leertaste = Start, Rücktaste = Select, Enter bestätigt in Menüs. 7 = leichter Schlag (A), 8 = starker Schlag (C), 9 = leichter Tritt (B), 0 = starker Tritt (D). Der Mod liest deine eigene Belegung aus dem Spiel und nennt nach dem Umbelegen die neuen Tasten.
Hinweis: Die Taste E ist Start für Spieler 2. Wer sie drückt, holt Spieler 2 in den Kampf („Here comes a new challenger“).


Mod-Menü
--------
Tastatur: Pfeil hoch/runter wählt, Pfeil links/rechts ändert, Enter oder Leertaste schaltet oder öffnet, F1 erklärt den Eintrag, Rücktaste geht zurück, F11 speichert und schließt.
Controller: Steuerkreuz oder linker Stick wählt und ändert, A schaltet, Y erklärt, B geht zurück, Start speichert und schließt.
Hauptebene: Sprache und Stimme, Vorlesen, Kampf, Töne und Lautstärke, Controller, Erweitert, Steuerung ansagen, Szenenbeschreibung auf Abruf, Szenenbeschreibung einrichten, Donation, Accessibility Mods by Grybyx, Speichern, Verwerfen.


Töne
----
Kampfbeginn         zwei steigende Töne: du kannst kämpfen
Peilton             kurzer Ton aus der Richtung des Gegners; schneller = näher, tiefer = weniger Energie, deutlich höher = springt
Seitenwechsel       drei helle Glockentöne von der neuen Seite des Gegners
Wenig Energie       zwei tiefe harte Töne
Gegner geschwächt   fallender Ton von der Seite des Gegners
Power-Vorrat        heller Zweiklang: dein Power-Vorrat ist gestiegen
Runde gewonnen/verloren   drei steigende / drei fallende Töne
Alle Töne lassen sich mit Erklärung im Mod-Menü vorspielen: Töne und Lautstärke, Alle Töne vorspielen.


Sprachausgabe
-------------
Unter Sprache und Stimme: SAPI-Stimmen (Standard), Windows-OneCore-Stimmen oder Screenreader (NVDA, JAWS oder ein anderer laufender Screenreader, auch Braille). OneCore und Screenreader nutzen die Bibliothek Prism.
Für japanische oder portugiesische Spieltexte wird eine Stimme dieser Sprache genommen, wenn eine installiert ist, sonst die englische.


Szenenbeschreibung auf Abruf
----------------------------
Auf der Hauptebene des Mod-Menüs einschalten. Modell wählen (LFM3, 1,25 GB, schneller, Erkennungsfehler sind durchaus möglich; oder Qwen, 3,3 GB, genauer, je nach Rechner auch langsamer), Download bestätigen und Lizenz annehmen. Danach im Spiel: Umschalt+F11, oder LB, RB und beide Sticks zusammen drücken. Das Spiel hält an, die Beschreibung wird vorgelesen, eine beliebige Taste setzt fort. F9 oder R3 wiederholt.
Es geht kein Bild ins Internet. Die KI kann sich irren. Das Bild kommt aus dem Spielfenster; sagt die Beschreibung nur, das Bild sei schwarz oder einfarbig, das Spiel auf Fenster- oder randloses Fenster stellen. Alle Mods by Grybyx teilen sich eine Kopie in %LOCALAPPDATA%\Grybyx\SceneAI; die Deinstallation dieses Mods lässt sie stehen. Braucht 64-Bit-Windows und etwa 2,6 GB (LFM3) oder 6 GB (Qwen) freien Arbeitsspeicher. Online gesperrt.


Bekannte Einschränkungen
------------------------
- Vorabversion. Geprüft: Menüs, Moduswahl, Kämpferwahl, Reihenfolge, Arcade-Kämpfe, Weiter-Bildschirm, Training, Neo-Geo-Menüs.
- Noch nicht geprüft: der ganze Arcade-Durchgang bis zum Abspann, Time over, Versus-Kämpfe, ein echter Doppel-K.o., Online-Kämpfe. Bitte F12 drücken, wenn etwas nicht stimmt.
- Die Ultimate-Match-Bildschirme zeichnen Siegersprüche und Story-Texte als Bilder. Der Mod kann sie nicht lesen; die Szenenbeschreibung auf Abruf kann sie beschreiben. Im Neo-Geo-Modus werden die Texte gelesen, japanische aber nicht.
- Nur die 64-Bit-Version des Spiels.
- Hauptmenü: Die ersten beiden Zeilen haben drei Spalten (Arcade Play, Team 2P VS, Team CPU VS und Single Play, Single 2P VS, Single CPU VS). Links und rechts wechseln die Spalte; rechts neben den unteren Punkten liegen Online, Leaderboards, Achievements, Help & Options und Language.
- Neo-Geo-Modus: hoch und runter wählt, rechts und links ändert Werte. In der Reihenfolge drehen hoch und runter die eigenen Kämpfer, Bestätigen setzt den vorderen auf den nächsten Platz.
- Für den Mod muss keine Einstellung im Spiel geändert werden.


Online
------
- Das Spiel hat kein Anti-Cheat-System. Der Mod ändert keine Spieldaten, keine Kampfwerte und keine Eingaben, die an andere Spieler gehen; er liest nur Werte und spielt Töne.
- Mod-Menü, Steuerungsansage und Szenenbeschreibung halten das Spiel an. Sobald die Online-Menüs geöffnet waren, sind sie gesperrt, bis du wieder im Hauptmenü bist. Alle anderen Tasten gehen online.
- Online-Kämpfe mit dem Mod sind nicht getestet. Online spielen auf eigene Gefahr: SNK unterstützt keine Mods.


Testdaten schicken
------------------
Vorher im Mod-Menü unter Erweitert „Ausführliches Protokoll“ einschalten. Nach dem Test im Spielordner KOF98Access_Daten_sammeln.bat doppelklicken. Es legt eine ZIP-Datei mit Datum und Uhrzeit auf den Desktop. Bitte mit einem kurzen Satz schicken, was nicht gestimmt hat (am besten mit Uhrzeit).
Die Dateien des Mods liegen im Ordner KOF98Access (Einstellungen KOF98Access.ini, Protokoll KOF98Access.log, Unterordner Protokolle). Ist der Spielordner schreibgeschützt, liegen sie in %LOCALAPPDATA%\KOF98Access.


Über das Spiel
--------------
The King of Fighters '98 Ultimate Match Final Edition (SNK und Code Mystics, auf Steam seit Dezember 2014) ist die letzte Fassung des Remakes von 2008 zum „Dream Match“-Kampfspiel von 1998. Teams aus drei Kämpfern treten nacheinander gegeneinander an; 64 Kämpfer, Advanced-, Extra- und Ultimate-Modus mit unterschiedlichen Power-Systemen. Die Steam-Fassung bringt Online-Kämpfe mit Rollback und Lobbys, Training, Challenges und das Original-Arcade-Spiel als Neo-Geo-Modus.


Links und Lizenz
----------------
Donation: https://buymeacoffee.com/blindretrogamer/
Accessibility Mods by Grybyx: https://github.com/grybyx/
Quellcode: https://github.com/grybyx/KOF98Access
KOF98Access steht unter der GNU General Public License v3.0 (KOF98Access\LICENSE.txt). Copyright (c) 2026 Christian Ohrens (Grybyx). Lizenzen von Drittanbietern: KOF98Access\THIRD_PARTY_NOTICES.txt und KOF98Access\licenses.
The King of Fighters '98 Ultimate Match gehört SNK. Der Mod ändert keine Spieldateien außer dem Ersetzen von XInput1_4.dll.
