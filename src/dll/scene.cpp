// Szenenbeschreibung auf Abruf (On Demand Scene Description).
// Bild aufnehmen, Spiel anhalten, Bild vom Hilfsprogramm KOF98AccessScene.exe (Quelltext src/Scene, aus SFRLD-Access) beschreiben
// lassen und die Saetze vorlesen. Download, Lizenz, gemeinsamer Ordner und KI-Aufruf liegen im Hilfsprogramm (Zeilenprotokoll, siehe
// src/Scene/Program.cs).
// Bildquelle: Bildschirminhalt des Spielfensters (GDI), hoechstens 1024 Punkte breit.
#include "mod.h"

struct Model { char id[48], name[96], descDe[300], descEn[300], license[120], sumDe[600], sumEn[600], url[300], source[200]; i64 missing, total, memMb; bool installed, accepted; };
static Vec<Model> g_models, g_building;
static char g_selected[48]; static bool g_ready; static Str g_root; static i64 g_free = -1, g_used, g_old; static bool g_empty = true;
static bool g_installing; static int g_percent, g_announced;
static char g_updateId[48]; static i64 g_updateBytes;

static HANDLE g_proc, g_in;
static CRITICAL_SECTION g_cs; static bool g_csInit;
static Vec<char*> g_inbox;
static u32 g_stateSeq, g_licSeq, g_drvSeq, g_failSeq, g_updSeq;
static char g_failCode[32], g_failOp[32], g_updState[16];
static Str g_licText, g_drives;
static bool g_menuTest, g_inMenu;

// ------------------------------------------------------------ Hilfen
static int b64v(char c) { return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; }
static void b64_dec(const char* s, Str* o) {
    o->clear(); u32 acc = 0; int bits = 0;
    for (; *s; s++) { int v = b64v(*s); if (v < 0) continue; acc = (acc << 6) | (u32)v; bits += 6; if (bits >= 8) { bits -= 8; o->addc((char)((acc >> bits) & 0xFF)); } }
}
static void b64_to(const char* s, char* out, int cap) { Str o; o.init(); b64_dec(s, &o); int n = o.n < cap - 1 ? o.n : cap - 1; if (n > 0) memcpy(out, o.p, n); out[n] = 0; o.free_(); }
static i64 num64(const char* s) { bool neg = *s == '-'; if (neg) s++; i64 v = 0; while (is_digit(*s)) v = v * 10 + (*s++ - '0'); return neg ? -v : v; }
static void size_text(i64 b, char* out, int cap) {
    if (b < 0) { fmt(out, cap, "%s", tr("unbekannt viel", "an unknown amount")); return; }
    if (b >= 1000000000LL) { int t = (int)((b + 50000000LL) / 100000000LL); fmt(out, cap, tr("%d,%d Gigabyte", "%d.%d gigabytes"), t / 10, t % 10); }
    else fmt(out, cap, tr("%d Megabyte", "%d megabytes"), (int)((b + 999999) / 1000000));
}
static const char* sz(i64 b) { static char s[6][48]; static int k; k = (k + 1) % 6; size_text(b, s[k], 48); return s[k]; }
static bool de() { return mod_lang() == LANG_DE; }
static Model* find(const char* id) { for (int i = 0; i < g_models.n; i++) if (str_cmp(g_models[i].id, id) == 0) return &g_models[i]; return 0; }
static const char* reason(const char* c) {
    if (!str_cmp(c, "net")) return tr("Keine Verbindung zur Download-Quelle. Bitte die Internetverbindung prüfen. Schon geladene Teile bleiben erhalten.", "No connection to the download source. Please check your internet connection. Parts already downloaded are kept.");
    if (!str_cmp(c, "space")) return tr("Auf dem Laufwerk ist nicht genug Platz frei.", "There is not enough free space on the drive.");
    if (!str_cmp(c, "disk")) return tr("Der gemeinsame Ordner lässt sich nicht beschreiben, oder eine Datei ist in Benutzung.", "The shared folder cannot be written, or a file is in use.");
    if (!str_cmp(c, "hash")) return tr("Eine Datei ist beschädigt, ihre Prüfsumme stimmt nicht. Bitte noch einmal versuchen.", "A file is damaged, its checksum does not match. Please try again.");
    if (!str_cmp(c, "busy")) return tr("Die KI ist gerade beschäftigt, oder ein anderer Mod lädt gerade. Bitte später noch einmal versuchen.", "The AI is busy, or another mod is downloading. Please try again later.");
    if (!str_cmp(c, "os")) return tr("Die KI braucht ein 64-Bit-Windows.", "The AI needs 64-bit Windows.");
    if (!str_cmp(c, "selftest")) return tr("Der Selbsttest mit dem Testbild ist fehlgeschlagen.", "The self-test with the test picture failed.");
    if (!str_cmp(c, "timeout")) return tr("Die KI hat nicht rechtzeitig geantwortet.", "The AI did not answer in time.");
    if (!str_cmp(c, "start")) return tr("Das KI-Programm ist abgestürzt oder startet nicht.", "The AI program crashed or does not start.");
    if (!str_cmp(c, "missing") || !str_cmp(c, "license")) return tr("Die KI ist nicht installiert. Bitte im Mod-Menü die Szenenbeschreibung einschalten.", "The AI is not installed. Please turn on scene description in the mod menu.");
    if (!str_cmp(c, "catalog")) return tr("Der Modell-Katalog ist nicht lesbar. Bitte den Mod neu installieren.", "The model catalog cannot be read. Please reinstall the mod.");
    return tr("Unerwarteter Fehler. Einzelheiten stehen im Protokoll.", "Unexpected error. Details are in the log.");
}
void scene_key_text(Str* o) {
    if (S.scenePad == 0 && S.sceneKey == 2) { o->add(tr("Es ist keine Taste zum Beschreiben gewählt. ", "No key for describing is selected. ")); return; }
    o->add(tr("Szene beschreiben: ", "Describe the scene: "));
    if (S.sceneKey == 0) o->add(tr("Umschalt F11", "Shift F11"));
    if (S.sceneKey == 1) o->add(tr("Strg Umschalt F5", "Control Shift F5"));
    if (S.scenePad) { if (S.sceneKey != 2) o->add(tr(", am Controller ", ", on the controller ")); o->add(tr("LB, RB und beide Sticks zusammen drücken, bei PlayStation L1, R1, L3 und R3", "press LB, RB and both sticks together, L1, R1, L3 and R3 on PlayStation")); }
    o->add(". ");
}

// ------------------------------------------------------------ Hilfsprozess
static DWORD WINAPI reader(void* arg) {
    HANDLE h = (HANDLE)arg; Str acc; acc.init(); char buf[4096];
    for (;;) {
        DWORD n = 0;
        if (!ReadFile(h, buf, sizeof(buf), &n, 0) || !n) break;
        for (DWORD i = 0; i < n; i++) {
            if (buf[i] == '\n') {
                while (acc.n && acc.p[acc.n - 1] == '\r') acc.p[--acc.n] = 0;
                char* l = (char*)mem_alloc(acc.n + 1); memcpy(l, acc.c(), acc.n + 1);
                EnterCriticalSection(&g_cs); g_inbox.push(l); LeaveCriticalSection(&g_cs);
                acc.clear();
            } else acc.addc(buf[i]);
        }
    }
    acc.free_(); CloseHandle(h);
    char* l = (char*)mem_alloc(5); memcpy(l, "GONE", 5);
    EnterCriticalSection(&g_cs); g_inbox.push(l); LeaveCriticalSection(&g_cs);
    return 0;
}
static bool ensure() {
    if (g_proc && g_in) return true;
    if (!g_csInit) { g_csInit = true; InitializeCriticalSection(&g_cs); g_inbox.init(); g_models.init(); g_building.init(); g_root.init(); g_licText.init(); g_drives.init(); }
    WCHAR exe[600]; wcopy(exe, g_binDir, 600); wcat(exe, L"KOF98AccessScene.exe", 600);
    if (GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES) { logf("KOF98AccessScene.exe fehlt."); return false; }
    SECURITY_ATTRIBUTES sa = {sizeof(sa), 0, 1};
    HANDLE inR = 0, inW = 0, outR = 0, outW = 0;
    if (!CreatePipe(&inR, &inW, &sa, 0) || !CreatePipe(&outR, &outW, &sa, 0)) return false;
    SetHandleInformation(inW, HANDLE_FLAG_INHERIT, 0); SetHandleInformation(outR, HANDLE_FLAG_INHERIT, 0);
    char args[64]; fmt(args, sizeof(args), "\" %u KOF98Access", (unsigned)GetCurrentProcessId());
    WCHAR* wa = utf8_to_w(args); WCHAR cmd[800]; wcopy(cmd, L"\"", 800); wcat(cmd, exe, 800); wcat(cmd, wa, 800); mem_free(wa);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, 0);
    STARTUPINFOW si; memset(&si, 0, sizeof(si)); si.cb = sizeof(si); si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = inR; si.hStdOutput = outW; si.hStdError = nul;
    PROCESS_INFORMATION pi; memset(&pi, 0, sizeof(pi));
    BOOL ok = CreateProcessW(exe, cmd, 0, 0, 1, CREATE_NO_WINDOW, 0, g_binDir, &si, &pi);
    CloseHandle(inR); CloseHandle(outW); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) { logf("Szenen-Hilfsprogramm startet nicht (Fehler %u).", (unsigned)GetLastError()); CloseHandle(inW); CloseHandle(outR); return false; }
    CloseHandle(pi.hThread); g_proc = pi.hProcess; g_in = inW;
    CreateThread(0, 0, reader, (void*)outR, 0, 0);
    logf("Szenen-Hilfsprogramm gestartet (PID %u).", (unsigned)pi.dwProcessId);
    return true;
}
static void gone();
static void send(const char* f, ...) {
    if (!ensure()) return;
    char* b = (char*)mem_alloc(4096); va_list ap; va_start(ap, f); int n = fmt_v(b, 4090, f, ap); va_end(ap);
    b[n++] = '\n'; DWORD w = 0;
    if (!WriteFile(g_in, b, n, &w, 0)) { logf("Szenen-Hilfsprogramm nimmt nichts an."); gone(); }
    mem_free(b);
}
void scene_shutdown() {
    if (g_in) { DWORD w; WriteFile(g_in, "quit\n", 5, &w, 0); CloseHandle(g_in); g_in = 0; }
    if (g_proc) { CloseHandle(g_proc); g_proc = 0; }
}
void scene_set_enabled(bool on) { S.sceneEnabled = on ? 1 : 0; if (modmenu_open()) modmenu_persist(&S.sceneEnabled); else settings_save(); }

// ------------------------------------------------------------ Beschreibung (Zustand)
static bool g_active; static int g_phase; static Str g_text; static bool g_stopped, g_toneAtEnd; static u64 g_since; static char g_pic[80];
static void prot(const char* what, i64 ms) { plog("szenenbild", "Bild %s, Modell %s, %s, %d ms, %s: %s", g_pic, g_selected, what, (int)ms, de() ? "de" : "en", g_text.c()); }
static void finish() {
    if (S.sceneCount < 3) { S.sceneCount++; settings_save(); speak(tr("Weiter mit beliebiger Taste.", "Continue with any key."), false); }
    else g_toneAtEnd = true;
}
static void failed(const char* code) {
    if (g_phase != 0) return;
    g_phase = 1; char w[64]; fmt(w, sizeof(w), "fehlgeschlagen (%s)", code); prot(w, (i64)(now_ms() - g_since));
    if (!str_cmp(code, "missing") || !str_cmp(code, "license") || !str_cmp(code, "hash")) {
        scene_set_enabled(false);
        speak(tr("Die KI-Dateien fehlen oder sind beschädigt. Die Szenenbeschreibung ist jetzt aus. Schalte sie im Mod-Menü wieder ein, dann wird nur das Fehlende geladen.",
                 "The AI files are missing or damaged. Scene description is now off. Turn it on again in the mod menu, then only what is missing is downloaded."), false);
    } else speak(reason(code), false);
    finish();
}
static void gone() {
    if (!g_proc) return;
    CloseHandle(g_proc); g_proc = 0; if (g_in) { CloseHandle(g_in); g_in = 0; }
    logf("Szenen-Hilfsprogramm beendet.");
    fmt(g_failCode, sizeof(g_failCode), "start"); g_failOp[0] = 0; g_failSeq++;
    if (g_installing) { g_installing = false; speak(tr("Der KI-Download wurde unterbrochen. Beim nächsten Einschalten geht er weiter.", "The AI download was interrupted. It continues the next time you turn the feature on."), false); }
    if (g_active) failed("start");
    g_menuTest = false;
}
static int split(char* l, char** f, int cap) { int n = 0; f[n++] = l; for (char* p = l; *p; p++) if (*p == '|') { *p = 0; if (n < cap) f[n++] = p + 1; } return n; }
static void handle(char* line) {
    if (str_starts(line, "DRIVES|")) { g_drives.set(line + 7); g_drvSeq++; return; }
    char* p[20]; for (int i = 0; i < 20; i++) p[i] = (char*)"";
    int n = split(line, p, 20); (void)n;
    if (!str_cmp(p[0], "READY")) logf("Szenen-Hilfsprogramm bereit, Katalog %s.", p[1]);
    else if (!str_cmp(p[0], "MODEL")) {
        Model* m = (Model*)mem_alloc(sizeof(Model)); memset(m, 0, sizeof(Model));
        fmt(m->id, sizeof(m->id), "%s", p[1]); b64_to(p[2], m->name, sizeof(m->name)); b64_to(p[3], m->descDe, sizeof(m->descDe)); b64_to(p[4], m->descEn, sizeof(m->descEn));
        m->missing = num64(p[5]); m->total = num64(p[6]); m->installed = p[7][0] == '1'; m->accepted = p[8][0] == '1';
        b64_to(p[9], m->license, sizeof(m->license)); b64_to(p[10], m->sumDe, sizeof(m->sumDe)); b64_to(p[11], m->sumEn, sizeof(m->sumEn));
        b64_to(p[12], m->url, sizeof(m->url)); b64_to(p[13], m->source, sizeof(m->source)); m->memMb = num64(p[14]);
        g_building.push(*m); mem_free(m);
    } else if (!str_cmp(p[0], "STATE")) {
        g_models.clear(); for (int i = 0; i < g_building.n; i++) g_models.push(g_building[i]); g_building.clear();
        fmt(g_selected, sizeof(g_selected), "%s", p[1]); g_ready = p[2][0] == '1'; b64_dec(p[3], &g_root);
        g_free = num64(p[4]); g_used = num64(p[5]); g_old = num64(p[6]); g_empty = p[7][0] == '1'; g_stateSeq++;
    } else if (!str_cmp(p[0], "LICENSE")) { b64_dec(p[2], &g_licText); g_licSeq++; }
    else if (!str_cmp(p[0], "PROG")) {
        g_installing = true; g_percent = str_to_int(p[2], 0);
        if (g_percent < 100 && g_percent / 25 > g_announced) { g_announced = g_percent / 25; char b[80]; fmt(b, sizeof(b), tr("KI-Download: %d Prozent.", "AI download: %d percent."), g_announced * 25); speak(b, false); }
    } else if (!str_cmp(p[0], "PHASE")) speak(tr("Download fertig. Ich teste die KI mit einem Testbild, das kann eine Minute dauern.", "Download complete. I am testing the AI with a test picture, this can take a minute."), false);
    else if (!str_cmp(p[0], "INSTALLED")) {
        g_installing = false; g_updateId[0] = 0; scene_set_enabled(true); logf("Szenenbeschreibung bereit, Modell %s.", p[1]);
        Str o; o.init(); o.add(tr("Szenenbeschreibung ist bereit. ", "Scene description is ready. ")); scene_key_text(&o); speak(o.c(), false); o.free_();
    } else if (!str_cmp(p[0], "DELETED")) {
        bool all = !str_cmp(p[1], "all"); if (all) scene_set_enabled(false);
        speak(all ? tr("Alle KI-Dateien sind gelöscht. Die Szenenbeschreibung ist aus.", "All AI files have been deleted. Scene description is off.") : tr("Alte Fassungen gelöscht.", "Old versions deleted."), false);
    } else if (!str_cmp(p[0], "SENT")) {
        Str s; s.init(); b64_dec(p[1], &s);
        if (g_menuTest) speak(s.c(), false);
        else if (g_active && g_phase == 0) { if (g_text.n) g_text.add(" "); g_text.add(s.c()); if (!g_stopped) speak(s.c(), false); }
        s.free_();
    } else if (!str_cmp(p[0], "DONE")) {
        if (g_menuTest) g_menuTest = false;
        else if (g_active && g_phase == 0) { g_phase = 1; char w[64]; fmt(w, sizeof(w), "Weg %s", p[2]); prot(w, num64(p[1])); finish(); }
    } else if (!str_cmp(p[0], "UPDATE")) {
        fmt(g_updState, sizeof(g_updState), "%s", p[1]); if (!str_cmp(p[1], "new")) { fmt(g_updateId, sizeof(g_updateId), "%s", p[2]); g_updateBytes = num64(p[3]); } g_updSeq++;
    } else if (!str_cmp(p[0], "FAIL")) {
        char d[300]; b64_to(p[3], d, sizeof(d)); logf("Szenenbeschreibung, Fehler bei %s (%s): %s", p[1], p[2], d);
        if (!str_cmp(p[1], "describe")) { if (g_active) failed(p[2]); }
        else if (!str_cmp(p[1], "testimage")) { g_menuTest = false; if (str_cmp(p[2], "cancel")) speak(reason(p[2]), true); }
        else if (!str_cmp(p[1], "install")) {
            g_installing = false;
            if (!str_cmp(p[2], "cancel")) speak(tr("Download abgebrochen. Beim nächsten Mal geht er an dieser Stelle weiter.", "Download cancelled. Next time it continues from this point."), false);
            else { Str o; o.init(); o.add(tr("Die KI ist nicht einsatzbereit. ", "The AI is not ready. ")); o.add(reason(p[2])); o.add(S.sceneEnabled ? tr(" Das bisherige Modell bleibt aktiv.", " The previous model stays active.") : tr(" Der Schalter bleibt aus.", " The switch stays off.")); speak(o.c(), false); o.free_(); }
        } else { fmt(g_failOp, sizeof(g_failOp), "%s", p[1]); fmt(g_failCode, sizeof(g_failCode), "%s", p[2]); g_failSeq++; }
    } else if (!str_cmp(p[0], "GONE")) gone();
}
void scene_pump() {
    if (g_csInit) for (;;) {
        char* l = 0; EnterCriticalSection(&g_cs); if (g_inbox.n) { l = g_inbox[0]; g_inbox.remove(0); } LeaveCriticalSection(&g_cs);
        if (!l) break;
        handle(l); mem_free(l);
    }
    // Einmal je Spielstart: Stand holen und hoechstens alle 7 Tage nach einer neuen Modellfassung sehen
    static bool asked; static u64 first; if (!first) first = now_ms();
    if (!asked && S.sceneEnabled && S.firstStartDone && now_ms() - first > 20000) { asked = true; if (ensure()) { send("status"); if (S.sceneAutoUpdate) send("check|0"); } }
}

// ------------------------------------------------------------ Einrichtung im Mod-Menue (Dialoge ueber menu_pick)
static bool wait_seq(u32* seq, u32 old, int ms) {
    u64 t0 = now_ms(); u32 f0 = g_failSeq;
    while (now_ms() - t0 < (u64)ms) {
        if (!modal_pump() || g_shutdown) return false;
        input_update(); speech_poll(); scene_pump();
        if (*seq != old) return true;
        if (g_failSeq != f0) { speak(reason(g_failCode), true); return false; }
        if (key_pressed(VK_ESCAPE) || (pad_pressed() & PB_B)) return false;
        Sleep(15);
    }
    speak(tr("Das Hilfsprogramm für die Szenenbeschreibung antwortet nicht.", "The helper program for scene description does not respond."), true);
    return false;
}
static bool refresh() {
    if (!ensure()) { speak(tr("Das Hilfsprogramm für die Szenenbeschreibung fehlt oder startet nicht. Bitte den Mod neu installieren.", "The helper program for scene description is missing or does not start. Please reinstall the mod."), true); return false; }
    u32 s = g_stateSeq; send("status"); return wait_seq(&g_stateSeq, s, 10000);
}
static void item(PickItem* it, const char* t, const char* h = "") { fmt(it->text, sizeof(it->text), "%s", t); fmt(it->help, sizeof(it->help), "%s", h ? h : ""); }
static void install(const char* id) {
    g_installing = true; g_percent = 0; g_announced = 0; send("install|%s", id);
    speak(tr("Der Download läuft. Du kannst das Menü schließen und spielen; der Mod meldet sich alle 25 Prozent und wenn alles bereit ist.",
             "The download is running. You can close the menu and play; the mod reports every 25 percent and when everything is ready."), true);
}
static void read_license(Model* m) {
    speak(tr("Ich hole den Lizenztext.", "Getting the license text."), true);
    u32 s = g_licSeq; send("license|%s", m->id);
    if (wait_seq(&g_licSeq, s, 30000)) speak(g_licText.c(), true, LANG_EN);
}
static bool use_installed(const char* id) {
    u32 s = g_stateSeq; send("select|%s", id); if (!wait_seq(&g_stateSeq, s, 10000)) return false;
    Model* m = find(id);
    if (!g_ready || !m || str_cmp(g_selected, id)) { speak(tr("Das Modell ließ sich nicht wählen.", "The model could not be selected."), true); return false; }
    scene_set_enabled(true);
    Str o; o.init(); o.addf(tr("%s ist aktiv. Die KI ist schon installiert und wird mitbenutzt. ", "%s is active. The AI is already installed and will be shared. "), m->name); scene_key_text(&o); speak(o.c(), true); o.free_();
    return true;
}
static bool ask_license(Model m) {   // true = angenommen
    char t[900]; fmt(t, sizeof(t), tr("Lizenz von %s: %s. %s", "License of %s: %s. %s"), m.name, m.license, de() ? m.sumDe : m.sumEn);
    PickItem it[4];
    item(&it[0], tr("Lizenz vorlesen", "Read the license aloud"), tr("Liest den vollständigen englischen Lizenztext vor. Strg stoppt.", "Reads the full license text. Control stops."));
    item(&it[1], tr("Lizenz im Browser öffnen", "Open the license in the browser"));
    item(&it[2], tr("Annehmen", "Accept"), tr("Nimmt die Lizenz für alle Mods an und macht weiter.", "Accepts the license for all mods and continues."));
    item(&it[3], tr("Ablehnen", "Decline"));
    int sel = 0;
    for (;;) {
        int r = menu_pick(t, it, 4, sel);
        t[0] = 0; sel = r;
        if (r == 0) read_license(&m);
        else if (r == 1) open_url(m.url);
        else if (r == 2) { send("accept|%s", m.id); return true; }
        else { if (r != -2) speak(tr("Lizenz abgelehnt, nichts geladen.", "License declined, nothing downloaded."), true); return false; }
    }
}
static bool choose_drive(i64 need) {   // true = weiter
    u32 s = g_drvSeq; char b[64]; fmt(b, sizeof(b), "drives|%lld", need); send("%s", b);
    if (!wait_seq(&g_drvSeq, s, 10000)) return false;
    PickItem it[14]; char names[12][8]; int n = 0;
    char* d = (char*)mem_alloc(g_drives.n + 1); memcpy(d, g_drives.c(), g_drives.n + 1);
    char* f[12]; int k = split(d, f, 12);
    for (int i = 0; i < k && n < 10; i++) {
        char* semi = f[i]; while (*semi && *semi != ';') semi++;
        if (*semi != ';' || semi == f[i]) continue;
        *semi = 0; if (g_root.n && f[i][0] == g_root.p[0]) continue;
        fmt(names[n], 8, "%s", f[i]); char t[120]; fmt(t, sizeof(t), tr("Laufwerk %c, %s frei", "Drive %c, %s free"), f[i][0], sz(num64(semi + 1) * 1048576LL));
        item(&it[n++], t, tr("Legt die KI-Dateien für alle Mods auf diesem Laufwerk ab, im Ordner Grybyx, SceneAI.", "Stores the AI files for all mods on this drive, in the folder Grybyx, SceneAI."));
    }
    mem_free(d);
    bool fits = g_free >= need;
    if (n == 0) {
        if (fits) return true;
        char t[300]; fmt(t, sizeof(t), tr("Nicht genug Platz. Gebraucht werden %s, frei sind %s, und kein anderes Laufwerk hat genug.", "Not enough space. %s are needed, %s are free, and no other drive has enough."), sz(need), sz(g_free)); speak(t, true); return false;
    }
    int usual = -1;
    if (fits) { usual = n; char t[120]; fmt(t, sizeof(t), tr("Trotzdem den üblichen Ort nehmen, %s frei", "Use the usual place anyway, %s free"), sz(g_free)); item(&it[n++], t, g_root.c()); }
    item(&it[n++], tr("Abbrechen", "Cancel"));
    char t[240]; fmt(t, sizeof(t), tr("Am üblichen Ort sind nur %s frei. Wohin sollen die KI-Dateien?", "Only %s are free in the usual place. Where should the AI files go?"), sz(g_free));
    int r = menu_pick(t, it, n, 0);
    if (r < 0 || r == n - 1) { if (r != -2) speak(tr("Abgebrochen.", "Cancelled."), true); return false; }
    if (r == usual) return true;
    s = g_stateSeq; send("drive|%s", names[r]); return wait_seq(&g_stateSeq, s, 10000);
}
static void pick(const char* id0) {
    char id[48]; fmt(id, sizeof(id), "%s", id0);
    Model* m = find(id); if (!m) return;
    if (m->installed) { if (!m->accepted && !ask_license(*m)) return; use_installed(id); return; }
    i64 need = m->missing + 400000000LL, want = need > 5000000000LL ? need : 5000000000LL;
    if (g_empty && g_free >= 0 && g_free < want) { if (!choose_drive(want)) return; m = find(id); if (!m) return; }
    else if (g_free >= 0 && g_free < need) {
        char t[200]; fmt(t, sizeof(t), tr("Nicht genug Platz. Gebraucht werden %s, frei sind %s.", "Not enough space. %s are needed, %s are free."), sz(need), sz(g_free)); speak(t, true); return;
    }
    char t[900]; fmt(t, sizeof(t), tr("%s mit dem KI-Programm llama.cpp herunterladen? Noch zu laden: %s, von huggingface.co und github.com, in den Ordner %s. Dort sind %s frei.",
        "Download %s with the AI program llama.cpp? Still to download: %s, from huggingface.co and github.com, into the folder %s. %s are free there."), m->name, sz(m->missing), g_root.c(), sz(g_free));
    PickItem it[2]; item(&it[0], tr("Ja", "Yes")); item(&it[1], tr("Nein", "No"));
    int r = menu_pick(t, it, 2, 0);
    if (r != 0) { if (r != -2) speak(tr("Nichts geladen.", "Nothing downloaded."), true); return; }
    if (!m->accepted && !ask_license(*m)) return;
    install(id);
}
static void choose_model() {
    PickItem it[6]; char ids[5][48]; int n = 0;
    for (int i = 0; i < g_models.n && n < 5; i++) {
        Model& m = g_models[i]; char t[400]; fmt(t, sizeof(t), "%s", de() ? m.descDe : m.descEn);
        int L = (int)strlen(t); if (L && t[L - 1] == '.') t[--L] = 0;
        if (m.installed) fmt(t + L, sizeof(t) - L, "%s", g_ready && !str_cmp(m.id, g_selected) ? tr(", schon installiert, aktiv", ", already installed, active") : tr(", schon installiert", ", already installed"));
        char h[400]; fmt(h, sizeof(h), tr("Quelle: %s. Braucht beim Beschreiben etwa %s Arbeitsspeicher. Lizenz: %s.", "Source: %s. Needs about %s of memory while describing. License: %s."), m.source, sz(m.memMb * 1000000LL), m.license);
        fmt(ids[n], 48, "%s", m.id); item(&it[n++], t, h);
    }
    if (!n) { speak(reason("catalog"), true); return; }
    item(&it[n], tr("Abbrechen", "Cancel"));
    int r = menu_pick(tr("Welches KI-Modell soll das Bild beschreiben?", "Which AI model should describe the picture?"), it, n + 1, 0);
    if (r < 0 || r == n) { if (r != -2) speak(tr("Abgebrochen.", "Cancelled."), true); return; }
    pick(ids[r]);
}
static void ask_cancel() {
    char t[160]; fmt(t, sizeof(t), tr("Der Download läuft, %d Prozent. Abbrechen?", "The download is running, %d percent. Cancel it?"), g_percent);
    PickItem it[2]; item(&it[0], tr("Weiter laden", "Keep downloading")); item(&it[1], tr("Download abbrechen", "Cancel the download"), tr("Schon geladene Teile bleiben liegen, beim nächsten Mal geht es dort weiter.", "Parts already downloaded are kept; next time it continues from there."));
    int r = menu_pick(t, it, 2, 0);
    if (r == 1) send("cancel"); else if (r != -2) speak(tr("Der Download läuft weiter.", "The download continues."), true);
}
static bool yes_no(const char* t, const char* noText) {
    PickItem it[2]; item(&it[0], tr("Nein", "No")); item(&it[1], tr("Ja", "Yes"));
    int r = menu_pick(t, it, 2, 0); if (r == 1) return true;
    if (r != -2) speak(noText, true);
    return false;
}
void scene_offer_update() {
    if (!g_updateId[0] || g_installing || !S.sceneEnabled) return;
    Model* m = find(g_updateId); if (!m) return;
    char id[48]; fmt(id, sizeof(id), "%s", g_updateId); g_updateId[0] = 0;
    char t[400]; fmt(t, sizeof(t), tr("Für %s gibt es eine neue, geprüfte Fassung, %s. Herunterladen? Die bisherige bleibt, bis die neue getestet ist.",
        "There is a new, tested version of %s, %s. Download it? The current one stays until the new one has been tested."), m->name, sz(g_updateBytes));
    PickItem it[2]; item(&it[0], tr("Ja", "Yes")); item(&it[1], tr("Nein", "No"), tr("Der Mod fragt nach dieser Fassung nicht wieder.", "The mod will not ask about this version again."));
    int r = menu_pick(t, it, 2, 0);
    if (r == 0) { if (m->accepted || ask_license(*m)) install(id); }
    else if (r == 1) { send("decline|%s", id); speak(tr("Die bisherige Fassung bleibt.", "The current version stays."), true); }
}
void scene_state_text(Str* o) {
    if (g_installing) o->addf(tr("Download läuft, %d Prozent", "downloading, %d percent"), g_percent);
    else o->add(S.sceneEnabled ? tr("an", "on") : tr("aus", "off"));
}
void scene_model_text(Str* o) { Model* m = find(g_selected); o->add(m && g_ready ? m->name : tr("keins installiert", "none installed")); }

void scene_menu(int act) {
    switch (act) {
    case SC_TOGGLE:
        if (g_installing) { ask_cancel(); return; }
        if (S.sceneEnabled) { scene_set_enabled(false); speak(tr("Szenenbeschreibung auf Abruf: aus", "On Demand Scene Description: off"), true); return; }
        speak(tr("Einen Moment.", "One moment."), true);
        if (!refresh()) return;
        if (g_ready) { scene_set_enabled(true); Str o; o.init(); o.add(tr("An. Die KI ist schon installiert und wird mitbenutzt. ", "On. The AI is already installed and will be shared. ")); scene_key_text(&o); speak(o.c(), true); o.free_(); }
        else choose_model();
        return;
    case SC_MODEL: if (g_installing) ask_cancel(); else if (refresh()) choose_model(); return;
    case SC_TEST: if (!ensure()) { speak(reason("missing"), true); return; } speak(tr("Einen Moment.", "One moment."), true); g_menuTest = true; send("testimage|%s", de() ? "de" : "en"); return;
    case SC_CHECK: {
        speak(tr("Ich sehe nach.", "Checking."), true); if (!refresh()) return;
        u32 s = g_updSeq; send("check|1"); if (!wait_seq(&g_updSeq, s, 40000)) return;
        if (!str_cmp(g_updState, "new")) { bool e = S.sceneEnabled; S.sceneEnabled = 1; scene_offer_update(); if (!g_installing) S.sceneEnabled = e; }
        else speak(!str_cmp(g_updState, "error") ? tr("Der Katalog ließ sich nicht laden. Bitte die Internetverbindung prüfen.", "The catalog could not be loaded. Please check your internet connection.") : tr("Es gibt keine neuere Modellfassung.", "There is no newer model version."), true);
        return;
    }
    case SC_LICENSE: {
        if (!refresh()) return;
        PickItem it[6]; int n = 0; Model* m = find(g_selected);
        if (m) {
            Model c = *m; char t[900]; fmt(t, sizeof(t), tr("Lizenz von %s: %s. %s", "License of %s: %s. %s"), c.name, c.license, de() ? c.sumDe : c.sumEn);
            item(&it[0], tr("Lizenz vorlesen", "Read the license aloud")); item(&it[1], tr("Lizenz im Browser öffnen", "Open the license in the browser")); item(&it[2], tr("Zurück", "Back"));
            int sel = 0; for (;;) { int r = menu_pick(t, it, 3, sel); t[0] = 0; if (r == 0) read_license(&c); else if (r == 1) open_url(c.url); else return; sel = r; }
        }
        for (int i = 0; i < g_models.n && n < 5; i++) { char t[200]; fmt(t, sizeof(t), tr("Lizenz von %s im Browser öffnen", "Open the license of %s in the browser"), g_models[i].name); item(&it[n++], t, de() ? g_models[i].sumDe : g_models[i].sumEn); }
        item(&it[n], tr("Zurück", "Back"));
        int r = menu_pick(tr("Es ist noch kein Modell gewählt.", "No model has been selected yet."), it, n + 1, 0);
        if (r >= 0 && r < n) open_url(g_models[r].url);
        return;
    }
    case SC_INFO: {
        if (!refresh()) return;
        char t[700]; fmt(t, sizeof(t), tr("Ordner: %s. Belegt: %s. Frei auf dem Laufwerk: %s.", "Folder: %s. Used: %s. Free on the drive: %s."), g_root.c(), sz(g_used), sz(g_free)); speak(t, true); return;
    }
    case SC_DELOLD: {
        if (!refresh()) return;
        if (g_old <= 0) { speak(tr("Es gibt keine alten Fassungen.", "There are no old versions."), true); return; }
        char t[240]; fmt(t, sizeof(t), tr("Alte Modellfassungen löschen, %s? Das betrifft alle Mods und lässt sich nicht rückgängig machen.", "Delete old model versions, %s? This affects all mods and cannot be undone."), sz(g_old));
        if (yes_no(t, tr("Nichts gelöscht.", "Nothing deleted."))) send("deleteold");
        return;
    }
    case SC_DELALL: {
        if (g_installing) { speak(tr("Es läuft gerade ein Download. Bitte erst abbrechen.", "A download is running. Please cancel it first."), true); return; }
        if (!refresh()) return;
        if (g_used <= 0) { speak(tr("Es sind keine KI-Dateien da.", "There are no AI files."), true); return; }
        char t[240]; fmt(t, sizeof(t), tr("KI-Programm und alle Modelle löschen, %s? Das betrifft alle Mods und lässt sich nicht rückgängig machen.", "Delete the AI program and all models, %s? This affects all mods and cannot be undone."), sz(g_used));
        if (yes_no(t, tr("Nichts gelöscht.", "Nothing deleted."))) send("deleteall");
        return;
    }
    }
}

// ------------------------------------------------------------ Bild
// KOF98 UM zeichnet mit Direct3D 9 ins Spielfenster: Bild ueber den Bildschirminhalt des Fensters (GDI)
static const int EW = 304, EH = 224;
static volatile LONG g_capReq;
void scene_install_hook() {}

static u32 g_crcT[256];
static u32 crc(u32 c, const u8* p, int n) { if (!g_crcT[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; g_crcT[i] = k; } while (n--) c = g_crcT[(c ^ *p++) & 0xFF] ^ (c >> 8); return c; }
static void be32(u8* p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static void chunk(HANDLE h, const char* type, const u8* d, int n) {
    u8 b[8]; DWORD w; be32(b, (u32)n); memcpy(b + 4, type, 4); WriteFile(h, b, 8, &w, 0); if (n) WriteFile(h, d, n, &w, 0);
    u32 c = crc(0xFFFFFFFFu, b + 4, 4); if (n) c = crc(c, d, n); be32(b, ~c); WriteFile(h, b, 4, &w, 0);
}
// PNG ohne Kompression (gespeicherte Bloecke), rgb = 3 Byte je Punkt
bool png_write(const WCHAR* path, const u8* rgb, int w, int h) {
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return false;
    static const u8 sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10}; DWORD wr; WriteFile(f, sig, 8, &wr, 0);
    u8 hd[13]; be32(hd, w); be32(hd + 4, h); hd[8] = 8; hd[9] = 2; hd[10] = hd[11] = hd[12] = 0; chunk(f, "IHDR", hd, 13);
    int row = w * 3 + 1, raw = row * h, blocks = (raw + 65534) / 65535;
    u8* z = (u8*)mem_alloc(raw + blocks * 5 + 6); int o = 0; z[o++] = 0x78; z[o++] = 0x01;
    u8* r = (u8*)mem_alloc(raw); for (int y = 0; y < h; y++) { r[y * row] = 0; memcpy(r + y * row + 1, rgb + y * w * 3, w * 3); }
    u32 a = 1, b = 0; for (int i = 0; i < raw; i++) { a = (a + r[i]) % 65521; b = (b + a) % 65521; }
    for (int p = 0; p < raw;) { int n = raw - p > 65535 ? 65535 : raw - p; z[o++] = p + n == raw ? 1 : 0; z[o++] = (u8)n; z[o++] = (u8)(n >> 8); z[o++] = (u8)~n; z[o++] = (u8)((~n) >> 8); memcpy(z + o, r + p, n); o += n; p += n; }
    be32(z + o, (b << 16) | a); o += 4;
    chunk(f, "IDAT", z, o); chunk(f, "IEND", 0, 0);
    mem_free(z); mem_free(r); CloseHandle(f); return true;
}
static const char* flat_text(const u8* rgb, int n) {
    int dark = 0, c = 0, mn = 255, mx = 0, step = n / 40000 + 1;
    for (int i = 0; i < n; i += step) { const u8* p = rgb + i * 3; int l = (p[0] * 3 + p[1] * 6 + p[2]) / 10; if (l < 16) dark++; if (l < mn) mn = l; if (l > mx) mx = l; c++; }
    if (dark * 1000LL > c * 995LL) return tr("Das Bild ist gerade schwarz.", "The picture is black right now.");
    if (mx - mn < 12) return tr("Das Bild ist gerade einfarbig, es ist nichts zu sehen.", "The picture is a single colour right now, there is nothing to see.");
    return 0;
}
static u8* from_window(int* w, int* h) {
    RECT rc; if (!g_gameWnd || !GetClientRect(g_gameWnd, &rc) || rc.right < 16 || rc.bottom < 16) return 0;
    POINT pt = {0, 0}; ClientToScreen(g_gameWnd, &pt);
    int nw = rc.right > 1024 ? 1024 : rc.right, nh = (int)((i64)rc.bottom * nw / rc.right); if (nh < 1) nh = 1;
    HDC sc = GetDC(0), mem = CreateCompatibleDC(sc);
    BITMAPINFO bi; memset(&bi, 0, sizeof(bi)); bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = nw; bi.bmiHeader.biHeight = -nh; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = 0; HBITMAP bm = CreateDIBSection(sc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    u8* o = 0;
    if (bm && bits) {
        HGDIOBJ old = SelectObject(mem, bm); SetStretchBltMode(mem, HALFTONE);
        if (StretchBlt(mem, 0, 0, nw, nh, sc, pt.x, pt.y, rc.right, rc.bottom, SRCCOPY)) {
            GdiFlush(); o = (u8*)mem_alloc(nw * nh * 3); const u8* s = (const u8*)bits;
            for (int i = 0; i < nw * nh; i++) { o[i * 3] = s[i * 4 + 2]; o[i * 3 + 1] = s[i * 4 + 1]; o[i * 3 + 2] = s[i * 4]; }
        }
        SelectObject(mem, old);
    }
    if (bm) DeleteObject(bm);
    DeleteDC(mem); ReleaseDC(0, sc);
    *w = nw; *h = nh; return o;
}

// ------------------------------------------------------------ Beschreiben: Spiel steht (dieser Thread treibt das Spiel)
static void describe(u8* rgb, int w, int h, const char* src) {
    const char* flat = rgb ? flat_text(rgb, w * h) : tr("Das Bild ließ sich nicht aufnehmen.", "The picture could not be captured.");
    if (flat) { speak(flat, true); plog("szenenbild", "%dx%d (%s) nicht beschrieben: %s", w, h, src, flat); return; }
    WCHAR path[600]; DWORD n = GetTempPathW(500, path); if (!n || n > 500) wcopy(path, g_modDir, 600);
    wcat(path, L"KOF98Access_Szene.png", 600);
    if (!png_write(path, rgb, w, h)) { speak(tr("Das Bild ließ sich nicht speichern.", "The picture could not be saved."), true); return; }
    fmt(g_pic, sizeof(g_pic), "%dx%d (%s)", w, h, src);
    if (!g_text.p) g_text.init();
    g_text.clear(); g_active = true; g_phase = 0; g_stopped = false; g_toneAtEnd = false; g_menuTest = false; g_since = now_ms();
    g_blockGamePad = true;
    logf("Szenenbeschreibung: Spiel angehalten.");
    Str o; o.init(); o.add(tr("Einen Moment.", "One moment."));
    if (!S.sceneNoteShown) { S.sceneNoteShown = 1; settings_save(); o.add(tr(" Die Beschreibung kommt von einer KI und kann falsch sein.", " The description comes from an AI and can be wrong.")); }
    speak(o.c(), true);
    char* u = w_to_utf8(path); o.clear(); o.add("describe|"); base64_enc((const u8*)u, (int)strlen(u), &o); o.add(de() ? "|de" : "|en"); mem_free(u);
    send("%s", o.c());
    bool released = false; input_any_reset();
    while (!g_shutdown) {
        if (!modal_pump()) break;
        input_update(); speech_poll(); scene_pump();
        if (altf4_modal()) break;
        if (S.ctrlStops && key_pressed(VK_CONTROL)) { speech_silence(); g_stopped = true; }
        u64 el = now_ms() - g_since;
        if (g_phase == 0 && el > 60000) { send("stop"); failed("timeout"); }
        if (g_toneAtEnd && !speech_busy() && el > 800) { g_toneAtEnd = false; play(SND_SCENE_DONE); }
        if (!released) { if (!input_any_down() && el >= 500) { released = true; input_any_reset(); } Sleep(15); continue; }
        if ((pad_pressed() & PB_R3) || key_pressed(VK_F1 + 8)) { g_stopped = false; speak(g_text.n ? g_text.c() : tr("Die KI arbeitet noch.", "The AI is still working."), true); input_any_reset(); }
        else if (input_any_pressed()) break;
        Sleep(15);
    }
    if (g_phase == 0) { send("stop"); prot("abgebrochen", (i64)(now_ms() - g_since)); }
    g_active = false; speech_silence();
    input_wait_release(); g_blockGamePad = false; o.free_();
    logf("Szenenbeschreibung beendet, Spiel laeuft weiter.");
}

static bool g_chordLock; static u64 g_capAt;
bool scene_chord_busy() { return g_chordLock; }
WORD scene_pad_mask() { WORD d = pad_buttons(); return (S.sceneEnabled && S.scenePad && (d & PB_L3) && (d & PB_R3)) ? (WORD)(PB_LB | PB_RB) : 0; }

// Jeden Takt vor den uebrigen Tasten; true = Taste oder Akkord wurde benutzt
bool scene_tick(bool fg) {
    scene_pump();
    WORD d = pad_buttons(); const WORD all = PB_LB | PB_RB | PB_L3 | PB_R3;
    if (g_chordLock && !(d & all)) g_chordLock = false;
    if (!fg) return false;
    bool hit = false;
    if (S.scenePad && !g_chordLock && (d & all) == all) { g_chordLock = true; hit = true; }
    if (S.sceneKey == 0 && key_pressed(VK_F1 + 10) && shift_down() && !ctrl_down() && !alt_down()) hit = true;
    if (S.sceneKey == 1 && key_pressed(VK_F5) && shift_down() && ctrl_down() && !alt_down()) hit = true;
    if (!hit) return false;
    if (shell_online()) { speak(tr("Szenenbeschreibung ist im Online-Modus gesperrt.", "Scene description is locked in online mode."), true); return true; }
    if (g_installing) { char b[100]; fmt(b, sizeof(b), tr("Die KI wird noch geladen, %d Prozent.", "The AI is still downloading, %d percent."), g_percent); speak(b, true); return true; }
    if (!S.sceneEnabled) { speak(tr("Die Szenenbeschreibung ist aus. Du schaltest sie auf der Hauptebene des Mod-Menüs ein.", "Scene description is off. You turn it on at the main level of the mod menu."), true); return true; }
    if (!ensure()) { speak(reason("missing"), true); return true; }
    play(SND_SCENE);
    g_capAt = now_ms();
    { int w = 0, h = 0; u8* p = from_window(&w, &h); describe(p, w, h, "Fenster"); if (p) mem_free(p); }
    return true;
}
