// Spielanbindung: Sprache des Spiels, Takt fuer Menues und Kampf, F-Tasten, Markierungen und Speicher-Diagnose.
#include "mod.h"

const char* game_string(const char* key);
void shell_init();
void shell_tick();
void shell_repeat();
void shell_read_screen();
bool shell_helpbar();
void shell_mark(Str* o);
bool shell_in_menu();
bool shell_in_game();
bool shell_online();
int fight_mode();
void select_tick();
void fix_tick();
bool fix_read_all();
bool fix_repeat();
bool fix_active();
bool select_repeat();
int select_screen();

// ------------------------------------------------------------ Sprache des Spiels
// Das Spiel kennt Englisch, Japanisch und Portugiesisch (Brasilien). Erkannt ueber den Text "lstLanguage" der
// aktuellen Texttabelle. Mod-Texte gibt es auf Deutsch und Englisch; automatisch = Englisch (kein Deutsch im Spiel).
static int g_textLang = -1;     // LANG_EN / LANG_JA / LANG_PT, -1 unbekannt
static int g_pendLang = -1;
static u64 g_pendSince, g_langCheck, g_startAt;

int game_lang_raw() { return g_textLang; }

static const char* lang_label(int l) {
    if (l == LANG_JA) return tr("Japanisch", "Japanese");
    if (l == LANG_PT) return tr("Portugiesisch", "Portuguese");
    return tr("Englisch", "English");
}

static void lang_tick() {
    u64 t = now_ms();
    if (t - g_langCheck < 1000) return;
    g_langCheck = t;
    const char* s = game_string("lstLanguage");
    if (!s) return;
    int l = LANG_EN;
    if (str_starts(s, "PORTUG") || str_starts(s, "Portug")) l = LANG_PT;
    else if (!str_starts(s, "ENGLISH")) { for (const char* c = s; *c; c++) if ((u8)*c >= 0x80) { l = LANG_JA; break; } }
    if (l != g_pendLang) { g_pendLang = l; g_pendSince = t; return; }
    if (t - g_pendSince < 1200 || l == g_textLang) return;
    bool first = g_textLang < 0;
    g_textLang = l;
    logf("Spielsprache: %s (\"%s\")%s", l == LANG_PT ? "pt" : (l == LANG_JA ? "ja" : "en"), s, first ? "" : " - gewechselt");
    if (!first && t - g_startAt > 15000) {
        char b[96]; fmt(b, sizeof(b), "%s: %s", tr("Sprache des Spiels", "Game language"), lang_label(l));
        speak(b, true);
        if (l != LANG_EN && speech_voice_count(l) == 0)
            speak(tr("Für diese Sprache gibt es keine Stimme, Spieltexte werden mit der englischen Stimme gesprochen.",
                     "There is no voice for this language, game texts are spoken with the English voice."), false);
    }
}

// ------------------------------------------------------------ Speicher-Diagnose
// Bereich mit den Spielvariablen (Kaempferbloecke, Modus, Bildschirme). Nach jeder Eingabe ausserhalb des Kampfes
// werden die Bytes protokolliert, die sich geaendert haben und vorher ruhig waren (Protokoll "auswahl").
static const uptr RAM_LO = 0x1419e0000, RAM_N = 0x20000;
static const uptr NG_BASE = 0x1419e3180;   // entspricht Neo-Geo-Adresse 0x100000
static u8* g_ramPrev; static u8* g_ramCur; static u8* g_ramPress; static u8* g_ramMark;
static u32* g_ramQuiet;   // letzte Aenderung (ms, unten 32 Bit)
static u64 g_pressAt; static char g_pressKey[16];
static bool g_ramOk;

static void ram_init() {
    g_ramPrev = (u8*)mem_alloc(RAM_N); g_ramCur = (u8*)mem_alloc(RAM_N); g_ramPress = (u8*)mem_alloc(RAM_N); g_ramMark = (u8*)mem_alloc(RAM_N);
    g_ramQuiet = (u32*)mem_alloc(RAM_N * 4);
}
static bool ram_read(u8* dst) { return rd(dst, RAM_LO, RAM_N); }

static const char* pressed_key() {
    WORD p = pad_pressed();
    if (p & PB_UP) return "hoch"; if (p & PB_DOWN) return "runter"; if (p & PB_LEFT) return "links"; if (p & PB_RIGHT) return "rechts";
    if (p & PB_A) return "A"; if (p & PB_B) return "B"; if (p & PB_X) return "X"; if (p & PB_Y) return "Y"; if (p & PB_START) return "Start";
    if (key_pressed(VK_UP)) return "Pfeil hoch"; if (key_pressed(VK_DOWN)) return "Pfeil runter";
    if (key_pressed(VK_LEFT)) return "Pfeil links"; if (key_pressed(VK_RIGHT)) return "Pfeil rechts";
    if (key_pressed(VK_RETURN)) return "Eingabe";
    static float lx, ly; float nx = pad_lx(), ny = pad_ly();
    const char* r = 0;
    if (nx > 0.5f && lx <= 0.5f) r = "Stick rechts"; else if (nx < -0.5f && lx >= -0.5f) r = "Stick links";
    else if (ny > 0.5f && ly <= 0.5f) r = "Stick hoch"; else if (ny < -0.5f && ly >= -0.5f) r = "Stick runter";
    lx = nx; ly = ny;
    return r;
}

static void ram_tick() {
    if (!S.verbose || !g_exeKnown || !g_ramPrev) return;
    if (!shell_in_game() || battle_fighting()) { g_ramOk = false; g_pressAt = 0; return; }
    u32 now32 = (u32)now_ms();
    if (!ram_read(g_ramCur)) return;
    if (!g_ramOk) { memcpy(g_ramPrev, g_ramCur, RAM_N); g_ramOk = true; for (uptr i = 0; i < RAM_N; i++) g_ramQuiet[i] = now32; return; }
    if (!g_pressAt) {
        for (uptr i = 0; i < RAM_N; i += 8) {
            if (*(u64*)(g_ramCur + i) == *(u64*)(g_ramPrev + i)) continue;
            for (int k = 0; k < 8; k++) if (g_ramCur[i + k] != g_ramPrev[i + k]) g_ramQuiet[i + k] = now32;
        }
        const char* k = pressed_key();
        if (k) { g_pressAt = now_ms(); fmt(g_pressKey, sizeof(g_pressKey), "%s", k); memcpy(g_ramPress, g_ramPrev, RAM_N); }
    } else if (now_ms() - g_pressAt >= 250) {
        Str o; o.init();
        int n = 0;
        u32 pa = (u32)g_pressAt;
        for (uptr i = 0; i < RAM_N && n < 48; i++) {
            if (g_ramCur[i] == g_ramPress[i]) continue;
            if (pa - g_ramQuiet[i] < 1500) continue;   // vorher unruhig (Zaehler, Animation)
            uptr host = RAM_LO + i;
            o.addf(" %llx(ng %x):%02x>%02x", (unsigned long long)host, (unsigned)(host - NG_BASE + 0x100000), g_ramPress[i], g_ramCur[i]);
            n++;
        }
        plog("auswahl", "Taste %s, Modus %d: %d ruhige Bytes geaendert:%s", g_pressKey, fight_mode(), n, o.c());
        o.free_();
        for (uptr i = 0; i < RAM_N; i++) if (g_ramCur[i] != g_ramPress[i]) g_ramQuiet[i] = now32;
        g_pressAt = 0;
    }
    u8* tmp = g_ramPrev; g_ramPrev = g_ramCur; g_ramCur = tmp;
}

static void ram_mark(bool full, int n) {
    if (!g_ramMark) return;
    static bool have;
    u8* cur = (u8*)mem_alloc(RAM_N);
    if (!ram_read(cur)) { logf("Markierung: Speicher nicht lesbar."); mem_free(cur); return; }
    if (have) {
        Str o; o.init(); int c = 0;
        for (uptr i = 0; i < RAM_N && c < 400; i++) {
            if (cur[i] == g_ramMark[i]) continue;
            uptr host = RAM_LO + i;
            o.addf(" %llx(ng %x):%02x>%02x", (unsigned long long)host, (unsigned)(host - NG_BASE + 0x100000), g_ramMark[i], cur[i]);
            c++;
        }
        plog("ram", "Markierung %d: %d Bytes geaendert seit der letzten Markierung:%s", n, c, o.c());
        o.free_();
    }
    memcpy(g_ramMark, cur, RAM_N); have = true;
    if (full) {
        // vollstaendiges Abbild des Datenbereichs der Exe (.data bis vor .pdata, etwa 22 MB)
        static const uptr DATA_LO = 0x140406000, DATA_HI = 0x141aae000;
        SYSTEMTIME t0; GetLocalTime(&t0);
        char nm0[96]; fmt(nm0, sizeof(nm0), "Protokolle\\daten_%02u-%02u-%02u.bin", t0.wHour, t0.wMinute, t0.wSecond);
        WCHAR* w0 = utf8_to_w(nm0); WCHAR p0[700]; wcopy(p0, g_modDir, 700); wcat(p0, w0, 700); mem_free(w0);
        HANDLE h0 = CreateFileW(p0, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h0 != INVALID_HANDLE_VALUE) {
            u8* buf = (u8*)mem_alloc(0x10000);
            for (uptr a = DATA_LO; a < DATA_HI; a += 0x10000) { rd(buf, a, 0x10000); DWORD wr; WriteFile(h0, buf, 0x10000, &wr, 0); }
            mem_free(buf); CloseHandle(h0);
            logf("Datenabbild geschrieben: %s (ab %llx)", nm0, (unsigned long long)DATA_LO);
        }
        SYSTEMTIME t; GetLocalTime(&t);
        char nm[96]; fmt(nm, sizeof(nm), "Protokolle\\ram_%04u-%02u-%02u_%02u-%02u-%02u.bin", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        WCHAR* w = utf8_to_w(nm); WCHAR p[700]; wcopy(p, g_modDir, 700); wcat(p, w, 700); mem_free(w);
        HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE) { DWORD wr; WriteFile(h, cur, (DWORD)RAM_N, &wr, 0); CloseHandle(h); logf("Speicherabbild geschrieben: %s (Basis %llx)", nm, (unsigned long long)RAM_LO); }
    }
    mem_free(cur);
}

// ------------------------------------------------------------ Schnittstelle zum Kern
void game_init() {
    g_startAt = now_ms();
    shell_init();
    battle_init();
    ram_init();
}

void game_tick() {
    if (!g_exeKnown) return;
    lang_tick();
    shell_tick();
    controls_check();
    select_tick();
    battle_tick();
    fix_tick();
    ram_tick();
}

void game_on_shutdown() {}

bool battle_online() { return shell_online(); }

void game_read_screen() {
    if (shell_in_menu()) shell_read_screen();
    else if (fix_read_all()) {}
    else battle_status();
}
void game_repeat_menu() {
    if (shell_in_menu()) shell_repeat();
    else if (!select_repeat() && !fix_repeat()) speech_repeat();
}
void game_status() { battle_status(); }

void game_keyhelp() {
    if (!(GetAsyncKeyState(VK_SHIFT) & 0x8000) && shell_helpbar()) return;
    Str o; o.init();
    o.add(tr("Strg: Sprache stoppen. F2: Bildschirm vorlesen, im Kampf Status. F3: Auswahl wiederholen. F5: Kampfstatus. "
             "F7 und Umschalt F7: Tempo. F9: Wiederholen. F11: Mod-Menü. F12: Markierung, Strg F12: Speicherabbild. F4: Tasten des Menüs, Umschalt F4: diese Hilfe. Alt F4 beendet das Spiel. "
             "Controller: L3 Kampfstatus, R3 Wiederholen, Ansicht und R3 zusammen: Mod-Menü. ",
             "Control: stop speech. F2: read screen, in a fight the status. F3: repeat selection. F5: fight status. "
             "F7 and shift F7: rate. F9: repeat. F11: mod menu. F12: marker, control F12: memory dump. F4: menu keys, shift F4: this help. Alt F4 quits the game. "
             "Controller: L3 fight status, R3 repeat, View and R3 together: mod menu. "));
    if (S.sceneEnabled) scene_key_text(&o);
    controls_text(&o, false);
    speak(o.c(), true); o.free_();
}

void game_mark(bool full) {
    play(SND_MARK, 0);
    static int n;
    n++;
    logf("==== Markierung %d%s ====", n, full ? " (vollstaendig)" : "");
    Str s; s.init();
    battle_mark(&s);
    logf("%s", s.c());
    plog("kampf", "Markierung %d: %s", n, s.c());
    s.clear();
    shell_mark(&s);
    logf("%s", s.c());
    plog("zustand", "==== Markierung %d: %s", n, s.c());
    s.free_();
    ram_mark(full, n);
    log_flush();
    char b[64]; fmt(b, sizeof(b), "%s %d", tr("Markierung", "Marker"), n);
    speak(b, true);
}
