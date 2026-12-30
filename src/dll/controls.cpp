// Tastenbelegung des Spiels und Steuerungsansage beim ersten Spielbeginn.
//   Data\~options.bin (vom Spiel geschrieben, sobald die Belegung gespeichert wird): Bloecke zu 32 Werten (int32),
//   die Aktionen beginnen beim dritten Wert des Blocks:
//     0x000 Tastatur Spieler 1 (davor Breite, Hoehe der Aufloesung), 0x080 Tastatur Spieler 2,
//     0x100 / 0x180 DirectInput-Controller Spieler 1 / 2, 0x200 / 0x280 XInput-Controller Spieler 1 / 2.
//   Reihenfolge wie im Menue CONTROLS: hoch, runter, links, rechts, Start, Select, LP, SP, LK, SK, LP+LK, SP+SK, LP+SP,
//   LK+SK, LP+LK+SP, Provokation, Command. Tastatur: DirectInput-Scancode; XInput: 0..15 wie die Texte button_360_* des
//   Spiels (0 hoch ... 4 Start, 5 Back, 6 LS, 7 RS, 8 LB, 9 RB, 10 LT, 11 RT, 12 A, 13 B, 14 X, 15 Y); -1 bzw. 0 = frei.
//   Standard Controller: X leichter Schlag, Y starker Schlag, A leichter Tritt, B starker Tritt, RB LP+LK, RT SP+SK,
//   LB LP+LK+SP, LT Command.
#include "mod.h"

static int g_codes[2][3][ACT_COUNT];   // [Spieler][0 Tastatur, 1 DirectInput, 2 XInput]
static bool g_loaded;
static FILETIME g_mtime;

static void defaults() {
    static const int KB1[ACT_COUNT] = {200, 208, 203, 205, 57, 14, 8, 9, 10, 11, 25, 22, 24, 23, 0, 0, 0};
    static const int KB2[ACT_COUNT] = {35, 49, 48, 50, 18, 16, 30, 31, 32, 33, 44, 45, 46, 47, 0, 0, 0};
    static const int XI[ACT_COUNT] = {0, 1, 2, 3, 4, 5, 14, 15, 12, 13, 9, 11, -1, -1, 8, -1, 10};
    for (int i = 0; i < ACT_COUNT; i++) {
        g_codes[0][0][i] = KB1[i]; g_codes[1][0][i] = KB2[i];
        g_codes[0][2][i] = g_codes[1][2][i] = XI[i];
        g_codes[0][1][i] = g_codes[1][1][i] = -1;
    }
}

static void load() {
    WCHAR p[600]; GetModuleFileNameW(0, p, 520);
    int n = 0; while (p[n]) n++;
    while (n > 0 && p[n - 1] != L'\\' && p[n - 1] != L'/') n--;
    p[n] = 0; wcat(p, L"Data\\~options.bin", 600);
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExW(p, GetFileExInfoStandard, &fa)) { if (!g_loaded) { defaults(); g_loaded = true; logf("Belegung: ~options.bin fehlt, Standardbelegung."); } return; }
    if (g_loaded && fa.ftLastWriteTime.dwLowDateTime == g_mtime.dwLowDateTime && fa.ftLastWriteTime.dwHighDateTime == g_mtime.dwHighDateTime) return;
    g_mtime = fa.ftLastWriteTime;
    defaults(); g_loaded = true;
    HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) { logf("Belegung: ~options.bin nicht lesbar, Standardbelegung."); return; }
    i32 buf[0xC0]; DWORD rd_ = 0; ReadFile(h, buf, sizeof(buf), &rd_, 0); CloseHandle(h);
    if (rd_ < sizeof(buf)) { logf("Belegung: ~options.bin zu kurz, Standardbelegung."); return; }
    static const int BASE[2][3] = {{0x00, 0x40, 0x80}, {0x20, 0x60, 0xA0}};   // in int32
    for (int pl = 0; pl < 2; pl++) for (int d = 0; d < 3; d++) for (int a = 0; a < ACT_COUNT; a++) {
        int v = buf[BASE[pl][d] + 3 + a];
        if (d == 0 && v == 0) v = -1;
        if (d == 2 && (v < -1 || v > 23)) v = -1;
        g_codes[pl][d][a] = v;
    }
    Str o; o.init();
    for (int a = 0; a < ACT_COUNT; a++) o.addf(" %d/%d", g_codes[0][0][a], g_codes[0][2][a]);
    logf("Belegung aus ~options.bin (Spieler 1, Tastatur/Controller):%s", o.c());
    o.free_();
}

// Liefert das Geraet (0 Tastatur, 2 XInput) und die Codes des Spielers
int controls_load(int player, int* codes) {
    load();
    int dev = pad_connected() ? 2 : 0;
    for (int i = 0; i < ACT_COUNT; i++) codes[i] = g_codes[player & 1][dev][i];
    return dev;
}

static const char* key_name(int sc) {
    static char b[32];
    switch (sc) {
    case 1: return "Escape"; case 14: return tr("Rücktaste", "Backspace"); case 15: return tr("Tabulator", "Tab");
    case 28: return tr("Eingabe", "Enter"); case 29: return tr("Strg links", "left Control"); case 42: return tr("Umschalt links", "left Shift");
    case 54: return tr("Umschalt rechts", "right Shift"); case 56: return tr("Alt links", "left Alt"); case 57: return tr("Leertaste", "Space");
    case 156: return tr("Eingabe im Ziffernblock", "numpad Enter"); case 157: return tr("Strg rechts", "right Control"); case 184: return tr("Alt rechts", "right Alt");
    case 200: return tr("Pfeil hoch", "Up arrow"); case 208: return tr("Pfeil runter", "Down arrow"); case 203: return tr("Pfeil links", "Left arrow"); case 205: return tr("Pfeil rechts", "Right arrow");
    case 199: return tr("Pos 1", "Home"); case 207: return tr("Ende", "End"); case 201: return tr("Bild hoch", "Page up"); case 209: return tr("Bild runter", "Page down");
    case 210: return tr("Einfügen", "Insert"); case 211: return tr("Entfernen", "Delete");
    }
    static const char* const NUM[] = {"7", "8", "9", "-", "4", "5", "6", "+", "1", "2", "3", "0", ","};
    if (sc >= 71 && sc <= 83) { fmt(b, sizeof(b), tr("Ziffernblock %s", "numpad %s"), NUM[sc - 71]); return b; }
    if (sc >= 59 && sc <= 68) { fmt(b, sizeof(b), "F%d", sc - 58); return b; }
    // Buchstaben und Ziffern nach der Tastatur des Nutzers (Y und Z auf deutscher Tastatur)
    UINT vk = MapVirtualKeyW((UINT)sc, 1);
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) { b[0] = (char)vk; b[1] = 0; return b; }
    WCHAR w[32];
    int n = GetKeyNameTextW((LONG)((sc & 0x7F) << 16) | (sc & 0x80 ? 1 << 24 : 0), w, 31);
    if (n > 0) { w[n] = 0; char* u = w_to_utf8(w); fmt(b, sizeof(b), "%s", u); mem_free(u); return b; }
    fmt(b, sizeof(b), tr("Taste %d", "key %d"), sc);
    return b;
}
static const char* pad_name(int c) {
    static const char* const N[] = {0, 0, 0, 0, "Start", 0, "L3", "R3", "LB", "RB", "LT", "RT", "A", "B", "X", "Y"};
    switch (c) {
    case 0: return tr("Steuerkreuz hoch", "D-pad up"); case 1: return tr("Steuerkreuz runter", "D-pad down");
    case 2: return tr("Steuerkreuz links", "D-pad left"); case 3: return tr("Steuerkreuz rechts", "D-pad right");
    case 5: return tr("Ansicht", "View");
    case 16: return tr("rechter Stick hoch", "right stick up"); case 17: return tr("rechter Stick runter", "right stick down");
    case 18: return tr("rechter Stick links", "right stick left"); case 19: return tr("rechter Stick rechts", "right stick right");
    case 20: return tr("linker Stick hoch", "left stick up"); case 21: return tr("linker Stick runter", "left stick down");
    case 22: return tr("linker Stick links", "left stick left"); case 23: return tr("linker Stick rechts", "left stick right");
    }
    if (c >= 0 && c < 16 && N[c]) return N[c];
    return "?";
}
const char* controls_code_name(int dev, int code) {
    static char b[4][48]; static int k; k = (k + 1) & 3;
    if (dev == 0) fmt(b[k], 48, "%s", key_name(code));
    else fmt(b[k], 48, "%s", pad_name(code));
    return b[k];
}
static int my_player() { int s = fight_my_side(); return s == 1 ? 1 : 0; }

// Name der Taste, die im Spiel eine Aktion ausloest (Moduswahl, Reihenfolge)
const char* controls_name(int act) {
    int c[ACT_COUNT]; int dev = controls_load(my_player(), c);
    if (c[act] >= 0) return controls_code_name(dev, c[act]);
    return tr("nicht belegt", "not assigned");
}

void controls_text(Str* o, bool withMod) {
    int c[ACT_COUNT]; int dev = controls_load(my_player(), c);
    o->add(dev == 0 ? tr("Steuerung mit der Tastatur. ", "Controls with the keyboard. ") : tr("Steuerung mit dem Controller. ", "Controls with the controller. "));
    bool plain = (dev == 2 && c[0] == 0 && c[1] == 1 && c[2] == 2 && c[3] == 3) || (dev == 0 && c[0] == 200 && c[1] == 208 && c[2] == 203 && c[3] == 205);
    if (plain) o->add(dev == 0 ? tr("Pfeil links und rechts: ", "Left and right arrow: ") : tr("Steuerkreuz oder linker Stick links und rechts: ", "D-pad or left stick left and right: "));
    else o->addf(tr("%s und %s: ", "%s and %s: "), controls_code_name(dev, c[2]), controls_code_name(dev, c[3]));
    o->add(tr("laufen, das ist die Hauptrichtung. Zweimal zum Gegner rennt, zweimal weg springt zurück. Vom Gegner weg halten blockt. ",
              "walk, this is the main direction. Twice towards the opponent runs, twice away hops back. Hold away from the opponent to block. "));
    if (plain) o->add(tr("Hoch springt, runter duckt. ", "Up jumps, down crouches. "));
    else o->addf(tr("%s springt, %s duckt. ", "%s jumps, %s crouches. "), controls_code_name(dev, c[0]), controls_code_name(dev, c[1]));
    static const struct { int a; const char* de; const char* en; } T[] = {
        {ACT_LP, "leichter Schlag, beim Neo Geo A", "light punch, A on the Neo Geo"}, {ACT_LK, "leichter Tritt, beim Neo Geo B", "light kick, B on the Neo Geo"},
        {ACT_SP, "starker Schlag, beim Neo Geo C", "strong punch, C on the Neo Geo"}, {ACT_SK, "starker Tritt, beim Neo Geo D", "strong kick, D on the Neo Geo"},
        {ACT_LPLK, "leichter Schlag und leichter Tritt zusammen: Ausweichrolle, in Extra Ausweichen auf der Stelle",
                   "light punch and light kick together: evasive roll, a sidestep in Extra"},
        {ACT_SPSK, "starker Schlag und starker Tritt zusammen: Wegstoßen", "strong punch and strong kick together: blow-off attack"},
        {ACT_LPLKSP, "leichter Schlag, leichter Tritt und starker Schlag zusammen: MAX in Advanced, in Extra Power aufladen, solange gedrückt",
                     "light punch, light kick and strong punch together: MAX in Advanced, charges power in Extra while held"},
        {ACT_LPSP, "leichter und starker Schlag zusammen", "light and strong punch together"},
        {ACT_LKSK, "leichter und starker Tritt zusammen", "light and strong kick together"},
        {ACT_TAUNT, "Provozieren", "taunt"}, {ACT_COMMAND, "Befehlsmakro aus dem Training", "command macro from practice"},
        {ACT_START, "Start und Pause", "start and pause"},
    };
    for (unsigned i = 0; i < sizeof(T) / sizeof(T[0]); i++) if (c[T[i].a] >= 0) o->addf("%s: %s. ", controls_code_name(dev, c[T[i].a]), tr(T[i].de, T[i].en));
    if (!withMod) return;
    if (pad_connected()) {
        o->add(tr("Vom Mod: ", "From the mod: "));
        if (S.padL3Status) o->add(tr("L3 Kampfstatus, ", "L3 fight status, "));
        if (S.padR3Repeat) o->add(tr("R3 wiederholt, ", "R3 repeats, "));
        if (S.padMenuButton == 1) o->add(tr("Ansicht und R3 zusammen oder ", "View and R3 together or "));
        else if (S.padMenuButton == 2) o->add(tr("Ansicht lange halten oder ", "hold View or "));
        o->add(tr("F11 öffnet das Mod-Menü. ", "F11 opens the mod menu. "));
    } else o->add(tr("Vom Mod: F5 Kampfstatus, F9 wiederholt, Umschalt F4 alle Mod-Tasten, F11 Mod-Menü. ", "From the mod: F5 fight status, F9 repeats, Shift F4 all mod keys, F11 mod menu. "));
    if (S.sceneEnabled) scene_key_text(o);
}
void controls_say() { Str o; o.init(); controls_text(&o, true); speak(o.c(), true); o.free_(); }

// Spiel steht, bis eine beliebige Taste gedrueckt wird
static void controls_run() {
    logf("Steuerungsansage: Spiel angehalten.");
    g_blockGamePad = true;
    Str o; o.init();
    controls_text(&o, true);
    plog("zustand", "Steuerungsansage: %s", o.c());
    Str full; full.init(); full.add(o.c());
    full.add(tr("Das Spiel wartet. Weiter mit beliebiger Taste, R3 oder F9 wiederholt.", "The game is waiting. Press any button to continue, R3 or F9 repeats."));
    speak(full.c(), true);
    u64 t0 = now_ms(); bool released = false, cont = false;
    input_any_reset();
    while (!g_shutdown) {
        if (!modal_pump()) break;
        input_update(); speech_poll(); scene_pump();
        if (altf4_modal()) break;
        if (S.ctrlStops && key_pressed(VK_CONTROL)) speech_silence();
        bool rep = (pad_pressed() & PB_R3) || key_pressed(VK_F1 + 8);
        bool held = input_any_down();
        if (!released) { if (!held && now_ms() - t0 >= 500) { released = true; input_any_reset(); } Sleep(15); continue; }
        if (rep) { speak(full.c(), true); input_any_reset(); }
        else if (input_any_pressed()) { cont = true; break; }
        Sleep(15);
    }
    if (cont) speech_silence();
    input_wait_release();
    g_blockGamePad = false;
    if (cont && S.controlsShown < CONTROLS_VERSION) { S.controlsShown = CONTROLS_VERSION; settings_save(); }
    o.free_(); full.free_();
    logf("Steuerungsansage beendet.");
}

// Vor der ersten Auswahl (Moduswahl), nie online, in Vorfuehrungen oder in Menues
void controls_check() {
    static bool shown;
    if (shown || S.controlsMode == 0) return;
    if (S.controlsMode == 1 && S.controlsShown >= CONTROLS_VERSION) { shown = true; return; }
    if (shell_online() || !shell_in_game()) return;
    int sc = select_screen();
    if (sc != 1 /* SC_MODE */ && sc != 5 /* SC_NGSELECT */) return;
    shown = true;
    controls_run();
    select_reannounce();
}
