// Kern: Einstieg, XInput-Weiterleitung (Proxy XInput1_4.dll, 64 Bit), Pfade, Protokoll, Einstellungen, Hooks, Takt.
#include "mod.h"

WCHAR g_gameDir[520];
WCHAR g_modDir[520];
WCHAR g_binDir[520];
HMODULE g_self;
uptr g_exeBase;
bool g_isGame;
bool g_exeKnown;
HWND g_gameWnd;
DWORD g_mainThread;
volatile bool g_shutdown;
Settings S;

// KingOfFighters98UM_x64.exe (Steam, Startoption "Launch (64-bit)"), Stand der Analyse
static const u32 EXPECTED_TIMESTAMP = 0x62033053;

// ================================================================ XInput-Weiterleitung
// Das Spiel liefert eine eigene XInput1_4.dll mit (umbenannte XInput 1.3). Der Mod ersetzt sie und
// leitet alles an die XInput 1.4 von Windows weiter (System32). Fehlt sie, an XInput 1.3 bzw. 9.1.0.
static HMODULE g_real;
static bool g_realTried;
static HMODULE real_dll() {
    if (!g_realTried) {
        g_realTried = true;
        const WCHAR* names[] = {L"\\xinput1_4.dll", L"\\xinput1_3.dll", L"\\xinput9_1_0.dll"};
        for (int i = 0; i < 3 && !g_real; i++) {
            WCHAR p[520]; GetSystemDirectoryW(p, 500); wcat(p, names[i], 520);
            g_real = LoadLibraryW(p);
        }
    }
    return g_real;
}
static FARPROC real_proc(const char* name) { HMODULE m = real_dll(); return m ? GetProcAddress(m, name) : 0; }
static FARPROC real_ord(int ord) { HMODULE m = real_dll(); return m ? GetProcAddress(m, (LPCSTR)(uptr)ord) : 0; }

typedef DWORD(WINAPI* XInputGetState_t)(DWORD, XINPUT_STATE*);
static XInputGetState_t g_realGetState;
static XInputGetState_t real_get_state() {
    if (!g_realGetState) g_realGetState = (XInputGetState_t)real_proc("XInputGetState");
    return g_realGetState;
}
DWORD real_xinput_get_state(DWORD idx, XINPUT_STATE* st) {
    XInputGetState_t f = real_get_state();
    static bool logged;
    if (!logged && g_isGame) {
        logged = true;
        WCHAR p[520] = L"";
        if (g_real) GetModuleFileNameW(g_real, p, 500);
        char* u = w_to_utf8(p);
        logf("XInput-Weiterleitung an %s", g_real ? u : "NICHTS (kein XInput gefunden)");
        mem_free(u);
    }
    if (!f) return 1167;
    return f(idx, st);
}

volatile u64 g_injectBackUntil;
static volatile LONG g_gamePolls;
extern "C" DWORD WINAPI proxy_XInputGetState(DWORD idx, XINPUT_STATE* st) {
    DWORD r = real_xinput_get_state(idx, st);
    InterlockedIncrement(&g_gamePolls);
    if (r == 0 && st) {
        if (g_blockGamePad) memset(&st->Gamepad, 0, sizeof(st->Gamepad));
        else {
            st->Gamepad.wButtons &= (WORD)~g_padMask;
            if (g_injectBackUntil && now_ms() < g_injectBackUntil) st->Gamepad.wButtons |= XINPUT_GAMEPAD_BACK;
        }
    }
    return r;
}
// Ordinal 100: XInputGetStateEx (mit Guide-Taste)
extern "C" DWORD WINAPI proxy_XInputGetStateEx(DWORD idx, XINPUT_STATE* st) {
    typedef DWORD(WINAPI * F)(DWORD, XINPUT_STATE*);
    F f = (F)real_ord(100);
    DWORD r = f ? f(idx, st) : real_xinput_get_state(idx, st);
    if (r == 0 && st) {
        if (g_blockGamePad) memset(&st->Gamepad, 0, sizeof(st->Gamepad));
        else st->Gamepad.wButtons &= (WORD)~g_padMask;
    }
    return r;
}
extern "C" DWORD WINAPI proxy_XInputSetState(DWORD idx, void* vib) {
    typedef DWORD(WINAPI * F)(DWORD, void*); F f = (F)real_proc("XInputSetState"); return f ? f(idx, vib) : 1167;
}
extern "C" DWORD WINAPI proxy_XInputGetCapabilities(DWORD idx, DWORD flags, void* caps) {
    typedef DWORD(WINAPI * F)(DWORD, DWORD, void*); F f = (F)real_proc("XInputGetCapabilities"); return f ? f(idx, flags, caps) : 1167;
}
extern "C" void WINAPI proxy_XInputEnable(BOOL en) {
    typedef void(WINAPI * F)(BOOL); F f = (F)real_proc("XInputEnable"); if (f) f(en);
}
extern "C" DWORD WINAPI proxy_XInputGetDSoundAudioDeviceGuids(DWORD idx, GUID* a, GUID* b) {
    typedef DWORD(WINAPI * F)(DWORD, GUID*, GUID*); F f = (F)real_proc("XInputGetDSoundAudioDeviceGuids");
    if (f) return f(idx, a, b);
    if (a) memset(a, 0, sizeof(GUID));
    if (b) memset(b, 0, sizeof(GUID));
    return 1167;
}
extern "C" DWORD WINAPI proxy_XInputGetBatteryInformation(DWORD idx, BYTE type, void* info) {
    typedef DWORD(WINAPI * F)(DWORD, BYTE, void*); F f = (F)real_proc("XInputGetBatteryInformation"); return f ? f(idx, type, info) : 1167;
}
extern "C" DWORD WINAPI proxy_XInputGetKeystroke(DWORD idx, DWORD res, void* ks) {
    typedef DWORD(WINAPI * F)(DWORD, DWORD, void*); F f = (F)real_proc("XInputGetKeystroke"); return f ? f(idx, res, ks) : 1167;
}
extern "C" DWORD WINAPI proxy_XInputGetAudioDeviceIds(DWORD idx, void* a, void* b, void* c, void* d) {
    typedef DWORD(WINAPI * F)(DWORD, void*, void*, void*, void*); F f = (F)real_proc("XInputGetAudioDeviceIds"); return f ? f(idx, a, b, c, d) : 1167;
}
extern "C" DWORD WINAPI proxy_Ord101(DWORD idx, DWORD a, void* b) {
    typedef DWORD(WINAPI * F)(DWORD, DWORD, void*); F f = (F)real_ord(101); return f ? f(idx, a, b) : 1167;
}
extern "C" DWORD WINAPI proxy_Ord102(DWORD idx) {
    typedef DWORD(WINAPI * F)(DWORD); F f = (F)real_ord(102); return f ? f(idx) : 1167;
}
extern "C" DWORD WINAPI proxy_Ord103(DWORD idx) {
    typedef DWORD(WINAPI * F)(DWORD); F f = (F)real_ord(103); return f ? f(idx) : 1167;
}

// ================================================================ Speicher sicher lesen
// Lesen ueber kleine Leseroutinen; ein Zugriffsfehler darin wird vom Vektor-Ausnahmehandler abgefangen
// und auf die Fehlerrueckkehr umgeleitet (kein Absturz bei freigegebenem Speicher).
extern "C" int probe8(u64* dst, uptr src);
extern "C" int probe1(u8* dst, uptr src);
extern "C" char probe8_insn[], probe8_fail[], probe1_insn[], probe1_fail[];
asm(".text\n"
    ".globl probe8\nprobe8:\n"
    ".globl probe8_insn\nprobe8_insn:\n movq (%rdx), %rax\n movq %rax, (%rcx)\n movl $1, %eax\n ret\n"
    ".globl probe8_fail\nprobe8_fail:\n xorl %eax, %eax\n ret\n"
    ".globl probe1\nprobe1:\n"
    ".globl probe1_insn\nprobe1_insn:\n movb (%rdx), %al\n movb %al, (%rcx)\n movl $1, %eax\n ret\n"
    ".globl probe1_fail\nprobe1_fail:\n xorl %eax, %eax\n ret\n");
static volatile LONG g_probeFaults;
static LONG WINAPI probe_veh(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    uptr ip = (uptr)ep->ContextRecord->Rip;
    if (ip == (uptr)probe8_insn) { ep->ContextRecord->Rip = (DWORD64)(uptr)probe8_fail; InterlockedIncrement(&g_probeFaults); return EXCEPTION_CONTINUE_EXECUTION; }
    if (ip == (uptr)probe1_insn) { ep->ContextRecord->Rip = (DWORD64)(uptr)probe1_fail; InterlockedIncrement(&g_probeFaults); return EXCEPTION_CONTINUE_EXECUTION; }
    return EXCEPTION_CONTINUE_SEARCH;
}
int probe_faults() { return (int)g_probeFaults; }
static bool g_vehOk;
bool rd(void* dst, uptr src, size_t n) {
    if (src < 0x10000 || src > 0x7ffffffeffffull || !g_vehOk) {
        if (!g_vehOk && src >= 0x10000) {
            SIZE_T got = 0;
            if (ReadProcessMemory(GetCurrentProcess(), (const void*)src, dst, n, &got) && got == n) return true;
        }
        memset(dst, 0, n); return false;
    }
    u8* d = (u8*)dst;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) if (!probe8((u64*)(d + i), src + i)) { memset(dst, 0, n); return false; }
    for (; i < n; i++) if (!probe1(d + i, src + i)) { memset(dst, 0, n); return false; }
    return true;
}
bool readable(uptr a, size_t n) { u8 b; return rd(&b, a, 1) && (n <= 1 || rd(&b, a + n - 1, 1)); }
u32 rdd(uptr a) { u32 v = 0; rd(&v, a, 4); return v; }
u64 rdq(uptr a) { u64 v = 0; rd(&v, a, 8); return v; }
u16 rdw(uptr a) { u16 v = 0; rd(&v, a, 2); return v; }
u8 rdb(uptr a) { u8 v = 0; rd(&v, a, 1); return v; }
float rdf(uptr a) { float v = 0; rd(&v, a, 4); return v; }
// C-String sicher lesen (UTF-8), hoechstens cap-1 Zeichen; false, wenn nicht lesbar
bool rdstr(uptr a, char* out, int cap) {
    out[0] = 0;
    if (!a) return false;
    int i = 0;
    for (; i < cap - 1; i++) {
        u8 c;
        if (!rd(&c, a + i, 1)) { out[i] = 0; return i > 0; }
        if (!c) break;
        out[i] = (char)c;
    }
    out[i] = 0;
    return true;
}

// ================================================================ Pfade
static bool dir_writable(const WCHAR* dir) {
    CreateDirectoryW(dir, 0);
    WCHAR t[600]; wcopy(t, dir, 600); wcat(t, L"schreibtest.tmp", 600);
    HANDLE h = CreateFileW(t, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h); DeleteFileW(t);
    return true;
}
void paths_init() {
    GetModuleFileNameW(0, g_gameDir, 500);
    size_t n = wlen(g_gameDir);
    while (n && g_gameDir[n - 1] != L'\\' && g_gameDir[n - 1] != L'/') n--;
    g_gameDir[n] = 0;
    wcopy(g_binDir, g_gameDir, 520); wcat(g_binDir, L"KOF98Access\\", 520);
    wcopy(g_modDir, g_binDir, 520);
    if (!dir_writable(g_modDir)) {
        WCHAR la[400];
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", la, 390)) {
            wcopy(g_modDir, la, 520); wcat(g_modDir, L"\\KOF98Access\\", 520);
            CreateDirectoryW(g_modDir, 0);
        }
    }
    WCHAR p[600]; wcopy(p, g_modDir, 600); wcat(p, L"Protokolle", 600); CreateDirectoryW(p, 0);
}

// ================================================================ Protokoll
static HANDLE g_log = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION g_logCs;
static bool g_logCsInit;
static void file_append(HANDLE h, const char* s, int n) { DWORD w; WriteFile(h, s, n, &w, 0); }

void log_init() {
    InitializeCriticalSection(&g_logCs); g_logCsInit = true;
    WCHAR p[600], q[600];
    wcopy(p, g_modDir, 600); wcat(p, L"KOF98Access.log", 600);
    wcopy(q, g_modDir, 600); wcat(q, L"KOF98Access_vorher.log", 600);
    MoveFileExW(p, q, MOVEFILE_REPLACE_EXISTING);
    g_log = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}
static void stamp(char* b, int cap) {
    SYSTEMTIME t; GetLocalTime(&t);
    fmt(b, cap, "%02u:%02u:%02u.%03u ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
}
void logf(const char* f, ...) {
    if (g_log == INVALID_HANDLE_VALUE) return;
    char buf[2048]; stamp(buf, 32); int k = (int)strlen(buf);
    va_list ap; va_start(ap, f); int r = fmt_v(buf + k, sizeof(buf) - k - 3, f, ap); va_end(ap);
    int n = k + r; if (n > (int)sizeof(buf) - 3) n = sizeof(buf) - 3;
    buf[n++] = '\r'; buf[n++] = '\n';
    if (g_logCsInit) EnterCriticalSection(&g_logCs);
    file_append(g_log, buf, n);
    if (g_logCsInit) LeaveCriticalSection(&g_logCs);
}
void log_flush() { if (g_log != INVALID_HANDLE_VALUE) FlushFileBuffers(g_log); }

void plog_raw(const char* proto, const char* text) {
    if (!g_logCsInit) return;
    SYSTEMTIME t; GetLocalTime(&t);
    char name[128]; fmt(name, sizeof(name), "Protokolle\\%s_%04u-%02u-%02u.txt", proto, t.wYear, t.wMonth, t.wDay);
    WCHAR* wn = utf8_to_w(name);
    WCHAR p[700]; wcopy(p, g_modDir, 700); wcat(p, wn, 700); mem_free(wn);
    EnterCriticalSection(&g_logCs);
    HANDLE h = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) {
        SetFilePointer(h, 0, 0, FILE_END);
        char st[32]; stamp(st, sizeof(st));
        file_append(h, st, (int)strlen(st));
        file_append(h, text, (int)strlen(text));
        file_append(h, "\r\n", 2);
        CloseHandle(h);
    }
    LeaveCriticalSection(&g_logCs);
}
void plog(const char* proto, const char* f, ...) {
    char* buf = (char*)mem_alloc(8192);
    va_list ap; va_start(ap, f); fmt_v(buf, 8192, f, ap); va_end(ap);
    plog_raw(proto, buf);
    mem_free(buf);
}

// ================================================================ Einstellungen (INI)
void settings_defaults(Settings* s) {
    memset(s, 0, sizeof(*s));
    s->modLang = 0; s->rate = 0; s->volume = 100;
    s->duckSpeech = 1; s->duckTones = 0; s->duckLevel = 60;
    s->readTexts = 1; s->readDescNames = 1; s->readInBattle = 0;
    s->menuTones = 1; s->toneVolume = 70;
    s->oppTone = 1; s->oppToneVol = 100; s->sideSwitch = 1; s->lowHealth = 1; s->oppWeak = 1;
    s->roundInfo = 1; s->meterInfo = 1; s->fightStartTone = 1; s->playerSide = 0;
    s->padMenuButton = 1; s->padL3Status = 1; s->padR3Repeat = 1;
    s->ctrlStops = 1; s->verbose = 0; s->menuEveryStart = 0;   // neue Installationen: ausfuehrliches Protokoll aus
    s->firstStartDone = 0; s->menuVersion = 0; s->controlsMode = 1; s->controlsShown = 0;
    s->output = 0;
    s->readSelect = 1; s->powerInfo = 1; s->projWarn = 1; s->teamInfo = 1; s->readArcade = 1;
    s->selectVol = s->sideVol = s->projVol = s->fightVol = s->lowVol = s->weakVol = s->roundVol = s->powerVol = 100;
    s->sceneEnabled = 0; s->scenePad = 1; s->sceneKey = 0; s->sceneAutoUpdate = 1;
}
struct IniKey { const char* key; int* val; };
static IniKey* ini_keys(int* n) {
    static IniKey k[] = {
        {"ModLang", &S.modLang}, {"Rate", &S.rate}, {"Volume", &S.volume},
        {"DuckSpeech", &S.duckSpeech}, {"DuckTones", &S.duckTones}, {"DuckLevel", &S.duckLevel},
        {"ReadTexts", &S.readTexts}, {"ReadDescNames", &S.readDescNames}, {"ReadInBattle", &S.readInBattle},
        {"MenuTones", &S.menuTones}, {"ToneVolume", &S.toneVolume},
        {"OpponentTone", &S.oppTone}, {"OpponentToneVolume", &S.oppToneVol}, {"SideSwitch", &S.sideSwitch},
        {"LowHealth", &S.lowHealth}, {"OpponentWeak", &S.oppWeak}, {"RoundInfo", &S.roundInfo},
        {"MeterInfo", &S.meterInfo}, {"FightStartTone", &S.fightStartTone}, {"PlayerSide", &S.playerSide},
        {"PadMenuButton", &S.padMenuButton}, {"PadL3Status", &S.padL3Status}, {"PadR3Repeat", &S.padR3Repeat},
        {"CtrlStopsSpeech", &S.ctrlStops}, {"VerboseLog", &S.verbose},
        {"MenuEveryStart", &S.menuEveryStart}, {"FirstStartDone", &S.firstStartDone},
        {"MenuVersion", &S.menuVersion}, {"ControlsMode", &S.controlsMode}, {"ControlsShown", &S.controlsShown},
        {"Output", &S.output},
        {"ReadSelect", &S.readSelect}, {"PowerInfo", &S.powerInfo}, {"ProjectileWarning", &S.projWarn}, {"TeamInfo", &S.teamInfo},
        {"ReadArcadeTexts", &S.readArcade}, {"SelectVolume", &S.selectVol}, {"SideSwitchVolume", &S.sideVol}, {"ProjectileVolume", &S.projVol},
        {"FightStartVolume", &S.fightVol}, {"LowHealthVolume", &S.lowVol}, {"OpponentWeakVolume", &S.weakVol}, {"RoundVolume", &S.roundVol}, {"PowerVolume", &S.powerVol},
        {"SceneDescription", &S.sceneEnabled}, {"ScenePad", &S.scenePad}, {"SceneKey", &S.sceneKey}, {"SceneAutoUpdate", &S.sceneAutoUpdate},
        {"SceneCount", &S.sceneCount}, {"SceneNoteShown", &S.sceneNoteShown},
    };
    *n = sizeof(k) / sizeof(k[0]);
    return k;
}
static void ini_path(WCHAR* p) { wcopy(p, g_modDir, 600); wcat(p, L"KOF98Access.ini", 600); }

void settings_load() {
    settings_defaults(&S);
    WCHAR p[600]; ini_path(p);
    HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) { logf("Keine INI gefunden, Standardwerte."); return; }
    DWORD sz = GetFileSize(h, 0);
    if (sz > 200000) sz = 200000;
    char* buf = (char*)mem_alloc(sz + 2);
    DWORD rd_ = 0; ReadFile(h, buf, sz, &rd_, 0); CloseHandle(h);
    buf[rd_] = 0;
    char* s = buf;
    if ((u8)s[0] == 0xEF && (u8)s[1] == 0xBB && (u8)s[2] == 0xBF) s += 3;
    int nk; IniKey* keys = ini_keys(&nk);
    while (*s) {
        char* e = s; while (*e && *e != '\n' && *e != '\r') e++;
        char save = *e; *e = 0;
        char* eq = s; while (*eq && *eq != '=') eq++;
        if (*eq == '=' && *s != ';' && *s != '[') {
            *eq = 0; const char* k = s; const char* v = eq + 1;
            bool found = false;
            for (int i = 0; i < nk; i++) if (str_icmp(k, keys[i].key) == 0) { *keys[i].val = str_to_int(v, *keys[i].val); found = true; }
            if (!found) {
                // Stimmen: Voice<Sprache> und Voice<Sprache>OneCore (Sprache: En, De, Pt, Es, Ja, Zh)
                static const char* const LN[LANG_COUNT] = {"En", "De", "Pt", "Es", "Ja", "Zh"};
                for (int l = 0; l < LANG_COUNT; l++) for (int o = 0; o < 2; o++) {
                    char kk[32]; fmt(kk, sizeof(kk), "Voice%s%s", LN[l], o ? "OneCore" : "");
                    if (str_icmp(k, kk) == 0) { char* dst = S.voices[l][o]; int i = 0; for (; v[i] && i < 159; i++) dst[i] = v[i]; dst[i] = 0; }
                }
            }
        }
        *e = save;
        s = e; while (*s == '\r' || *s == '\n') s++;
    }
    mem_free(buf);
    S.rate = clampi(S.rate, -10, 10); S.volume = clampi(S.volume, 0, 100);
    S.duckLevel = clampi(S.duckLevel, 10, 90); S.toneVolume = clampi(S.toneVolume, 0, 100);
    S.modLang = clampi(S.modLang, 0, 2); S.padMenuButton = clampi(S.padMenuButton, 0, 2);
    S.output = clampi(S.output, 0, 2); S.oppToneVol = clampi(S.oppToneVol, 0, 200);
    S.sideSwitch = clampi(S.sideSwitch, 0, 2); S.playerSide = clampi(S.playerSide, 0, 2);
    S.controlsMode = clampi(S.controlsMode, 0, 2); S.scenePad = clampi(S.scenePad, 0, 1); S.sceneKey = clampi(S.sceneKey, 0, 2);
    int* vols[] = {&S.selectVol, &S.sideVol, &S.projVol, &S.fightVol, &S.lowVol, &S.weakVol, &S.roundVol, &S.powerVol};
    for (int* v : vols) *v = clampi(*v, 0, 200);
    logf("Einstellungen geladen.");
}
void settings_save() {
    Str o; o.init();
    o.add("; KOF98Access Einstellungen\r\n[KOF98Access]\r\n");
    int nk; IniKey* keys = ini_keys(&nk);
    for (int i = 0; i < nk; i++) o.addf("%s=%d\r\n", keys[i].key, *keys[i].val);
    {
        static const char* const LN[LANG_COUNT] = {"En", "De", "Pt", "Es", "Ja", "Zh"};
        for (int l = 0; l < LANG_COUNT; l++) for (int oc = 0; oc < 2; oc++) o.addf("Voice%s%s=%s\r\n", LN[l], oc ? "OneCore" : "", S.voices[l][oc]);
    }
    WCHAR p[600]; ini_path(p);
    HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, o.c(), o.n, &w, 0); CloseHandle(h); }
    else logf("INI konnte nicht geschrieben werden (Fehler %u).", (unsigned)GetLastError());
    o.free_();
}

// ================================================================ IAT-Hooks (64 Bit)
static void* patch_iat(uptr base, const char* dll, const char* func, void* repl) {
    uptr nt = base + rdd(base + 0x3c);
    u16 magic = rdw(nt + 24);
    u32 impRva = magic == 0x20b ? rdd(nt + 24 + 112 + 8) : rdd(nt + 24 + 96 + 8);
    if (!impRva) return 0;
    for (IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*)(base + impRva); d->Name; d++) {
        const char* name = (const char*)(base + d->Name);
        if (str_icmp(name, dll) != 0) continue;
        uptr* thunk = (uptr*)(base + d->FirstThunk);
        uptr* orig = (uptr*)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        for (int i = 0; orig[i]; i++) {
            if (orig[i] >> 63) continue;   // Import ueber Ordinal
            if (str_cmp((const char*)(base + (orig[i] & 0x7fffffff) + 2), func) != 0) continue;
            void* old = (void*)thunk[i];
            DWORD op;
            VirtualProtect(&thunk[i], sizeof(uptr), PAGE_READWRITE, &op);
            thunk[i] = (uptr)repl;
            VirtualProtect(&thunk[i], sizeof(uptr), op, &op);
            return old;
        }
    }
    return 0;
}

void* iat_hook(const char* dll, const char* func, void* repl) { return patch_iat(g_exeBase, dll, func, repl); }

typedef BOOL(WINAPI* PeekMessageA_t)(MSG*, HWND, UINT, UINT, UINT);
typedef HWND(WINAPI* CreateWindowExA_t)(DWORD, const char*, const char*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);
static PeekMessageA_t o_PeekMessageA;
static CreateWindowExA_t o_CreateWindowExA;
static bool g_inTick;
static u64 g_lastTick;
static bool g_firstWindow;
static u64 g_gameWndAt;
static bool g_ticked;
extern HWND g_setupWnd;
void setup_window_destroy();

static u64 g_altF4At; static bool g_closeSeen;
static void watch_msg(const MSG* m) {
    if (g_shutdown || !m) return;
    if (m->message == WM_QUIT) core_shutdown("WM_QUIT");
    else if (m->message == WM_ENDSESSION && m->wParam) core_shutdown("WM_ENDSESSION");
    else if (m->hwnd && m->hwnd == g_gameWnd) {
        // WM_CLOSE und SC_CLOSE sind nur ein Wunsch (Rueckfrage moeglich): Lautstaerken herstellen, Mod laeuft weiter
        if (m->message == WM_CLOSE || (m->message == WM_SYSCOMMAND && (m->wParam & 0xFFF0) == SC_CLOSE)) {
            g_closeSeen = true; logf("Schliessen angefordert (%s).", m->message == WM_CLOSE ? "WM_CLOSE" : "SC_CLOSE");
            duck_restore_all(); log_flush();
        } else if (m->message == WM_DESTROY) core_shutdown("WM_DESTROY");
    }
}


// Absicherung des Takts: Ausnahmen im Mod werden gezaehlt; zu viele -> Pause
static int g_tickErrors;
static u64 g_tickErrWindow, g_tickPauseUntil;

static BOOL WINAPI hk_PeekMessageA(MSG* m, HWND h, UINT a, UINT b, UINT r) {
    // Ersatz: kommt 3 s nach dem Spielfenster kein Takt, den Thread uebernehmen, der PeekMessageA ruft
    if (!g_shutdown && !g_ticked && g_gameWnd && now_ms() - g_gameWndAt > 3000 && GetCurrentThreadId() != g_mainThread) {
        logf("Kein Takt im Fensterthread %u - Takt jetzt ueber Thread %u.", (unsigned)g_mainThread, (unsigned)GetCurrentThreadId());
        g_mainThread = GetCurrentThreadId(); g_gameWndAt = now_ms();
    }
    if (!g_shutdown && !g_inTick && g_mainThread && GetCurrentThreadId() == g_mainThread) {
        if (!g_ticked) { g_ticked = true; logf("Erster Mod-Takt im Thread %u.", (unsigned)g_mainThread); }
        u64 t = now_ms();
        if (t - g_lastTick >= 10 && t >= g_tickPauseUntil) {
            g_lastTick = t; g_inTick = true;
            core_tick();
            g_inTick = false;
        }
    }
    BOOL ok = o_PeekMessageA(m, h, a, b, r);
    if (ok && (r & PM_REMOVE)) watch_msg(m);
    return ok;
}

static void before_first_window() {
    speech_start();
    bool show = !S.firstStartDone || S.menuEveryStart || S.menuVersion < MENU_VERSION;
    logf("Erststart-Pruefung: FirstStartDone=%d MenuEveryStart=%d MenuVersion=%d -> %s",
         S.firstStartDone, S.menuEveryStart, S.menuVersion, show ? "Mod-Menue vor dem Spiel" : "direkt ins Spiel");
    if (show) modmenu_run(true);
}

static HWND WINAPI hk_CreateWindowExA(DWORD ex, const char* cls, const char* title, DWORD style, int x, int y, int w, int h,
                                      HWND parent, HMENU menu, HINSTANCE inst, void* param) {
    char cname[128] = "?";
    if ((uptr)cls < 0x10000) fmt(cname, sizeof(cname), "#%u", (unsigned)(uptr)cls);
    else fmt(cname, sizeof(cname), "%s", cls);
    if (!g_firstWindow && !g_shutdown && !(style & WS_CHILD)) {
        g_firstWindow = true;
        before_first_window();
    }
    HWND r = o_CreateWindowExA(ex, cls, title, style, x, y, w, h, parent, menu, inst, param);
    logf("Fenster erstellt: Klasse %s, Stil %x, Eltern %p -> %p (Thread %u)", cname, (unsigned)style, parent, r, (unsigned)GetCurrentThreadId());
    if (r && !g_gameWnd && !(style & WS_CHILD)) {
        g_gameWnd = r; g_mainThread = GetCurrentThreadId(); g_gameWndAt = now_ms();
        logf("Spielfenster erkannt, Takt ueber PeekMessageA im Thread %u.", (unsigned)g_mainThread);
        if (g_setupWnd) setup_window_destroy();
    }
    return r;
}

static void install_hooks() {
    uptr b = g_exeBase;
    o_PeekMessageA = (PeekMessageA_t)patch_iat(b, "USER32.dll", "PeekMessageA", (void*)hk_PeekMessageA);
    o_CreateWindowExA = (CreateWindowExA_t)patch_iat(b, "USER32.dll", "CreateWindowExA", (void*)hk_CreateWindowExA);
    logf("Hooks: PeekMessageA %s, CreateWindowExA %s", o_PeekMessageA ? "ok" : "FEHLT", o_CreateWindowExA ? "ok" : "FEHLT");
    if (!o_PeekMessageA) logf("WARNUNG: Ohne PeekMessageA-Hook kein Mod-Takt.");
}

int game_pad_polls() { return (int)g_gamePolls; }

// ================================================================ Takt
static u64 g_backDown;
static bool g_backUsed;
static u64 g_l3Down, g_r3Down;
static bool g_chordUsed;

static bool foreground_is_ours() {
    HWND f = GetForegroundWindow();
    if (!f) return false;
    DWORD pid = 0; GetWindowThreadProcessId(f, &pid);
    return pid == GetCurrentProcessId();
}

static void update_pad_mask() {
    WORD m = 0;
    if (S.padMenuButton == 2) m |= XINPUT_GAMEPAD_BACK;
    if (S.padL3Status) m |= XINPUT_GAMEPAD_LEFT_THUMB;
    if (S.padR3Repeat || S.padMenuButton == 1) m |= XINPUT_GAMEPAD_RIGHT_THUMB;
    if (S.sceneEnabled && S.scenePad) m |= XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    m |= scene_pad_mask();
    g_padMask = m;
}

void core_tick() {
    if (g_shutdown) return;
    input_update();
    speech_poll();
    update_pad_mask();
    bool fg = foreground_is_ours();
    u64 t = now_ms();
    if (g_gameWnd && !IsWindow(g_gameWnd)) { core_shutdown("Spielfenster geschlossen"); return; }
    // Alt+F4 beendet das Spiel in jeder Lage: reagiert das Spiel nicht selbst, WM_CLOSE nachreichen
    if (fg && key_pressed(VK_F4) && alt_down()) { g_altF4At = t; g_closeSeen = false; }
    if (g_altF4At && (g_closeSeen || t - g_altF4At > 400)) {
        if (!g_closeSeen && g_gameWnd) { logf("Alt+F4: WM_CLOSE an das Spielfenster."); PostMessageW(g_gameWnd, WM_CLOSE, 0, 0); }
        g_altF4At = 0;
    }
    if (scene_tick(fg)) { g_l3Down = g_r3Down = 0; g_chordUsed = true; return; }

    if (fg) {
        bool ctrl = ctrl_down(), shift = shift_down(), alt = alt_down();
        // Strg allein: Sprache stoppen
        if (S.ctrlStops && key_pressed(VK_CONTROL) && !shift && !alt) speech_silence();
        if (key_pressed(VK_F11) && !ctrl && !alt && !shift) { modmenu_run(false); return; }
        if (key_pressed(VK_F9) && !alt) speech_repeat();
        if (key_pressed(VK_F10) && !alt) speech_silence();
        if (key_pressed(VK_F2) && !alt) game_read_screen();
        if (key_pressed(VK_F3) && !alt) game_repeat_menu();
        if (key_pressed(VK_F4) && !alt) game_keyhelp();            // nicht Alt+F4
        if (key_pressed(VK_F5) && !alt && !shift) game_status();
        if (key_pressed(VK_F12) && !alt) game_mark(ctrl);
        if (key_pressed(VK_F7) && !alt && !ctrl) {
            int r = S.rate + (shift ? -1 : 1);
            if (r >= -10 && r <= 10) { S.rate = r; speech_apply_settings(); settings_save(); }
            char b[64]; fmt(b, sizeof(b), "%s %d", tr("Tempo", "Rate"), S.rate); speak(b, true);
        }
    }

    if (!fg) {
        g_backDown = 0; g_l3Down = g_r3Down = 0; g_chordUsed = false;
        game_tick();
        return;
    }
    WORD down = pad_buttons(), rel = pad_released();
    bool back = (down & XINPUT_GAMEPAD_BACK) != 0;
    bool l3 = (down & XINPUT_GAMEPAD_LEFT_THUMB) != 0, r3 = (down & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;

    // Mod-Menue am Controller
    if (S.padMenuButton == 1) {
        // Ansicht + R3 zusammen (Ansicht geht weiter an das Spiel, R3 nicht)
        if (back && r3 && !g_chordUsed) {
            g_chordUsed = true; g_r3Down = 0;
            modmenu_run(false);
            return;
        }
    } else if (S.padMenuButton == 2) {
        if (back) {
            if (!g_backDown) { g_backDown = t; g_backUsed = false; }
            else if (!g_backUsed && t - g_backDown >= 700) {
                g_backUsed = true;
                modmenu_run(false);
                g_backDown = 0;
                return;
            }
        } else if (g_backDown) {
            if (!g_backUsed) g_injectBackUntil = t + 90;   // kurzer Druck gehoert dem Spiel
            g_backDown = 0;
        }
    }
    if (scene_chord_busy() || (l3 && r3)) { g_l3Down = g_r3Down = 0; g_chordUsed = true; }
    if (!r3 && !back && !l3 && !scene_chord_busy()) g_chordUsed = false;

    // L3 und R3: Entscheidung erst beim Loslassen
    if (l3 && !g_l3Down && !g_chordUsed) g_l3Down = t;
    if (r3 && !g_r3Down && !g_chordUsed) g_r3Down = t;
    if ((rel & XINPUT_GAMEPAD_LEFT_THUMB) && g_l3Down) { if (S.padL3Status) game_status(); g_l3Down = 0; }
    if ((rel & XINPUT_GAMEPAD_RIGHT_THUMB) && g_r3Down) { if (S.padR3Repeat && !g_chordUsed && !back) speech_repeat(); g_r3Down = 0; }
    if (g_chordUsed) g_r3Down = 0;

    game_tick();

    // Nach einem Update mit neuen Eintraegen das Menue einmal zeigen
    if (S.firstStartDone && S.menuVersion < MENU_VERSION && g_gameWnd) {
        static u64 shownAt;
        if (!shownAt) shownAt = t;
        else if (shownAt != ~0ull && t - shownAt > 4000 && !battle_online()) { shownAt = ~0ull; modmenu_run(false); }
    }
}

void core_shutdown(const char* why) {
    if (g_shutdown) return;
    g_shutdown = true;
    logf("Spiel wird beendet (%s). Mod stoppt.", why);
    game_on_shutdown();
    duck_restore_all();
    scene_shutdown();
    speech_stop_server();
    log_flush();
}

// ================================================================ Einstieg
static bool is_game_process() {
    WCHAR p[520]; GetModuleFileNameW(0, p, 500);
    char* u = w_to_utf8(p);
    str_lower_ascii(u);
    bool r = str_ends(u, "\\kingoffighters98um_x64.exe") || str_ends(u, "/kingoffighters98um_x64.exe");
    mem_free(u);
    return r;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = (HMODULE)h;
        DisableThreadLibraryCalls(h);
        if (!is_game_process()) return 1;   // in fremden Prozessen nur weiterleiten
        g_isGame = true;
        g_exeBase = (uptr)GetModuleHandleW(0);
        g_vehOk = AddVectoredExceptionHandler(1, probe_veh) != 0;
        paths_init();
        log_init();
        SYSTEMTIME t; GetLocalTime(&t);
        logf("%s %s gestartet am %02u.%02u.%04u", MOD_NAME, MOD_VERSION, t.wDay, t.wMonth, t.wYear);
        u32 ts = rdd(g_exeBase + rdd(g_exeBase + 0x3c) + 8);
        g_exeKnown = ts == EXPECTED_TIMESTAMP && g_exeBase == 0x140000000ull;
        logf("KingOfFighters98UM_x64.exe Basis %p, Zeitstempel %x (%s)", (void*)g_exeBase, ts,
             g_exeKnown ? "bekannte Version" : "UNBEKANNTE Version - Spielanbindung abgeschaltet, nur Mod-Menue und Sprache");
        logf("Leseschutz (Vektor-Ausnahmehandler): %s", g_vehOk ? "aktiv" : "FEHLT, Lesen ueber ReadProcessMemory");
        {
            char* d = w_to_utf8(g_modDir); logf("Datenordner: %s", d); mem_free(d);
        }
        settings_load();
        input_init();
        game_init();
        install_hooks();
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_isGame && !g_shutdown) {
            g_shutdown = true;
            logf("DLL wird entladen.");
            log_flush();
        }
    }
    return 1;
}
