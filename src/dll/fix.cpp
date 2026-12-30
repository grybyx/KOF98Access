// Textebene (Fix-Layer) des uebersetzten Neo-Geo-Codes: der Port fuehrt sie zeilenweise bei 0x1419f61c0,
// 30 Zeilen zu 40 Woertern (0x50 Byte). Wort = Palette (4 Bit) + Kachel (12 Bit); bei Schriftkacheln ist das
// niedrige Byte der ASCII-Code. Grosse Schrift: zwei Zeilen hoch (zweite Zeile gleicher Text), teils zwei Kacheln breit.
// Genutzt im Neo-Geo-Modus ausserhalb des Kampfes: Optionen (Cursor = Zeile mit abweichender Palette), Titel, Meldungen.
#include "mod.h"

bool fight_neo();
u32 fight_mainpc();
int select_screen();
bool shell_in_game();
void soften_caps(Str* o);

static const uptr FIX = 0x1419f61c0;
static const int ROWS = 30, COLS = 40;

struct FL { char t[64]; int pal; int col; int row; };

static bool keep_char(int c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == ',' || c == '!' ||
           c == '?' || c == '\'' || c == '-' || c == ':' || c == '/' || c == '&' || c == '+' || c == '%' || c == '(' || c == ')';
}

// doppelt breite Schrift ("TTEEAAMM") halbieren, wenn jede Folge aus Paaren besteht
static void undouble(char* s) {
    int n = (int)strlen(s), pairs = 0;
    bool all = true;
    for (int i = 0; i < n && all;) {
        if (s[i] == ' ') { i++; continue; }
        int j = i; while (j < n && s[j] != ' ') j++;
        int len = j - i;
        if (len % 2) all = false;
        else for (int k = i; k < j; k += 2) { if (s[k] != s[k + 1]) { all = false; break; } pairs++; }
        i = j;
    }
    if (!all || pairs < 2) return;
    char o[64]; int m = 0;
    for (int i = 0; i < n && m < 63;) {
        if (s[i] == ' ') { o[m++] = ' '; i++; continue; }
        o[m++] = s[i]; i += 2;
    }
    o[m] = 0;
    memcpy(s, o, m + 1);
}

// Zeile in Stuecke gleicher Palette zerlegen (Beschriftung und Hinweis in einer Zeile, z. B. "EXIT" und
// "PRESS SELECT BUTTON"). Untere Haelfte grosser Schrift (gleicher Text an gleicher Stelle eine Zeile hoeher) entfaellt.
static int fix_lines(FL* out, int max) {
    u16 buf[ROWS * COLS];
    if (!rd(buf, FIX, sizeof(buf))) return 0;
    int n = 0;
    FL prev[8]; int nPrev = 0;
    for (int r = 0; r < ROWS && n < max; r++) {
        char t[COLS + 1]; int pl[COLS];
        for (int c = 0; c < COLS; c++) {
            u16 w = buf[r * COLS + c];
            int ch = w & 0xff;
            pl[c] = w >> 12;
            // Zeichen "unendlich" (Spielzeit): drei Kacheln 0x5d 0x5e 0x5f
            if (ch == 0x5d && c + 2 < COLS && (buf[r * COLS + c + 1] & 0xff) == 0x5e && (buf[r * COLS + c + 2] & 0xff) == 0x5f) {
                t[c] = '~'; t[c + 1] = ' '; t[c + 2] = ' '; pl[c + 1] = pl[c + 2] = pl[c]; c += 2; continue;
            }
            if (w == 0 || ch < 0x20 || ch > 0x7e || !keep_char(ch)) ch = ' ';
            t[c] = (char)ch;
        }
        t[COLS] = 0;
        FL cur[8]; int nCur = 0;
        int c = 0;
        while (c < COLS && nCur < 8) {
            while (c < COLS && t[c] == ' ') c++;
            if (c >= COLS) break;
            int pal = pl[c], start = c;
            char o[64]; int m = 0, sp = 0, good = 0;
            while (c < COLS) {
                if (t[c] == ' ') { sp++; c++; continue; }
                if (pl[c] != pal) break;
                if (m && sp) { if (sp >= 3) { if (m < 60) o[m++] = ' '; if (m < 60) o[m++] = ' '; } else if (m < 60) o[m++] = ' '; }
                sp = 0;
                if (t[c] == '~') { const char* inf = "INFINITE"; for (int k = 0; inf[k] && m < 60; k++) o[m++] = inf[k]; good += 2; }
                else { if (m < 60) o[m++] = t[c]; if ((t[c] >= 'A' && t[c] <= 'Z') || (t[c] >= 'a' && t[c] <= 'z') || (t[c] >= '0' && t[c] <= '9')) good++; }
                c++;
            }
            o[m] = 0;
            if (good < 2 && !(good == 1 && m == 1 && o[0] >= '0' && o[0] <= '9')) continue;
            undouble(o);
            FL& F = cur[nCur++];
            fmt(F.t, sizeof(F.t), "%s", o); F.pal = pal; F.col = start; F.row = r;
        }
        for (int k = 0; k < nCur && n < max; k++) {
            bool lower = false;
            for (int q = 0; q < nPrev; q++) if (prev[q].row == r - 1 && prev[q].col == cur[k].col && !str_cmp(prev[q].t, cur[k].t)) lower = true;
            if (!lower) out[n++] = cur[k];
        }
        memcpy(prev, cur, sizeof(FL) * nCur); nPrev = nCur;
    }
    return n;
}

// "DIFFICULTY  3-NORMAL" -> "Difficulty: 3-Normal"
static void speakable_line(const char* t, Str* o) {
    o->clear();
    const char* d = str_find(t, "  ");
    if (d) {
        o->addn(t, (int)(d - t));
        o->add(": ");
        while (*d == ' ') d++;
        for (; *d; d++) {
            if (d[0] == ' ' && d[1] == ' ') { o->add(", "); while (d[1] == ' ') d++; }
            else o->addc(*d);
        }
    } else o->add(t);
    soften_caps(o);
}

// Menue mit Cursor: groesste Gruppe gleicher Startspalte (mind. 3 Zeilen), darin genau eine Zeile mit eigener Palette
static int find_cursor(const FL* L, int n, int* grpCol, int* pos, int* total) {
    int bestCol = -1, bestCnt = 0;
    for (int i = 0; i < n; i++) {
        int c = 0; for (int j = 0; j < n; j++) if (iabs(L[j].col - L[i].col) <= 1) c++;
        if (c > bestCnt) { bestCnt = c; bestCol = L[i].col; }
    }
    if (bestCnt < 3) return -1;
    int cnt[16] = {0};
    for (int i = 0; i < n; i++) if (iabs(L[i].col - bestCol) <= 1) cnt[L[i].pal]++;
    int cur = -1, uniq = 0, major = 0;
    for (int k = 0; k < 16; k++) if (cnt[k] > major) major = cnt[k];
    if (major < 2) return -1;
    for (int i = 0; i < n; i++) if (iabs(L[i].col - bestCol) <= 1 && cnt[L[i].pal] == 1) { cur = i; uniq++; }
    if (uniq != 1) return -1;
    int p = 0, t = 0;
    for (int i = 0; i < n; i++) if (iabs(L[i].col - bestCol) <= 1) { t++; if (i == cur) p = t; }
    *grpCol = bestCol; *pos = p; *total = t;
    return cur;
}

// Menuepunkt mit Fortsetzungszeilen (Werte unter der Beschriftung, z. B. DISP.CUT: LIFE ON / POW ON / TIME ON)
static void item_text(const FL* L, int n, int idx, int gc, char* out, int cap) {
    int m = fmt(out, cap, "%s", L[idx].t);
    // weitere Stuecke derselben Zeile (Werte fuer Spieler 2, andere Palette), ohne Systemhinweise (Palette 0)
    for (int i = 0; i < n; i++) if (i != idx && L[i].row == L[idx].row && L[i].col > L[idx].col && L[i].pal != 0) m += fmt(out + m, cap - m, "  %s", L[i].t);
    int nextRow = 999;
    for (int i = 0; i < n; i++) if (iabs(L[i].col - gc) <= 1 && L[i].row > L[idx].row && L[i].row < nextRow) nextRow = L[i].row;
    for (int i = 0; i < n; i++) {
        if (L[i].row <= L[idx].row || L[i].row >= nextRow || L[i].row - L[idx].row > 5) continue;
        if (L[i].col <= gc + 3 || L[i].pal == 0) continue;
        m += fmt(out + m, cap - m, "  %s", L[i].t);
    }
}
static bool is_continuation(const FL* L, int n, int i, int gc) {
    if (iabs(L[i].col - gc) <= 1 || L[i].col <= gc + 3 || L[i].pal == 0) return false;
    for (int k = 0; k < n; k++) if (iabs(L[k].col - gc) <= 1 && L[k].row <= L[i].row && L[i].row - L[k].row <= 5) return true;
    return false;
}

static FL g_L[ROWS]; static int g_n; static int g_gc;
static char g_sig[2048], g_pendSig[2048]; static u64 g_pendAt;
static int g_curRow = -1; static char g_curText[200]; static char g_menuSig[1024];
static char g_said[24][64]; static int g_nSaid;
static u32 g_pc;
static bool g_active;

static bool was_said(const char* t) { for (int i = 0; i < g_nSaid; i++) if (!str_cmp(g_said[i], t)) return true; return false; }
static void mark_said(const char* t) { if (g_nSaid < 24) fmt(g_said[g_nSaid++], 64, "%s", t); }

static void say_cursor(int i, int pos, int total, bool interrupt) {
    Str s; s.init();
    char it[200]; item_text(g_L, g_n, i, g_gc, it, sizeof(it));
    speakable_line(it, &s);
    s.addf(tr(", %d von %d", ", %d of %d"), pos, total);
    speak_game(s.c(), interrupt);
    s.free_();
}

bool fix_active() { return g_active; }

void fix_tick() {
    if (!g_exeKnown) return;
    static u64 last;
    u64 t = now_ms();
    if (t - last < 60) return;
    last = t;
    int sc = select_screen();
    bool act = S.readArcade && fight_neo() && shell_in_game() && !battle_active() && sc == 0;
    u32 pc = fight_mainpc();
    g_pc = pc;
    if (!act) {
        if (g_active) { g_active = false; g_curRow = -1; g_menuSig[0] = 0; g_sig[0] = 0; }
        return;
    }
    if (!g_active) g_nSaid = 0;                 // neuer Abschnitt: blinkende Hinweise wieder einmal sagen
    g_active = true;
    FL L[ROWS]; int n = fix_lines(L, ROWS);
    char sig[2048]; int m = 0; sig[0] = 0;
    for (int i = 0; i < n && m < 2000; i++) m += fmt(sig + m, sizeof(sig) - m, "%d:%d:%s|", L[i].row, L[i].pal, L[i].t);
    if (str_cmp(sig, g_pendSig)) { fmt(g_pendSig, sizeof(g_pendSig), "%s", sig); g_pendAt = t; return; }
    if (t - g_pendAt < 150 || !str_cmp(sig, g_sig)) return;
    fmt(g_sig, sizeof(g_sig), "%s", sig);
    memcpy(g_L, L, sizeof(L)); g_n = n;
    if (S.verbose) { plog("fix", "Haupt-PC %x, %d Zeilen", pc, n); for (int i = 0; i < n; i++) plog("fix", "  Zeile %d Spalte %d Palette %x: %s", L[i].row, L[i].col, L[i].pal, L[i].t); }

    int gc, pos, total;
    int cur = find_cursor(L, n, &gc, &pos, &total);
    if (cur >= 0) {
        // Menue: Beschriftungen (ohne Werte) als Kennung des Bildschirms
        char ms[1024]; int k = 0; ms[0] = 0;
        for (int i = 0; i < n && k < 1000; i++) if (iabs(L[i].col - gc) <= 1) {
            const char* d = str_find(L[i].t, "  "); int len = d ? (int)(d - L[i].t) : (int)strlen(L[i].t);
            k += fmt(ms + k, sizeof(ms) - k, "%.*s|", len, L[i].t);
        }
        bool newMenu = str_cmp(ms, g_menuSig) != 0;
        g_gc = gc;
        char it[200]; item_text(L, n, cur, gc, it, sizeof(it));
        if (newMenu) {
            fmt(g_menuSig, sizeof(g_menuSig), "%s", ms);
            g_curRow = L[cur].row; fmt(g_curText, sizeof(g_curText), "%s", it);
            say_cursor(cur, pos, total, true);
            // Hinweise ausserhalb des Menues (z. B. "PRESS SELECT BUTTON TO INITIALIZE.")
            for (int i = 0; i < n; i++) if (iabs(L[i].col - gc) > 1 && !is_continuation(L, n, i, gc) && !was_said(L[i].t)) {
                Str s; s.init(); speakable_line(L[i].t, &s); speak_game(s.c(), false); s.free_(); mark_said(L[i].t);
            }
        } else if (L[cur].row != g_curRow) {
            g_curRow = L[cur].row; fmt(g_curText, sizeof(g_curText), "%s", it);
            say_cursor(cur, pos, total, true);
        } else if (str_cmp(it, g_curText)) {
            fmt(g_curText, sizeof(g_curText), "%s", it);
            Str s; s.init(); speakable_line(it, &s); speak_game(s.c(), true); s.free_();
        }
        return;
    }
    g_curRow = -1; g_menuSig[0] = 0;
    // ohne Menue: neue Zeilen einmal je Bildschirm vorlesen (blinkende Hinweise nur einmal)
    for (int i = 0; i < n; i++) {
        if (was_said(L[i].t)) continue;
        mark_said(L[i].t);
        Str s; s.init(); speakable_line(L[i].t, &s); speak_game(s.c(), false); s.free_();
    }
}

// F2: alle Zeilen
bool fix_read_all() {
    if (!g_active) return false;
    FL L[ROWS]; int n = fix_lines(L, ROWS);
    if (!n) return false;
    Str s, l; s.init(); l.init();
    for (int i = 0; i < n; i++) { speakable_line(L[i].t, &l); if (s.n) s.add(". "); s.add(l.c()); }
    speak_game(s.c(), true);
    s.free_(); l.free_();
    return true;
}

// F3: Cursorzeile wiederholen
bool fix_repeat() {
    if (!g_active || g_curRow < 0) return false;
    g_menuSig[0] = 0; g_sig[0] = 0; g_pendSig[0] = 0;
    return true;
}
