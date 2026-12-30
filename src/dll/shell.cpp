// Menues der Huelle (Code Mystics, "GUISet"): aktuelles Menue, Fokus, Beschriftung, Wert, Rueckfragen, neue Texte.
// Alle Adressen gelten fuer KingOfFighters98UM_x64.exe (Zeitstempel 0x62033053, kein ASLR).
#include "mod.h"

void speakable(const char* in, Str* o);
void soften_caps(Str* o);

// ------------------------------------------------------------ Adressen
static const uptr VA_ENGINE_CUR = 0x14054ca10;     // GameEngine* (oberste Engine: MenuManager oder KingOfFighters)
static const uptr VT_MENUMANAGER = 0x1403adc78;
static const uptr VT_KOF = 0x1403b9f38;
static const uptr VA_STRTAB = 0x14054ca30;         // aktuelle Texttabelle (strings.txt)
static const uptr FN_LOOKUP = 0x140039220;         // const char* lookup(table oder 0, key)
static const uptr VA_MISSING = 0x14033e9e8;        // "missing string"

struct VtName { uptr vt; const char* name; };
static const VtName VTN[] = {
    {0x1403a90f0, "AchievementsMenu"}, {0x1403a92a0, "AllRankingMenu"}, {0x1403a9648, "BattleSetting"},
    {0x1403a9a60, "Challenge"}, {0x1403a97f0, "ChallengeDesc"}, {0x1403a9c18, "CheatsMenu"}, {0x1403a9d08, "CommandMenu"},
    {0x1403aa7f8, "ControlTestMenu"}, {0x1403aa510, "Controls"}, {0x1403aa978, "CreateGameConfirm"}, {0x1403aaac0, "Credits"},
    {0x1403aad30, "GameSettings"}, {0x1403ab298, "GraphicSetting"}, {0x1403ab3b0, "HelpOptions"}, {0x1403ab580, "LanguageSetting"},
    {0x1403ab688, "LeaderboardsMenu"}, {0x1403ab880, "LiveGameConnect"}, {0x1403aba48, "LiveGameEnd"}, {0x1403abdc8, "LiveGameList"},
    {0x1403ac238, "LiveGameLobby"}, {0x1403ac948, "LiveGameOptions"}, {0x1403aca78, "LiveGameParty"}, {0x1403ace10, "LiveGamePauseMenu"},
    {0x1403acf90, "LiveGameSearchSettings"}, {0x1403ad090, "LiveGameSpectate"}, {0x1403ad230, "LiveGameStart"}, {0x1403ad4b8, "LiveGameType"},
    {0x1403ad5c8, "LivePauseQuitConfirm"}, {0x1403ad7e0, "MainMenu"}, {0x1403ada00, "Menu"}, {0x1403adf28, "NetworkSetting"},
    {0x1403ae058, "OnlineLeaderboard"}, {0x1403ae4d8, "OptionsHowTo1"}, {0x1403ae650, "OptionsHowTo2"}, {0x1403ae850, "OptionsHowTo2Neo"},
    {0x1403ae988, "OptionsHowTo3"}, {0x1403aeaa8, "OptionsHowTo4"}, {0x1403aebc8, "OptionsHowTo4Neo"}, {0x1403aecc0, "PauseMenu"},
    {0x1403aee18, "PauseQuitConfirm"}, {0x1403aef30, "PauseRetryConfirm"}, {0x1403af070, "PopupMenu"}, {0x1403afb98, "PracticePauseMenu"},
    {0x1403afd10, "PracticePauseNeoMenu"}, {0x1403afe18, "RetryConfirm"}, {0x1403aff88, "SaveLoadMenu"}, {0x1403b0090, "SecretOpen"},
    {0x1403b4db0, "SkillsMenu"}, {0x1403b5298, "SoundSetting"}, {0x1403b53c0, "WaitForLanguageChange"}, {0x1403b54c8, "YesNoPopupMenu"},
};
static const char* class_name(uptr vt) {
    for (unsigned i = 0; i < sizeof(VTN) / sizeof(VTN[0]); i++) if (VTN[i].vt == vt) return VTN[i].name;
    return 0;
}

// ------------------------------------------------------------ Texttabelle des Spiels
typedef const char*(__cdecl* Lookup_t)(void*, const char*);
const char* game_string(const char* key) {
    if (!g_exeKnown || !key || !key[0]) return 0;
    if (!rdq(VA_STRTAB)) return 0;
    const char* r = ((Lookup_t)FN_LOOKUP)(0, key);
    if (!r || (uptr)r == VA_MISSING || (uptr)r == 0x14033e9d8) return 0;
    return r;
}

// ------------------------------------------------------------ Ebenen lesen
struct Lay {
    uptr p;
    char name[96];    // +0x48 voller Name (Gruppe:Name)
    char grp[96];     // +0x50 Knopf-/Gruppenname
    char text[400];   // +0x58
    u32 flags;        // +0x08
    int kind;         // +0x60 (1 = Teil eines Knopfes)
    char sub;         // +0x64 ('h' hervorgehoben, 'n' normal, 'b' beides, 'y' Fokusflaeche)
    int x, y;         // +0x68 / +0x6c
    u8 b0, b1;        // +0xbc / +0xbd
    int alpha;        // +0x20
    int set;          // Nummer des GUISets in der Kette
};
static Vec<Lay> g_lay;

static void lay_read(uptr gs) {
    g_lay.clear();
    int setNo = 0;
    // nur das GUISet des aktuellen Menues; ueber +0x18 haengen die GUISets der Menues dahinter
    for (uptr s = gs; s && setNo < 1; s = rdq(s + 0x18), setNo++) {
        int guard = 0;
        for (uptr l = rdq(s + 0x10); l && guard < 1500; l = rdq(l + 0xc0), guard++) {
            Lay L; memset(&L, 0, sizeof(L));
            L.p = l;
            rdstr(rdq(l + 0x48), L.name, sizeof(L.name));
            rdstr(rdq(l + 0x50), L.grp, sizeof(L.grp));
            uptr tp = rdq(l + 0x58);
            if (tp) rdstr(tp, L.text, sizeof(L.text));
            L.flags = rdd(l + 0x08);
            L.kind = (int)rdd(l + 0x60);
            L.sub = (char)rdb(l + 0x64);
            L.x = (int)rdd(l + 0x68); L.y = (int)rdd(l + 0x6c);
            L.b0 = rdb(l + 0xbc); L.b1 = rdb(l + 0xbd);
            L.alpha = (int)rdd(l + 0x20);
            L.set = setNo;
            g_lay.push(L);
        }
    }
}

// Gruppe eines Ebenennamens: Teil vor dem ersten ':'; eigener Name: Teil nach dem letzten ':'
static void name_group(const char* n, char* out, int cap) {
    int i = 0;
    for (; n[i] && n[i] != ':' && i < cap - 1; i++) out[i] = n[i];
    out[i] = 0;
}
static const char* name_own(const char* n) {
    const char* r = n;
    for (const char* s = n; *s; s++) if (*s == ':') r = s + 1;
    return r;
}
static bool text_ok(const char* t) {
    if (!t || !t[0]) return false;
    if (!str_icmp(t, "missing string") || !str_icmp(t, "no string table")) return false;
    // nur Leerzeichen?
    for (const char* s = t; *s; s++) if (*s != ' ') return true;
    return false;
}
static bool is_hint_group(const char* g) {
    return str_find(g, "hint") || !str_icmp(g, "btnback") || !str_icmp(g, "btnbhint") || !str_icmp(g, "btnxhint") ||
           !str_icmp(g, "btnyhint") || !str_icmp(g, "btnstart") || str_starts(g, "nav_") ||
           !str_icmp(g, "btndefault") || !str_icmp(g, "btnclose");   // Tastenleiste unten (Training)
}

// Beschriftung und Wert eines Knopfes (Gruppe). Beschriftung: Text-Ebene, die Teil des Knopfes ist (Art 1,
// Fassung h/n/b), sichtbare bevorzugt. Wert: sichtbare Text-Ebene der Gruppe, die nicht Teil des Knopfes ist (z. B. ":value").
static void item_texts(const char* base, Str* label, Str* value) {
    label->clear(); value->clear();
    const Lay* bestL = 0; const Lay* bestV = 0;
    for (int i = g_lay.n - 1; i >= 0; i--) {
        const Lay& L = g_lay[i];
        if (!text_ok(L.text)) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        char gg[96]; name_group(L.grp, gg, sizeof(gg));
        if (str_icmp(g, base) != 0 && str_icmp(gg, base) != 0) continue;
        const char* own = name_own(L.name);
        bool isLabel = L.kind == 1 || !own[0] || !str_icmp(own, base);
        if (isLabel) {
            // sichtbare Fassung (+0xbc) bevorzugen, sonst die hervorgehobene
            int sc = (L.b0 ? 2 : 0) + (L.sub == 'h' ? 1 : 0);
            int bs = bestL ? (bestL->b0 ? 2 : 0) + (bestL->sub == 'h' ? 1 : 0) : -1;
            if (sc > bs) bestL = &L;
        } else {
            if (!L.b0) continue;
            if (str_starts(own, "arrow") || !str_icmp(own, "left") || !str_icmp(own, "right") || !str_icmp(own, "back")) continue;
            if (!bestV) bestV = &L;
        }
    }
    if (bestL) label->set(bestL->text);
    else {
        const char* t = game_string(base);
        if (t) label->set(t);
    }
    if (bestV) value->set(bestV->text);
}

// Gruppen, deren hervorgehobene Fassung gerade sichtbar ist (Anzeigereihenfolge)
static int highlighted(char out[][96], int cap) {
    int n = 0;
    for (int i = g_lay.n - 1; i >= 0 && n < cap; i--) {
        const Lay& L = g_lay[i];
        if (L.kind != 1 || L.sub != 'h' || !L.b0) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        if (!g[0] || is_hint_group(g)) continue;
        bool dup = false;
        for (int k = 0; k < n; k++) if (!str_icmp(out[k], g)) { dup = true; break; }
        if (!dup) { fmt(out[n], 96, "%s", g); n++; }
    }
    return n;
}

// ------------------------------------------------------------ Zustand
static uptr g_engine, g_mm, g_menu, g_gs, g_focus;
static char g_cls[48];
static char g_focusName[96];
static char g_gsName[64];
static Str g_lastLabel, g_lastValue, g_lastAnnounce;
static u64 g_menuSince, g_focusAt;
static bool g_online;
static int g_engineKind;      // 0 unbekannt, 1 Menue, 2 Spiel
static u64 g_lastPoll;

struct Seen { uptr p; u32 hash; u64 at; };
static Vec<Seen> g_seen;      // bekannte Texte (Ebene, Hash) gegen Wiederholung
static u32 hash_str(const char* s) { u32 h = 2166136261u; for (; *s; s++) { h ^= (u8)*s; h *= 16777619u; } return h; }

bool shell_in_menu() { return g_engineKind == 1 && g_menu; }
bool shell_in_game() { return g_engineKind == 2; }
bool shell_online() { return g_online; }
const char* shell_menu_class() { return g_cls; }

static void say_game_mod(const char* gameText, const char* modSuffix, bool interrupt) {
    // Spieltext mit der Stimme der Spielsprache, Zusatz des Mods mit der Stimme der Mod-Sprache
    if (!gameText || !gameText[0]) { if (modSuffix && modSuffix[0]) speak(modSuffix, interrupt); return; }
    int gl = game_lang();
    if (!modSuffix || !modSuffix[0]) { speak_game(gameText, interrupt); return; }
    if ((gl == LANG_EN && mod_lang() == LANG_EN)) {
        Str s; s.init(); s.add(gameText); s.add(modSuffix); speak(s.c(), interrupt, LANG_EN); s.free_();
        return;
    }
    speak_game(gameText, interrupt);
    speak(modSuffix, false);
}

static void prep(const char* t, Str* o) { speakable(t, o); soften_caps(o); }

// Liste der waehlbaren Eintraege (Gruppen in Ebenenreihenfolge) und Position des Fokus
static int item_position(const char* base, int* total) {
    char groups[64][64]; int gx[64], gy[64]; int n = 0;
    // Die Ebenen liegen in umgekehrter Reihenfolge der Layoutdatei: von hinten zaehlen
    for (int i = g_lay.n - 1; i >= 0 && n < 64; i--) {
        const Lay& L = g_lay[i];
        if (L.kind != 1) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        if (!(str_starts(g, "btn") || str_starts(g, "lst"))) continue;
        if (is_hint_group(g)) continue;
        bool dup = false;
        for (int k = 0; k < n; k++) if (!str_icmp(groups[k], g)) { dup = true; break; }
        if (dup) continue;
        // nur Gruppen mit Beschriftung zaehlen
        Str lab, val; lab.init(); val.init();
        item_texts(g, &lab, &val);
        bool has = !lab.empty();
        lab.free_(); val.free_();
        if (!has) continue;
        // Lage der Beschriftung
        int x = 0x7fffffff, y = 0x7fffffff; bool vis = false;
        for (int j = 0; j < g_lay.n; j++) {
            const Lay& M = g_lay[j];
            if (M.kind != 1 || !M.text[0]) continue;
            char h[96]; name_group(M.name, h, sizeof(h));
            if (str_icmp(h, g)) continue;
            if (M.y < y) y = M.y;
            if (M.x < x) x = M.x;
            if (M.b0 & 1) vis = true;
        }
        // ausgeblendete Punkte (Pausenmenue: Retry, Mission, Challenge Menu) nicht mitzaehlen
        if (!vis && str_icmp(g, base)) continue;
        fmt(groups[n], 64, "%s", g); gx[n] = x; gy[n] = y;
        n++;
    }
    // Einspaltige Listen (alle Beschriftungen fast buendig) nach der Hoehe ordnen
    int minx = 0x7fffffff, maxx = -0x7fffffff; bool allPos = true;
    for (int k = 0; k < n; k++) { if (gy[k] == 0x7fffffff) allPos = false; if (gx[k] < minx) minx = gx[k]; if (gx[k] > maxx) maxx = gx[k]; }
    int inCol = 0;                                   // Eintraege nahe der linken Kante
    for (int k = 0; k < n; k++) if (gx[k] - minx <= 40) inCol++;
    if (n > 1 && allPos && inCol * 10 >= n * 9) {
        for (int a = 1; a < n; a++) for (int c = a; c > 0 && gy[c] < gy[c - 1]; c--) {
            char tmp[64]; memcpy(tmp, groups[c], 64); memcpy(groups[c], groups[c - 1], 64); memcpy(groups[c - 1], tmp, 64);
            int t = gy[c]; gy[c] = gy[c - 1]; gy[c - 1] = t; t = gx[c]; gx[c] = gx[c - 1]; gx[c - 1] = t;
        }
    }
    if (S.verbose) { static char lastBase[96]; if (str_icmp(lastBase, base)) { fmt(lastBase, sizeof(lastBase), "%s", base); Str d; d.init(); for (int k = 0; k < n; k++) d.addf(" %s@%d,%d", groups[k], gx[k], gy[k]); plog("menue", "Positionen (x %d..%d):%s", minx, maxx, d.c()); d.free_(); } }
    int pos = 0;
    for (int k = 0; k < n; k++) if (!str_icmp(groups[k], base)) pos = k + 1;
    *total = n;
    return pos;
}

static void focus_base(const char* fname, char* base, int cap) { name_group(fname, base, cap); }

// Beschriftung "2P" (zweite Zeile einer 1P/2P-Einstellung) um den Namen der Zeile darueber ergaenzen
static void complete_label(const char* base, Str* lab) {
    // Hauptmenue: Zeilen "Arcade Play | 2P VS | CPU VS" (Team) und "Single Play | 2P VS | CPU VS"
    if (str_starts(base, "btn") && (str_ends(base, "2pvs") || str_ends(base, "cpuvs"))) {
        Str r; r.init(); r.add(str_starts(base, "btnsingle") ? "Single " : "Team "); r.add(lab->c()); lab->set(r.c()); r.free_();
        return;
    }
    if (!(lab->eq("2P") || lab->eq("2p"))) return;
    const char* prev = 0; char pg[96] = "";
    for (int i = g_lay.n - 1; i >= 0; i--) {
        const Lay& L = g_lay[i];
        if (L.kind != 1) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        if (!str_icmp(g, base)) break;
        if (str_starts(g, "lst") || str_starts(g, "btn")) { fmt(pg, sizeof(pg), "%s", g); }
    }
    if (!pg[0]) return;
    Str pl, pv; pl.init(); pv.init();
    item_texts(pg, &pl, &pv);
    int n = pl.n;
    if (n > 2 && (str_ends(pl.c(), "1P") || str_ends(pl.c(), "1p"))) {
        Str r; r.init(); r.addn(pl.c(), n - 2); r.add("2P"); lab->set(r.c()); r.free_();
    }
    pl.free_(); pv.free_();
    (void)prev;
}

static void announce_focus(bool withTitle, bool interrupt) {
    char base[96]; focus_base(g_focusName, base, sizeof(base));
    Str lab, val, s, t, title; lab.init(); val.init(); s.init(); t.init(); title.init();
    item_texts(base, &lab, &val);
    complete_label(base, &lab);
    if (withTitle) {
        for (int i = 0; i < g_lay.n; i++) {
            const Lay& L = g_lay[i];
            char g[96]; name_group(L.name, g, sizeof(g));
            if ((str_starts(g, "labscenetitle") || str_starts(g, "txtsubtitle")) && text_ok(L.text)) { prep(L.text, &title); break; }
        }
    }
    if (!title.empty()) { s.add(title.c()); s.add(". "); }
    if (!lab.empty()) { prep(lab.c(), &t); s.add(t.c()); }
    if (!val.empty()) { prep(val.c(), &t); if (!lab.empty()) s.add(": "); s.add(t.c()); }
    int total = 0, pos = item_position(base, &total);
    char suf[64] = "";
    if (pos > 0 && total > 1) fmt(suf, sizeof(suf), tr(", %d von %d", ", %d of %d"), pos, total);
    if (s.empty()) {
        // keine Beschriftung gefunden: Name des Knopfes (Protokoll zeigt, warum)
        plog("menue", "Fokus ohne Text: %s (Basis %s)", g_focusName, base);
    } else {
        say_game_mod(s.c(), suf, interrupt);
        g_lastAnnounce.set(s.c()); g_lastAnnounce.add(suf);
    }
    g_lastLabel.set(lab.c()); g_lastValue.set(val.c());
    plog("menue", "Fokus %s: \"%s\" Wert \"%s\" (%d von %d) %s", g_focusName, lab.c(), val.c(), pos, total, withTitle ? "mit Titel" : "");
    lab.free_(); val.free_(); s.free_(); t.free_(); title.free_();
}

static bool is_popup_class(const char* c) {
    return str_find(c, "Popup") || str_find(c, "Confirm") || !str_cmp(c, "SecretOpen") || !str_cmp(c, "WaitForLanguageChange") ||
           !str_cmp(c, "LiveGameConnect") || !str_cmp(c, "LiveGameStart") || !str_cmp(c, "ChallengeDesc");
}

// Fliesstexte eines Fensters (alles mit Text ausser Knoepfen, Titel und Tastenleiste)
static void body_texts(Str* out) {
    out->clear();
    Str t; t.init();
    for (int i = 0; i < g_lay.n; i++) {
        const Lay& L = g_lay[i];
        if (!text_ok(L.text)) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        if (str_starts(g, "btn") || str_starts(g, "lst") || str_starts(g, "labscenetitle") || str_starts(g, "txtsubtitle")) continue;
        if (is_hint_group(g)) continue;
        if (!L.b0) continue;          // unsichtbar
        prep(L.text, &t);
        if (t.empty()) continue;
        if (str_find(out->c(), t.c())) continue;
        if (!out->empty()) out->add(". ");
        out->add(t.c());
    }
    t.free_();
}

static void dump_layers(const char* why) {
    if (!S.verbose) return;
    plog("menue", "== %s: Menue %s (%p), GUISet %s (%p), %d Ebenen, Fokus %s", why, g_cls, (void*)g_menu, g_gsName, (void*)g_gs, g_lay.n, g_focusName);
    for (int i = 0; i < g_lay.n; i++) {
        const Lay& L = g_lay[i];
        plog("menue", "  [%d.%d] name \"%s\" grp \"%s\" art %d/%c fl %x a %d xy %d,%d b %d/%d text \"%s\"", L.set, i, L.name, L.grp, L.kind,
             L.sub ? L.sub : '-', L.flags, L.alpha, L.x, L.y, L.b0, L.b1, L.text);
    }
}

// Neue oder geaenderte Texte im aktuellen Menue (Meldungen, Werte ausserhalb des Fokus)
static void watch_texts(bool announce) {
    u64 t = now_ms();
    char base[96]; focus_base(g_focusName, base, sizeof(base));
    Str news; news.init(); Str p; p.init();
    int cnt = 0;
    for (int i = 0; i < g_lay.n; i++) {
        const Lay& L = g_lay[i];
        if (!text_ok(L.text)) continue;
        u32 h = hash_str(L.text);
        bool found = false, changed = false;
        for (int k = 0; k < g_seen.n; k++) {
            if (g_seen[k].p == L.p) { found = true; if (g_seen[k].hash != h) { changed = true; g_seen[k].hash = h; g_seen[k].at = t; } break; }
        }
        if (!found) { Seen s; s.p = L.p; s.hash = h; s.at = t; g_seen.push(s); }
        if (!changed) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        plog("texte", "%s/%s: \"%s\"", g_cls, L.name, L.text);
        if (!announce || !S.readTexts) continue;
        if (!str_icmp(g, base)) continue;            // Fokus: eigene Ansage
        if (is_hint_group(g)) continue;
        if (!L.b0) continue;
        if (cnt >= 4) continue;
        prep(L.text, &p);
        if (p.empty()) continue;
        // Zahlenzaehler (Ping, Zeit) nicht sprechen
        int digits = 0, letters = 0;
        for (const char* c = p.c(); *c; c++) { if (is_digit(*c)) digits++; else if (*c != ' ' && *c != ':' && *c != '%') letters++; }
        if (digits > 0 && letters == 0) continue;
        if (!news.empty()) news.add(". ");
        news.add(p.c());
        cnt++;
    }
    if (!news.empty()) speak_game(news.c(), false);
    news.free_(); p.free_();
}

// ------------------------------------------------------------ Takt
void shell_tick() {
    if (!g_exeKnown) return;
    u64 t = now_ms();
    if (t - g_lastPoll < 70) return;
    g_lastPoll = t;
    uptr eng = rdq(VA_ENGINE_CUR);
    uptr evt = eng ? rdq(eng) : 0;
    int kind = evt == VT_MENUMANAGER ? 1 : (evt == VT_KOF ? 2 : 0);
    if (eng != g_engine || kind != g_engineKind) {
        plog("zustand", "Engine %p Vtable %p -> %s", (void*)eng, (void*)evt, kind == 1 ? "Menue" : (kind == 2 ? "Spiel" : "unbekannt"));
        static bool menuSeen, hintSaid;
        if (kind == 1) menuSeen = true;
        if (kind == 2 && !menuSeen && !hintSaid) {
            hintSaid = true;
            speak(tr("Vorspann und Titelbild. Mit Start geht es zum Hauptmenü.", "Intro and title screen. Press start for the main menu."), false);
        }
        g_engine = eng; g_engineKind = kind;
    }
    if (kind != 1) {
        if (g_menu) { g_menu = 0; g_gs = 0; g_focus = 0; g_cls[0] = 0; g_focusName[0] = 0; g_seen.clear(); }
        return;
    }
    uptr mm = eng;
    uptr menu = rdq(mm + 0x30);
    uptr mvt = menu ? rdq(menu) : 0;
    const char* cn = class_name(mvt);
    if (!menu || !cn) {
        if (g_menu) { g_menu = 0; g_cls[0] = 0; }
        return;
    }
    // waehrend einer Ueberblendung zwischen Menues (+0xfd) erst das neue Menue abwarten
    uptr gs = rdq(menu + 0x18);
    bool newMenu = menu != g_menu || str_cmp(cn, g_cls) != 0;
    if (newMenu) {
        g_mm = mm; g_menu = menu; g_gs = gs; fmt(g_cls, sizeof(g_cls), "%s", cn);
        g_menuSince = t; g_seen.clear(); g_focus = 0; g_focusName[0] = 0;
        g_gsName[0] = 0; if (gs) rdstr(rdq(gs + 0x08), g_gsName, sizeof(g_gsName));
        if (str_starts(cn, "Live")) { if (!g_online) logf("Online: Online-Bereich betreten (%s).", cn); g_online = true; }
        if (!str_cmp(cn, "MainMenu") && g_online) { g_online = false; logf("Online: Online-Bereich verlassen."); }
        logf("Menue: %s (GUISet %s)", cn, g_gsName);
        plog("zustand", "Menue %s (%p) GUISet %s", cn, (void*)menu, g_gsName);
    }
    if (!gs) return;
    if (gs != g_gs) { g_gs = gs; rdstr(rdq(gs + 0x08), g_gsName, sizeof(g_gsName)); g_seen.clear(); }
    lay_read(gs);
    uptr fl = rdq(gs + 0x28);
    char fname[96] = "";
    if (fl) rdstr(rdq(fl + 0x50), fname, sizeof(fname));
    {
        // Ersatz ueber die sichtbare Hervorhebung (z. B. rollende Listen, in denen der Fokuszeiger leer ist)
        static char prevHi[16][96]; static int prevN;
        char hi[16][96]; int hn = highlighted(hi, 16);
        char fb[96]; name_group(fname, fb, sizeof(fb));
        bool fHi = false;
        for (int k = 0; k < hn; k++) if (!str_icmp(hi[k], fb)) fHi = true;
        if (hn > 0 && (!fname[0] || !fHi)) {
            int pick = -1;
            for (int k = 0; k < hn && pick < 0; k++) {
                bool was = false;
                for (int j = 0; j < prevN; j++) if (!str_icmp(prevHi[j], hi[k])) was = true;
                if (!was) pick = k;
            }
            if (pick < 0) {
                char cur[96]; name_group(g_focusName, cur, sizeof(cur));
                for (int k = 0; k < hn; k++) if (!str_icmp(hi[k], cur)) pick = k;
            }
            if (pick < 0) pick = 0;
            fmt(fname, sizeof(fname), "%s", hi[pick]);
            fl = 1;   // Kennung: Fokus aus der Hervorhebung
        }
        for (int k = 0; k < hn; k++) fmt(prevHi[k], 96, "%s", hi[k]);
        prevN = hn;
    }
    bool focusChanged = str_cmp(fname, g_focusName) != 0;
    if (newMenu) {
        dump_layers("Neues Menue");
        watch_texts(false);
        g_focus = fl; fmt(g_focusName, sizeof(g_focusName), "%s", fname);
        if (is_popup_class(cn)) {
            Str b; b.init(); body_texts(&b);
            if (!b.empty()) speak_game(b.c(), true);
            b.free_();
            if (fname[0]) announce_focus(false, false);
        } else if (fname[0]) announce_focus(true, true);
        else {
            Str b; b.init(); body_texts(&b);
            if (!b.empty()) speak_game(b.c(), true);
            b.free_();
        }
        g_focusAt = t;
        return;
    }
    if (focusChanged) {
        g_focus = fl; fmt(g_focusName, sizeof(g_focusName), "%s", fname);
        g_focusAt = t;
        if (fname[0]) announce_focus(false, true);
        watch_texts(false);
        return;
    }
    // gleicher Fokus: Wert geaendert?
    if (fname[0]) {
        char base[96]; focus_base(fname, base, sizeof(base));
        Str lab, val; lab.init(); val.init();
        item_texts(base, &lab, &val);
        complete_label(base, &lab);
        if (!val.eq(g_lastValue.c()) && !val.empty()) {
            Str p; p.init(); prep(val.c(), &p);
            speak_game(p.c(), true);
            plog("menue", "Wert %s: \"%s\"", fname, val.c());
            g_lastAnnounce.set(lab.c()); g_lastAnnounce.add(": "); g_lastAnnounce.add(p.c());
            p.free_();
        } else if (!lab.eq(g_lastLabel.c()) && !lab.empty()) {
            // Beschriftung desselben Knopfes hat sich geaendert (z. B. Seite einer Hilfe)
            Str p; p.init(); prep(lab.c(), &p); speak_game(p.c(), true); p.free_();
        }
        g_lastValue.set(val.c()); g_lastLabel.set(lab.c());
        lab.free_(); val.free_();
    }
    watch_texts(t - g_menuSince > 600);
}

// ------------------------------------------------------------ Abruf
void shell_repeat() {
    if (!shell_in_menu() || !g_focusName[0]) { speech_repeat(); return; }
    lay_read(g_gs);
    announce_focus(true, true);
}
void shell_read_screen() {
    if (!shell_in_menu()) return;
    lay_read(g_gs);
    Str all, t; all.init(); t.init();
    for (int i = 0; i < g_lay.n; i++) {
        const Lay& L = g_lay[i];
        if (!text_ok(L.text) || !L.b0) continue;
        prep(L.text, &t);
        if (t.empty() || str_find(all.c(), t.c())) continue;
        if (!all.empty()) all.add(". ");
        all.add(t.c());
    }
    if (all.empty()) speak(tr("Kein Text gefunden.", "No text found."), true);
    else speak_game(all.c(), true);
    all.free_(); t.free_();
}
// Tastenleiste des Menues (OK, Zurueck ...)
bool shell_helpbar() {
    if (!shell_in_menu()) return false;
    lay_read(g_gs);
    Str all, t; all.init(); t.init();
    for (int i = 0; i < g_lay.n; i++) {
        const Lay& L = g_lay[i];
        if (!text_ok(L.text)) continue;
        char g[96]; name_group(L.name, g, sizeof(g));
        if (!is_hint_group(g)) continue;
        prep(L.text, &t);
        if (t.empty() || str_find(all.c(), t.c())) continue;
        if (!all.empty()) all.add(". ");
        all.add(t.c());
    }
    bool ok = !all.empty();
    if (ok) speak_game(all.c(), true);
    all.free_(); t.free_();
    return ok;
}
void shell_mark(Str* o) {
    o->addf("Engine %s, Menue %s (%p), GUISet %s, Fokus %s", g_engineKind == 1 ? "Menue" : (g_engineKind == 2 ? "Spiel" : "?"), g_cls,
            (void*)g_menu, g_gsName, g_focusName);
    if (shell_in_menu()) { lay_read(g_gs); dump_layers("Markierung"); }
}
void shell_init() {
    g_lay.init(); g_seen.init(); g_lastLabel.init(); g_lastValue.init(); g_lastAnnounce.init();
}
