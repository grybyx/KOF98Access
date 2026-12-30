// Auswahlbildschirme des Spiels (uebersetzter Originalcode): Modusauswahl, Mitgliederauswahl, Reihenfolge.
// Erkannt ueber den Schrittzaehler der Hauptaufgabe (0x1419eb680). Cursor liegen in Objekten (Plaetze zu 0x200 Byte),
// deren Lage je Bildschirm wechselt: Der Mod verfolgt die Woerter +0x54..+0x5a aller Plaetze und nimmt den, der sich aendert.
// Teams: P1 0x1419f1116, P2 0x1419f0d6f (+0 Team, +2 Reihenfolge-Bitmaske, +3..+5 Mitglieder, +9..+11 Reihenfolge).
#include "mod.h"

const char* chara_name(int id);
const char* chara_by_short(const char* sh);
int grid_chara(int cell);
const char* grid_team(int cell);
bool shell_in_game();
bool fight_neo();
int fight_mode();

static const uptr VA_MAINPC = 0x1419eb680;
static const uptr VA_TEAM[2] = {0x1419f1116, 0x1419f0d6f};
static const uptr SLOT_LO = 0x1419e1100, SLOT_STEP = 0x200;
static const int NSLOT = 40;

enum Screen { SC_NONE = 0, SC_MODE, SC_MEMBER, SC_ORDER, SC_NGMENU, SC_NGSELECT, SC_NGORDER };
static int screen_of(u32 pc) {
    if (pc == 0x1012cb && fight_neo()) return SC_NGMENU;   // Menue des Neo-Geo-Modus
    // Neo-Geo-Modus: Modus- und Kaempferwahl auf einem Bildschirm, danach eigener Reihenfolge-Bildschirm
    if (fight_neo() && pc >= 0x104870 && pc <= 0x10489f) return SC_NGSELECT;
    if (fight_neo() && pc >= 0x101320 && pc <= 0x10133f) return SC_NGORDER;
    if (pc == 0x104be9) return SC_MODE;
    if (pc >= 0x104bea && pc <= 0x104beb) return SC_MEMBER;
    if (pc >= 0x104b38 && pc <= 0x104b3a) return SC_ORDER;
    return SC_NONE;
}

struct Team { int team, mask; int mem[3]; int ord[3]; };
static void read_team(int p, Team* t) {
    u8 b[12]; rd(b, VA_TEAM[p], 12);
    t->team = b[0]; t->mask = b[2];
    for (int i = 0; i < 3; i++) { t->mem[i] = b[3 + i]; t->ord[i] = b[9 + i]; }
}

static int g_screen;
static u64 g_screenAt;
static u16 g_slot[NSLOT][4];
static bool g_slotOk;
static int g_modeSlot = -1, g_memberSlot = -1;
static int g_lastMode = -1, g_lastCell = -1;
static u16 g_lastUlt[3] = {0xffff, 0xffff, 0xffff};
static Team g_team[2];
static int g_user = 0;            // Seite des Spielers bei der Auswahl
static bool g_userSet;            // in dieser Auswahl schon festgelegt (Training: Spieler waehlt auch den Gegner)
static int g_annId[2] = {-1, -1}; static u64 g_annAt[2];
static bool g_orderSaid;
static bool g_initSaid;
static int g_lastNg = -1;
static const uptr VA_NGCURSOR = 0x1419eb755;   // Hauptaufgabe +0xd5
static u64 g_lastInput;
static char g_ngName[16];
static int g_ngMode = -1, g_ngModePend = -1; static u64 g_ngModeAt;
static char g_ngNamePend[16]; static u64 g_ngNameAt;
static int g_ngFront = -1;
void soften_caps(Str* o);

int select_screen() { return g_screen; }
void select_reannounce() { g_screen = SC_NONE; }   // nach der Steuerungsansage den Bildschirm neu ansagen
// Kampf nur nach einer Auswahl (Vorfuehrkaempfe im Titel kommen ohne Auswahl)
static bool g_armed;
bool select_armed() { return g_armed; }
const char* shell_menu_class();
bool shell_in_menu();

static void read_slots(u16 out[NSLOT][4]) {
    for (int i = 0; i < NSLOT; i++) rd(out[i], SLOT_LO + i * SLOT_STEP + 0x54, 8);
}

static const char* mode_name(int m) {
    switch (m) { case 0: return "Advanced"; case 1: return "Extra"; case 2: return "Ultimate"; default: return 0; }
}
static void say_cell(int cell, bool withPos) {
    int id = grid_chara(cell);
    const char* n = chara_name(id);
    if (!n) return;
    Str s; s.init();
    s.add(n);
    if (withPos) {
        const char* tm = grid_team(cell);
        s.addf(tr(", Zeile %d, Spalte %d", ", row %d, column %d"), cell / 9 + 1, cell % 9 + 1);
        if (tm) s.addf(", %s", tm);
    }
    speak(s.c(), true);
    s.free_();
}

static void name_list(const Team& t, Str* o, bool withButtons) {
    // Tasten statt Funktion (Wunsch des Spielers): Belegung des Spiels fuer leichten Schlag, leichten Tritt, starken Schlag
    static const int ACT[3] = {ACT_LP, ACT_LK, ACT_SP};
    for (int i = 0; i < 3; i++) {
        const char* n = chara_name(t.mem[i]);
        if (!n) continue;
        if (o->n) o->add(", ");
        if (withButtons) o->addf("%s: %s", controls_name(ACT[i]), n);
        else o->add(n);
    }
}

static bool team_full(const Team& t) {
    for (int i = 0; i < 3; i++) if (!chara_name(t.mem[i])) return false;
    return true;
}

static void enter_screen(int sc) {
    Str s; s.init();
    if (sc == SC_NGSELECT) {
        g_ngMode = -1; g_ngModePend = -1; g_ngName[0] = 0; g_ngNamePend[0] = 0; g_userSet = false;
        s.add(tr("Kämpferwahl, Neo-Geo-Modus. Zuerst Advanced oder Extra mit hoch und runter wählen und bestätigen, danach drei Kämpfer.",
                 "Character select, Neo Geo mode. First choose Advanced or Extra with up and down and confirm, then three fighters."));
        speak(s.c(), true); s.free_(); return;
    }
    if (sc == SC_NGORDER) { g_orderSaid = false; g_ngFront = -1; s.free_(); return; }
    if (sc == SC_MODE) {
        s.addf(tr("Modusauswahl. Hoch und runter wählt, bestätigen mit %s.", "Mode select. Up and down choose, confirm with %s."), controls_name(ACT_LP));
        int m = g_modeSlot >= 0 ? g_slot[g_modeSlot][0] : 0;
        if (mode_name(m)) { s.add(" "); s.add(mode_name(m)); }
        g_lastMode = -1;
    } else if (sc == SC_MEMBER) {
        g_initSaid = false; g_userSet = false;
        s.add(tr("Mitgliederauswahl. Das Raster hat 5 Zeilen und 9 Spalten, je drei Spalten ein Team. F3 nennt Zeile und Spalte.",
                 "Member select. The grid has 5 rows and 9 columns, three columns per team. F3 tells row and column."));
        g_lastCell = -1;
    } else if (sc == SC_ORDER) {
        g_orderSaid = false;
    } else if (sc == SC_NGMENU) {
        g_lastNg = -1;
        s.add(tr("Neo-Geo-Modus, Menü.", "Neo Geo mode, menu."));
    }
    if (!s.empty()) speak(s.c(), true);
    s.free_();
    plog("auswahl", "Bildschirm %d (Haupt-PC %x)", sc, rdd(VA_MAINPC));
}

static int g_pendSlot = -1, g_pendMode = -1; static u64 g_pendAt;
static void tick_mode(u16 cur[NSLOT][4], bool input) {
    for (int i = 0; i < NSLOT; i++) {
        for (int w = 0; w < 4; w++) {
            if (cur[i][w] == g_slot[i][w]) continue;
            u16 v = cur[i][w];
            plog("auswahl", "Modus: Platz %d (%llx) +%x: %d -> %d", i, (unsigned long long)(SLOT_LO + i * SLOT_STEP), 0x54 + w * 2, g_slot[i][w], v);
            if (!input && i != g_modeSlot) continue;
            if (w == 0 && i == g_pendSlot && v > 2) g_pendMode = -1;          // Zaehler nach dem Bestaetigen
            if (w == 0 && v <= 2 && (int)v != g_lastMode) {
                g_pendSlot = i; g_pendMode = v; g_pendAt = now_ms();     // erst ansagen, wenn der Wert stehen bleibt
            } else if (w >= 1 && v <= 1 && i == g_modeSlot && cur[i][0] == 2) {
                static const char* const ROW[3] = {"Dash", "Evasion", "Gauge"};
                static const char* const VAL[3][2] = {{"Dash", "Step"}, {"Urgent Evasion", "Avoiding"}, {"Advanced", "Extra"}};
                if (v != g_lastUlt[w - 1]) {
                    char b[64]; fmt(b, sizeof(b), "%s: %s", ROW[w - 1], VAL[w - 1][v]);
                    speak(b, true);
                    g_lastUlt[w - 1] = v;
                }
            }
        }
    }
    if (g_pendMode >= 0 && now_ms() - g_pendAt >= 150) {
        if (cur[g_pendSlot][0] == g_pendMode && g_pendMode != g_lastMode) {
            g_modeSlot = g_pendSlot; g_lastMode = g_pendMode;
            if (mode_name(g_lastMode)) speak(mode_name(g_lastMode), true);
        }
        g_pendMode = -1;
    }
}

static void team_watch(bool input);
static void tick_member(u16 cur[NSLOT][4], bool input) {
    int changed = -1;
    if (g_memberSlot >= 0 && cur[g_memberSlot][0] != g_slot[g_memberSlot][0] && cur[g_memberSlot][0] < 45) changed = g_memberSlot;
    for (int i = 0; i < NSLOT && changed < 0; i++) {
        if (cur[i][0] != g_slot[i][0] && cur[i][0] < 45) changed = i;
    }
    if (changed >= 0) {
        int cell = cur[changed][0];
        plog("auswahl", "Mitglied: Platz %d (%llx) Feld %d -> %d (Eingabe %d)", changed, (unsigned long long)(SLOT_LO + changed * SLOT_STEP),
             g_slot[changed][0], cell, input);
        // bekannter Cursor: jede Aenderung ansagen (auch das automatische Weiterruecken nach einer Wahl)
        bool settle = now_ms() - g_screenAt < 500;   // Aufbau des Bildschirms
        if (!settle && (input || changed == g_memberSlot) && cell != g_lastCell) {
            bool first = g_lastCell < 0;
            g_memberSlot = changed; g_lastCell = cell;
            if (first) { const char* n = chara_name(grid_chara(cell)); if (n) speak(n, false); }
            else say_cell(cell, false);
        } else if (settle) { g_lastCell = -1; }
    }
    team_watch(input);
}

// Gewaehlte Mitglieder (beide Seiten)
static void team_watch(bool input) {
    Str opp; opp.init();
    for (int p = 0; p < 2; p++) {
        Team t; read_team(p, &t);
        for (int i = 0; i < 3; i++) {
            if (t.mem[i] != g_team[p].mem[i] && chara_name(t.mem[i]) && (g_team[p].mem[i] == 0xff || !chara_name(g_team[p].mem[i]))) {
                if (input && !g_userSet) { g_user = p; g_userSet = true; }
                const char* n = chara_name(t.mem[i]);
                char b[96];
                u64 now = now_ms();
                bool dup = g_annId[p] == t.mem[i] && now - g_annAt[p] < 1500;   // Training: Spiel fuellt das Team mit derselben Figur
                g_annId[p] = t.mem[i]; g_annAt[p] = now;
                if (p == g_user) fmt(b, sizeof(b), tr("%s gewählt.", "%s chosen."), n);
                else if (fight_mode() == 3) fmt(b, sizeof(b), tr("Spieler %d wählt %s.", "Player %d chooses %s."), p + 1, n);
                else { if (!dup) { if (opp.n) opp.add(", "); opp.add(n); } b[0] = 0; }   // Gegner (Computer, Training)
                if (!dup && b[0]) speak(b, false);
                plog("auswahl", "P%d Mitglied %d: %s (%d)", p + 1, i + 1, n, t.mem[i]);
            }
        }
        g_team[p] = t;
    }
    if (opp.n) {
        Str b; b.init();
        b.addf(tr("Gegner: %s.", "Opponent: %s."), opp.c());
        speak(b.c(), false);
        b.free_();
    }
    opp.free_();
}

static void tick_order() {
    Team t[2]; read_team(0, &t[0]); read_team(1, &t[1]);
    u64 now = now_ms();
    if (!g_orderSaid && now - g_screenAt > 600) {
        g_orderSaid = true;
        int u = g_user, o = 1 - g_user;
        if (team_full(t[u])) {
            Str s, a, b; s.init(); a.init(); b.init();
            if (g_screen != SC_NGORDER) name_list(t[u], &a, true);
            name_list(t[o], &b, false);
            if (g_screen == SC_NGORDER) {
                name_list(t[u], &a, false);
                s.addf(tr("Reihenfolge wählen: Hoch und runter dreht deine Kämpfer, Bestätigen setzt den vorderen auf den nächsten Platz. Dein Team: %s.",
                          "Order select: up and down rotate your fighters, confirm puts the front one on the next place. Your team: %s."), a.c());
            } else
            s.addf(tr("Reihenfolge wählen: Drücke die Taste des Kämpfers, der als Nächster antreten soll. %s.",
                      "Order select: press the button of the fighter who should fight next. %s."), a.c());
            if (!b.empty()) s.addf(tr(" Gegner: %s.", " Opponents: %s."), b.c());
            speak(s.c(), true);
            s.free_(); a.free_(); b.free_();
        }
    }
    for (int p = 0; p < 2; p++) {
        if (t[p].mask != g_team[p].mask && team_full(t[p])) {
            int bits = 0;
            for (int k = 0; k < 3; k++) if (t[p].mask & (1 << k)) bits++;
            plog("auswahl", "P%d Reihenfolge Maske %x, Reihenfolge %d %d %d", p + 1, t[p].mask, t[p].ord[0], t[p].ord[1], t[p].ord[2]);
            if (p == g_user && bits >= 1 && bits <= 3) {
                int memIdx = t[p].ord[bits - 1];
                const char* n = memIdx >= 0 && memIdx < 3 ? chara_name(t[p].mem[memIdx]) : 0;
                if (n) {
                    static const char* const ORD_DE[3] = {"Erster", "Zweiter", "Dritter"};
                    static const char* const ORD_EN[3] = {"first", "second", "third"};
                    char b[96];
                    if (mod_lang() == LANG_DE) fmt(b, sizeof(b), "%s kämpft als %s.", n, ORD_DE[bits - 1]);
                    else fmt(b, sizeof(b), "%s fights %s.", n, ORD_EN[bits - 1]);
                    speak(b, false);
                }
            }
        }
        g_team[p] = t[p];
    }
}

// ------------------------------------------------------------ Neo-Geo-Modus
// Kaempferwahl: Name unter dem Cursor steht als Text im Cursorobjekt (Kennbyte 0x13 an +0xd2, Name ab +0xd3, Ende 0xff).
// Modus (Advanced/Extra) vor der Kaempferwahl: 0x1419e1f58 (0/1), solange 0x1419e1f52 == 2.
static bool ng_cursor_name(char* out) {
    for (uptr a = 0x1419e1000; a < 0x1419e3000; a += 0x100) {
        u8 b[12];
        if (!rd(b, a + 0xd2, 12) || b[0] != 0x13) continue;
        int n = 0; bool ok = true;
        for (int i = 1; i < 12; i++) {
            if (b[i] == 0xff) break;
            if (b[i] < 0x20 || b[i] > 0x7e) { ok = false; break; }
            out[n++] = (char)b[i];
        }
        if (!ok || !n) continue;
        while (n && out[n - 1] == ' ') n--;
        out[n] = 0;
        if (n) return true;
    }
    out[0] = 0;
    return false;
}
static void tick_ngselect(bool input) {
    u64 now = now_ms();
    char nm[16];
    bool has = ng_cursor_name(nm);
    if (!has && rdb(0x1419e1f52) == 2) {
        int m = rdb(0x1419e1f58);
        if (m <= 1 && m != g_ngModePend) { g_ngModePend = m; g_ngModeAt = now; }
        if (g_ngModePend >= 0 && g_ngModePend != g_ngMode && now - g_ngModeAt >= 120 && now - g_screenAt > 400) {
            g_ngMode = g_ngModePend;
            speak(mode_name(g_ngMode), true);
        }
    }
    if (has) {
        if (str_cmp(nm, g_ngNamePend)) { fmt(g_ngNamePend, sizeof(g_ngNamePend), "%s", nm); g_ngNameAt = now; }
        if (str_cmp(g_ngNamePend, g_ngName) && now - g_ngNameAt >= 100) {
            fmt(g_ngName, sizeof(g_ngName), "%s", g_ngNamePend);
            const char* full = chara_by_short(g_ngName);
            Str sb; sb.init(); sb.add(full ? full : g_ngName); if (!full) soften_caps(&sb);
            if (!str_cmp(g_ngName, "?")) speak(tr("Zufall", "Random"), true);
            else speak(sb.c(), true);
            sb.free_();
            plog("auswahl", "Neo-Cursor: %s", g_ngName);
        }
    }
    team_watch(input);
}
// Reihenfolge (Neo-Geo-Modus): Portraits in Objekten (Figur +0x157, Hoehe +0x9e); vorne = unten = groesste Hoehe
static void tick_ngfront() {
    Team t; read_team(g_user, &t);
    if (!team_full(t)) return;
    int best = -1, by = -1;
    for (uptr a = 0x1419e1000; a < 0x1419e3000; a += 0x200) {
        int id = rdb(a + 0x157), y = rdb(a + 0x9e);
        bool mem = false, used = false;
        for (int i = 0; i < 3; i++) if (t.mem[i] == id) mem = true;
        int bits = 0; for (int k = 0; k < 3; k++) if (t.mask & (1 << k)) bits++;
        for (int k = 0; k < bits && k < 3; k++) if (t.ord[k] < 3 && t.mem[t.ord[k]] == id) used = true;
        if (mem && !used && y > by) { by = y; best = id; }
    }
    static int pend = -1; static u64 pendAt;
    if (best != pend) { pend = best; pendAt = now_ms(); }
    if (now_ms() - pendAt < 250) return;              // Drehung abwarten
    if (best >= 0 && best != g_ngFront && now_ms() - g_screenAt > 700) {
        bool first = g_ngFront < 0;
        g_ngFront = best;
        const char* n = chara_name(best);
        if (n) { char b[64]; fmt(b, sizeof(b), tr("Vorne: %s", "Front: %s"), n); speak(b, !first); }
    }
}

void select_tick() {
    if (!g_exeKnown) return;
    if (!shell_in_game()) {
        if (g_screen) { g_screen = SC_NONE; }
        g_slotOk = false;
        if (g_armed && shell_in_menu() && !str_cmp(shell_menu_class(), "MainMenu")) { g_armed = false; plog("auswahl", "Hauptmenue: Kampffreigabe zurueckgesetzt"); }
        return;
    }
    u32 pc = rdd(VA_MAINPC);
    int sc = screen_of(pc);
    if (sc == SC_MODE || sc == SC_MEMBER || sc == SC_ORDER || sc == SC_NGSELECT || sc == SC_NGORDER) {
        if (!g_armed) plog("auswahl", "Kampf freigegeben nach Auswahl (Haupt-PC %x)", pc);
        g_armed = true;
    }
    u16 cur[NSLOT][4];
    read_slots(cur);
    WORD pr = pad_pressed();
    bool keyIn = key_pressed(VK_UP) || key_pressed(VK_DOWN) || key_pressed(VK_LEFT) || key_pressed(VK_RIGHT) ||
                 (pr & (PB_UP | PB_DOWN | PB_LEFT | PB_RIGHT | PB_A | PB_B | PB_X | PB_Y)) || fabsf_(pad_lx()) > 0.5f || fabsf_(pad_ly()) > 0.5f;
    for (int k = '0'; k <= '9' && !keyIn; k++) if (GetAsyncKeyState(k) & 0x8000) keyIn = true;
    if (key_down(VK_RETURN) || key_down(VK_SPACE)) keyIn = true;
    if (keyIn) g_lastInput = now_ms();
    bool input = now_ms() - g_lastInput < 700;
    if (sc != g_screen) {
        if (g_screen == SC_ORDER || g_screen == SC_NGORDER) {
            Team t; read_team(g_user, &t);
            bool distinct = t.ord[0] < 3 && t.ord[1] < 3 && t.ord[2] < 3 && t.ord[0] != t.ord[1] && t.ord[0] != t.ord[2] && t.ord[1] != t.ord[2];
            if (team_full(t) && distinct && (t.mask & 3)) {
                Str s, l; s.init(); l.init();
                for (int k = 0; k < 3; k++) { int mi = t.ord[k]; const char* n = mi >= 0 && mi < 3 ? chara_name(t.mem[mi]) : 0; if (n) { if (l.n) l.add(", "); l.add(n); } }
                s.addf(tr("Reihenfolge: %s.", "Order: %s."), l.c());
                speak(s.c(), false);
                s.free_(); l.free_();
            }
        }
        g_screen = sc; g_screenAt = now_ms();
        if (sc != SC_NONE) {
            read_team(0, &g_team[0]); read_team(1, &g_team[1]);
            enter_screen(sc);
        }
        memcpy(g_slot, cur, sizeof(g_slot)); g_slotOk = true;
        return;
    }
    if (!g_slotOk) { memcpy(g_slot, cur, sizeof(g_slot)); g_slotOk = true; return; }
    if (sc == SC_MODE) tick_mode(cur, input);
    else if (sc == SC_MEMBER) {
        tick_member(cur, input);
        // Figur unter dem Cursor nach dem Aufbau einmal ansagen (Platz aus dem letzten Besuch)
        if (!g_initSaid && now_ms() - g_screenAt > 700) {
            g_initSaid = true;
            if (g_memberSlot < 0) {
                // erster Besuch: Cursorobjekt fuehrt den Wert doppelt (+0x54 und +0x56)
                for (int i = 0; i < NSLOT; i++) if (cur[i][0] < 45 && cur[i][0] == cur[i][1] && rdd(SLOT_LO + i * SLOT_STEP + 4)) { g_memberSlot = i; break; }
                plog("auswahl", "Cursor-Platz geschaetzt: %d", g_memberSlot);
            }
            if (g_lastCell < 0 && g_memberSlot >= 0 && cur[g_memberSlot][0] < 45) {
                g_lastCell = cur[g_memberSlot][0];
                const char* n = chara_name(grid_chara(g_lastCell));
                if (n) speak(n, false);
            }
        }
    }
    else if (sc == SC_ORDER) tick_order();
    else if (sc == SC_NGSELECT) tick_ngselect(input);
    else if (sc == SC_NGORDER) { tick_order(); tick_ngfront(); }
    else if (sc == SC_NGMENU) {
        static const char* const NG[8] = {"Team Play", "Team VS", "Single Play", "Single VS", "Survivor", "Practice", "Option", "Main Menu"};
        int c = rdb(VA_NGCURSOR);
        if (c != g_lastNg && c < 8 && now_ms() - g_screenAt > 300) {
            char b[64]; fmt(b, sizeof(b), tr("%s, %d von 8", "%s, %d of 8"), NG[c], c + 1);
            speak(b, g_lastNg >= 0);
            g_lastNg = c;
        }
    }
    memcpy(g_slot, cur, sizeof(g_slot));
}

// F3: aktuelle Auswahl wiederholen
bool select_repeat() {
    if (g_screen == SC_MEMBER && g_lastCell >= 0) { say_cell(g_lastCell, true); return true; }
    if (g_screen == SC_MODE && g_lastMode >= 0 && mode_name(g_lastMode)) { speak(mode_name(g_lastMode), true); return true; }
    if (g_screen == SC_ORDER || g_screen == SC_NGORDER) { g_orderSaid = false; g_screenAt = 0; g_ngFront = -1; return true; }
    if (g_screen == SC_NGSELECT) { g_ngName[0] = 0; g_ngNamePend[0] = 0; g_ngMode = -1; g_ngModePend = -1; return true; }
    if (g_screen == SC_NGMENU) { g_lastNg = -1; return true; }
    return false;
}
