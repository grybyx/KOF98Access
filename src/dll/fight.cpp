// Kampf: Werte der Kaempfer aus dem Arbeitsspeicher des uebersetzten Spielcodes.
// Kaempferbloecke wie beim Neo-Geo-Original (0x108100/0x108300), hier fest bei 0x1419eb280 (P1) und 0x1419eb480 (P2):
//   +0x00 Programmzaehler (u32), +0x1a x (s16, ganze Pixel), +0x22 y (s16), +0x31 Blickrichtung (Byte),
//   +0x70 Figuren-ID (Byte), +0x138 Energie (u16; voll 0x77 in UM, 0x67 im Neo-Geo-Modus), +0xe8 Power-Leiste (Byte),
//   +0x1d6 Ura-Kennung (Byte), +0x1e3 Power-Vorrat (Byte).
// Spielmodus 0x1419efe7c (6 Training, 8 Titel/Menue), Neo-Geo-Modus 0x140797040.
#include "mod.h"

const char* chara_name(int id);
void chara_name_full(int id, int ura, Str* o);
bool shell_in_game();
bool select_armed();

static const uptr VA_P[2] = {0x1419eb280, 0x1419eb480};
static const uptr VA_MODE = 0x1419efe7c;
static const uptr VA_NEO = 0x140797040;
static const uptr VA_SCENE = 0x1419f537a;
static const uptr VA_MAINPC = 0x1419eb680;
// Haupt-PC (UM-Modus): 0x100a3a..0x100a5d Kampfaufbau/Intro/"Ready", 0x100a5e Kampf laeuft (Steuerung frei), 0x100a5f K.o./Rundenende
static const u32 PC_PRE0 = 0x100a3a, PC_FIGHT = 0x100a5e;
// zwischen Runden/Kaempfern: 0x101100..0x10115f (Auftritt des naechsten Kaempfers), danach wieder 0x100a5b
// Kampfbildschirm (UM und Neo-Geo-Modus gleich): Aufbau, Kampf, Rundenende, Auftritt naechster Kaempfer
static bool pc_fightscreen(u32 p) {
    return (p >= 0x100a3a && p <= 0x100aff) || (p >= 0x101100 && p < 0x101160) || (p >= 0x1045d0 && p <= 0x1045df);
}
static bool pc_pre(u32 p) { return (p >= PC_PRE0 && p < PC_FIGHT) || (p >= 0x101100 && p < 0x101160); }

struct Fighter {
    u32 pc;
    int id, ura;
    int hp;
    int x, y;
    int dir;
    int meter, stock;
    u16 hpRaw; u32 xRaw, yRaw; u8 m0, m1, s2;
};

static bool read_fighter(int i, Fighter* f) {
    memset(f, 0, sizeof(*f));
    uptr b = VA_P[i];
    u8 buf[0x200];
    if (!rd(buf, b, sizeof(buf))) return false;
    f->pc = *(u32*)(buf + 0);
    f->id = buf[0x70];
    f->ura = buf[0x1d6];
    f->hpRaw = *(u16*)(buf + 0x138);
    f->hp = (short)f->hpRaw;              // beim K.o. negativ (0xfffe)
    if (f->hp < 0) f->hp = 0;
    f->xRaw = *(u32*)(buf + 0x18); f->yRaw = *(u32*)(buf + 0x20);
    f->x = (short)*(u16*)(buf + 0x1a);
    f->y = (short)*(u16*)(buf + 0x22);
    f->dir = buf[0x30];
    f->m0 = buf[0xe8]; f->m1 = buf[0xe9];
    f->meter = buf[0xe9];
    f->s2 = buf[0x1e2];
    f->stock = buf[0x1e3];
    return true;
}
static bool plausible(const Fighter& f) {
    // x == 0: Kaempfer noch nicht aufgestellt (Neo-Geo-Modus zu Beginn von 0x100a3a)
    return f.pc != 0 && f.id < 0x40 && f.hp <= 0x90 && f.x > 0 && f.x < 0x1000;
}

// ------------------------------------------------------------ Zustand
static bool g_screen;          // Kampfbildschirm (beide Kaempfer gueltig, nicht im Titel)
static bool g_fight;           // Runde laeuft, Steuerung frei
static int g_hpMax = 0x77;
static int g_me = -1;
static int g_score[2];
static int g_prevX[2];
static u64 g_prevXAt;
static u64 g_screenAt, g_roundAt, g_fightAt, g_lastTone, g_sideAt, g_lastHpChange;
static int g_side;
static int g_startDist = 100;
static int g_ground = 0x7fff;
static bool g_groundSet;
static int g_lastId[2] = {-1, -1}, g_lastUra[2];
static int g_lastHp[2] = {-1, -1};
static int g_lastStock[2] = {-1, -1};
static bool g_lowSaid, g_weakSaid, g_resultSaid;
static int g_round;
static int g_mode = -1, g_neo = -1;
static u32 g_mainPc, g_pc[2];
static int g_scene = -1;
static int g_stableX[2]; static u64 g_stableSince;
static bool g_roundArmed;      // Rundenbeginn erkannt, Steuerung noch nicht frei
static int g_moveCount;
static int g_roundHp[2];
static int g_follow;

int fight_mode() { return g_mode; }
bool fight_neo() { return g_neo == 1; }
u32 fight_mainpc() { return g_mainPc; }
bool battle_fighting() { return g_fight; }
bool battle_active() { return g_screen; }

int fight_my_side() {
    if (S.playerSide == 1) return 0;
    if (S.playerSide == 2) return 1;
    return g_me >= 0 ? g_me : 0;
}
static int me() {
    if (S.playerSide == 1) return 0;
    if (S.playerSide == 2) return 1;
    return g_me >= 0 ? g_me : 0;
}
static float frac(int v, int m) { return m > 0 ? clampf((float)v / (float)m, 0, 1) : 0; }

static void name_of(const Fighter& f, Str* o) { chara_name_full(f.id, f.ura, o); }

// Wer ist der Spieler? Der Kaempfer, der sich mit dem eigenen Stick bewegt.
static void learn_side(Fighter* f) {
    if (S.playerSide != 0 || g_me >= 0) return;
    u64 t = now_ms();
    if (t - g_prevXAt < 100) return;
    float lx = pad_raw_lx();
    int dir = lx > 0.6f ? 1 : (lx < -0.6f ? -1 : 0);
    if (key_down(VK_LEFT)) dir = -1; else if (key_down(VK_RIGHT)) dir = 1;
    if (g_prevXAt && dir) {
        for (int i = 0; i < 2; i++) {
            int dx = f[i].x - g_prevX[i];
            if (dx * dir > 0) g_score[i]++;
            else if (dx * dir < 0) g_score[i]--;
        }
        if (g_score[0] - g_score[1] >= 5 || g_score[1] - g_score[0] >= 5) {
            g_me = g_score[0] > g_score[1] ? 0 : 1;
            logf("Kampf: eigener Kaempfer erkannt: Spieler %d (Punkte %d/%d).", g_me + 1, g_score[0], g_score[1]);
            plog("kampf", "Eigener Kaempfer: Spieler %d (Punkte %d/%d)", g_me + 1, g_score[0], g_score[1]);
        }
    }
    g_prevX[0] = f[0].x; g_prevX[1] = f[1].x; g_prevXAt = t;
}

static void announce_lineup(Fighter* f, bool first) {
    int m = me(), o = 1 - m;
    Str s, a, b; s.init(); a.init(); b.init();
    name_of(f[m], &a); name_of(f[o], &b);
    if (first) s.addf(tr("Du: %s. Gegner: %s.", "You: %s. Opponent: %s."), a.c(), b.c());
    else {
        if (f[m].id != g_lastId[m] || f[m].ura != g_lastUra[m]) s.addf(tr("Dein nächster Kämpfer: %s. ", "Your next fighter: %s. "), a.c());
        if (f[o].id != g_lastId[o] || f[o].ura != g_lastUra[o]) s.addf(tr("Nächster Gegner: %s.", "Next opponent: %s."), b.c());
    }
    if (!s.empty() && S.roundInfo) speak(s.c(), false);
    s.free_(); a.free_(); b.free_();
}

static void round_begin(Fighter* f, u64 t) {
    g_round++;
    g_roundAt = t; g_roundArmed = true; g_fight = false;
    g_lowSaid = g_weakSaid = g_resultSaid = false;
    g_side = 0; g_moveCount = 0; g_groundSet = false; g_ground = 0x7fff;
    g_stableX[0] = f[0].x; g_stableX[1] = f[1].x; g_stableSince = t;
    g_roundHp[0] = f[0].hp; g_roundHp[1] = f[1].hp; g_follow = 0;
    int d = iabs(f[0].x - f[1].x);
    g_startDist = d > 20 ? d : 100;
    if (f[0].hp > g_hpMax) g_hpMax = f[0].hp;
    if (f[1].hp > g_hpMax) g_hpMax = f[1].hp;
    bool first = g_lastId[0] < 0 || g_round == 1;
    plog("kampf", "Rundenbeginn %d: Modus %d Neo %d, P1 id %d ura %d LP %d x %d y %d, P2 id %d ura %d LP %d x %d y %d (max %d)",
         g_round, g_mode, g_neo, f[0].id, f[0].ura, f[0].hp, f[0].x, f[0].y, f[1].id, f[1].ura, f[1].hp, f[1].x, f[1].y, g_hpMax);
    announce_lineup(f, first);
    for (int i = 0; i < 2; i++) { g_lastId[i] = f[i].id; g_lastUra[i] = f[i].ura; }
}

static void fight_start(Fighter* f, u64 t, const char* why) {
    if (g_fight) return;
    g_fight = true; g_roundArmed = false; g_fightAt = t;
    if (S.fightStartTone) play(SND_FIGHT, 0);
    int m = me();
    g_side = f[1 - m].x >= f[m].x ? 1 : -1;
    g_ground = f[0].y; g_groundSet = true;
    plog("kampf", "Kampf frei (%s): P1 x %d y %d, P2 x %d y %d, Abstand %d", why, f[0].x, f[0].y, f[1].x, f[1].y, iabs(f[0].x - f[1].x));
}

static void round_end(Fighter* f, const char* why) {
    if (g_resultSaid) { g_fight = false; return; }
    g_resultSaid = true;
    g_fight = false; g_roundArmed = false;
    int m = me(), o = 1 - m;
    plog("kampf", "Rundenende (%s): eigene LP %d, Gegner %d", why, f[m].hp, f[o].hp);
    if (!S.roundInfo) return;
    if (f[m].hp <= 0 && f[o].hp <= 0) { speak(tr("Doppel-K.o.", "Double K.O."), false); return; }
    bool won = f[o].hp <= 0 || f[m].hp > f[o].hp;
    if (f[m].hp == f[o].hp) { speak(tr("Unentschieden.", "Draw."), false); return; }
    play(won ? SND_ROUND_WON : SND_ROUND_LOST, 0);
    Str s; s.init(); Str n; n.init();
    name_of(f[won ? o : m], &n);
    if (won) s.addf(tr("Gewonnen gegen %s", "You beat %s"), n.c());
    else s.addf(tr("%s ist besiegt", "%s is defeated"), n.c());
    if (won && f[m].hp >= g_roundHp[m]) s.add(tr(", perfekt", ", perfect"));
    s.add(".");
    speak(s.c(), false);
    s.free_(); n.free_();
}

// ------------------------------------------------------------ Zustandsprotokoll (zum Finden weiterer Werte)
static void watch_state(Fighter* f, bool ok0, bool ok1) {
    int mode = rdb(VA_MODE), neo = rdb(VA_NEO), scene = rdb(VA_SCENE);
    u32 mpc = rdd(VA_MAINPC);
    if (mode != g_mode || neo != g_neo || scene != g_scene || mpc != g_mainPc || (ok0 && f[0].pc != g_pc[0] && S.verbose > 1) ) {
        plog("zustand", "Modus %d Neo %d Szene %d Haupt-PC %x | P1 pc %x id %d LP %d x %d y %d | P2 pc %x id %d LP %d x %d y %d",
             mode, neo, scene, mpc, f[0].pc, f[0].id, f[0].hp, f[0].x, f[0].y, f[1].pc, f[1].id, f[1].hp, f[1].x, f[1].y);
        if (neo != g_neo && neo >= 0 && g_neo >= 0) logf("Neo-Geo-Modus: %d", neo);
        if (mpc != g_mainPc && S.roundInfo) {
            // Bildschirme nach dem Kampf (UM-Modus)
            if (mpc == 0x104a6e) speak(tr("Verloren. Weiter? Drücke Start.", "You lose. Continue? Press Start."), false);
            else if (mpc == 0x104aa6) speak(tr("Spiel vorbei.", "Game over."), false);
        }
        g_mode = mode; g_neo = neo; g_scene = scene; g_mainPc = mpc; g_pc[0] = f[0].pc; g_pc[1] = f[1].pc;
        g_hpMax = neo == 1 ? 0x67 : 0x77;
    }
}

// ------------------------------------------------------------ Takt
void battle_tick() {
    if (!g_exeKnown) return;
    u64 t = now_ms();
    Fighter f[2];
    bool ok0 = read_fighter(0, &f[0]), ok1 = read_fighter(1, &f[1]);
    watch_state(f, ok0, ok1);
    bool inGame = shell_in_game();
    bool valid = ok0 && ok1 && plausible(f[0]) && plausible(f[1]) && g_mode != 8 && (f[0].hp > 0 || f[1].hp > 0 || g_screen) &&   // Doppel-K.o.: beide 0, Bildschirm bleibt
                 (select_armed() || g_mode == 6 || g_mode == 7) && (g_mode == 6 || pc_fightscreen(g_mainPc));
    // Pause (Menue ueber dem Kampf): Zustand behalten, nur keine Toene
    if (!inGame && g_screen && valid) return;
    bool screen = inGame && valid;
    if (screen != g_screen) {
        g_screen = screen;
        plog("kampf", "Kampfbildschirm %s (Modus %d)", screen ? "ja" : "nein", g_mode);
        if (screen) { g_screenAt = t; g_round = 0; g_lastId[0] = g_lastId[1] = -1; if (S.playerSide == 0) { g_me = -1; g_score[0] = g_score[1] = 0; g_prevXAt = 0; } }
        else { g_fight = false; g_roundArmed = false; }
    }
    if (!screen) return;

    // Rundenbeginn: beide Energien voll (oder neu gefuellt)
    bool bothFull = f[0].hp >= g_hpMax && f[1].hp >= g_hpMax;
    bool refilled = (g_lastHp[0] >= 0 && f[0].hp > g_lastHp[0] + 8) || (g_lastHp[1] >= 0 && f[1].hp > g_lastHp[1] + 8);
    bool idChanged = (g_lastId[0] >= 0 && (f[0].id != g_lastId[0] || f[0].ura != g_lastUra[0])) ||
                     (g_lastId[1] >= 0 && (f[1].id != g_lastId[1] || f[1].ura != g_lastUra[1]));
    bool bothAlive = f[0].hp > 0 && f[1].hp > 0;
    if (g_mode == 6) {
        if (g_round == 0) round_begin(f, t);              // Training: keine Runden
    } else if (!g_roundArmed && !g_fight) {
        // erste Runde: beide voll; spaetere Runden (Sieger behaelt seine Energie): neuer Kaempfer oder aufgefuellt
        if ((g_round == 0 && bothFull) || (g_round > 0 && bothAlive && (bothFull || refilled || idChanged))) round_begin(f, t);
    } else if (g_fight && bothAlive && (refilled || idChanged)) {
        plog("kampf", "Rundenende ohne K.o. erkannt (Zeit oder unbekannt)");
        g_fight = false;
        round_begin(f, t);
    }

    // Kampf frei: Energie sinkt, eine Figur bewegt sich nach ruhiger Aufstellung, Figur folgt dem Stick, oder Ersatzzeit
    if (g_roundArmed && !g_fight) {
        // folgt eine Figur dem Stick?
        static int fx[2]; static u64 fat;
        if (t - fat >= 100) {
            float lx = pad_raw_lx();
            int dir = lx > 0.6f ? 1 : (lx < -0.6f ? -1 : 0);
            if (key_down(VK_LEFT)) dir = -1; else if (key_down(VK_RIGHT)) dir = 1;
            if (fat && dir) for (int i = 0; i < 2; i++) if ((f[i].x - fx[i]) * dir > 0) g_follow++;
            fx[0] = f[0].x; fx[1] = f[1].x; fat = t;
        }
        if (f[0].x != g_stableX[0] || f[1].x != g_stableX[1]) {
            if (t - g_stableSince >= 500) g_moveCount++;
            g_stableX[0] = f[0].x; g_stableX[1] = f[1].x; g_stableSince = t;
        }
        if (g_mainPc == PC_FIGHT) fight_start(f, t, "Spiel: Kampf laeuft");
        else if (pc_pre(g_mainPc) && g_mode != 6) { /* Intro: warten */ }
        else if (f[0].hp < g_roundHp[0] || f[1].hp < g_roundHp[1]) fight_start(f, t, "Treffer");
        else if (g_mode == 6) fight_start(f, t, "Training");
        else if (pc_fightscreen(g_mainPc)) { /* Kampf beginnt erst mit Haupt-PC 0x100a5e */ }
        else if (g_follow >= 3 && t - g_roundAt > 1000) fight_start(f, t, "Figur folgt dem Stick");
        else if (g_moveCount >= 1 && t - g_roundAt > 1500) fight_start(f, t, "Bewegung nach Aufstellung");
        else if (t - g_roundAt > 9000) fight_start(f, t, "Ersatzzeit 9 s");
    }
    learn_side(f);

    // Energieaenderungen protokollieren
    static int ls2[2] = {-1, -1}, lst[2] = {-1, -1};
    for (int i = 0; i < 2; i++) {
        if (f[i].s2 != ls2[i] || f[i].stock != lst[i]) {
            if (S.verbose && ls2[i] >= 0) plog("kampf", "P%d Vorrat-Kandidaten 1e2 %d -> %d, 1e3 %d -> %d, Leiste %d", i + 1, ls2[i], f[i].s2, lst[i], f[i].stock, f[i].meter);
            ls2[i] = f[i].s2; lst[i] = f[i].stock;
        }
        if (f[i].hp != g_lastHp[i]) {
            if (S.verbose) plog("kampf", "P%d LP %d (roh %x) x %d y %d Blick %d Leiste %d Vorrat %d/%d, P%d x %d y %d", i + 1, f[i].hp, f[i].hpRaw, f[i].x,
                                f[i].y, f[i].dir, f[i].meter, f[i].s2, f[i].stock, 2 - i, f[1 - i].x, f[1 - i].y);
            if (f[i].hp != g_lastHp[i]) g_lastHpChange = t;
            g_lastHp[i] = f[i].hp;
        }
    }
    if (!g_fight) return;

    int m = me(), o = 1 - m;
    Fighter& mine = f[m];
    Fighter& opp = f[o];

    // Rundenende: Energie 0
    if (mine.hp <= 0 || opp.hp <= 0) { round_end(f, "K.O."); return; }
    // Kampfphase verlassen (Zeit abgelaufen): nach Energie werten
    if (g_mainPc > PC_FIGHT && g_mainPc < PC_FIGHT + 0x40 && g_mode != 6 && t - g_fightAt > 1000) { round_end(f, "Spiel: Rundenende"); return; }

    if (!g_groundSet) { g_ground = opp.y; g_groundSet = true; }
    int dx = opp.x - mine.x;
    int dist = iabs(dx);

    // Seitenwechsel: Hysterese 12 Pixel, neue Seite muss 300 ms bestehen (Würfe, Sprünge über den Gegner
    // und Gedränge in der Ecke drehen dx kurz um), mindestens 600 ms zwischen zwei Glocken
    static int candSide = 0; static u64 candAt = 0;
    int raw = dx > 12 ? 1 : (dx < -12 ? -1 : g_side);
    if (raw != candSide) { candSide = raw; candAt = t; }
    int side = g_side;
    if (candSide != g_side && t - candAt >= 300 && t - g_sideAt >= 600) side = candSide;
    if (g_side == 0) side = raw;
    if (side != g_side && g_side != 0 && t - g_fightAt > 500) {
        g_sideAt = t;
        if (S.sideSwitch >= 1) play(SND_SIDE_BELL, side > 0 ? 1.0f : -1.0f);
        if (S.sideSwitch == 2) speak(side > 0 ? tr("Gegner rechts", "Opponent right") : tr("Gegner links", "Opponent left"), true);
        plog("kampf", "Seitenwechsel: Gegner jetzt %s (dx %d)", side > 0 ? "rechts" : "links", dx);
    }
    g_side = side;

    // Peilton
    if (S.oppTone && !speech_busy()) {
        float rel = g_startDist > 0 ? (float)dist / (float)g_startDist : 1;
        int interval = (int)(60 + 300 * clampf(rel, 0, 1.5f));
        if (interval > 1000) interval = 1000;
        if (t - g_lastTone >= (u64)interval) {
            g_lastTone = t;
            float pan = dx >= 0 ? 1 : -1;
            pan *= clampf((float)dist / 120.0f, 0.45f, 1.0f);
            float k = 0.65f + 1.05f * frac(opp.hp, g_hpMax);
            bool air = iabs(opp.y - g_ground) > 16;
            play_ex(air ? SND_OPP_AIR : SND_OPP, pan, k, S.oppToneVol / 100.0f);
        }
    }

    // Energie
    float mf = frac(mine.hp, g_hpMax), of = frac(opp.hp, g_hpMax);
    if (mf > 0.5f) g_lowSaid = false;           // Training: Energie wird wieder aufgefuellt
    if (of > 0.5f) g_weakSaid = false;
    if (S.lowHealth && !g_lowSaid && mf > 0 && mf < 0.25f) { g_lowSaid = true; play(SND_LOW_HEALTH, 0); speak(tr("Wenig Energie", "Low health"), false); }
    if (S.oppWeak && !g_weakSaid && of > 0 && of < 0.25f) {
        g_weakSaid = true; play(SND_OPP_WEAK, dx >= 0 ? 0.8f : -0.8f); speak(tr("Gegner geschwächt", "Opponent weak"), false);
    }
    // Power-Vorrat (Advanced: Stufen; Extra: MAX)
    if (S.meterInfo && mine.stock >= 0 && mine.stock <= 5) {
        if (g_lastStock[m] >= 0 && mine.stock > g_lastStock[m]) {
            play(SND_METER, 0);
            char b[64]; fmt(b, sizeof(b), tr("Power %d", "Power %d"), mine.stock);
            speak(b, false);
        }
    }
    g_lastStock[0] = f[0].stock; g_lastStock[1] = f[1].stock;
}

// ------------------------------------------------------------ Abruf
void battle_status() {
    Fighter f[2];
    if (!(read_fighter(0, &f[0]) && read_fighter(1, &f[1])) || !g_screen) {
        speak(tr("Gerade kein Kampf.", "No fight right now."), true);
        return;
    }
    int m = me(), o = 1 - m;
    Str s, a, b; s.init(); a.init(); b.init();
    name_of(f[m], &a); name_of(f[o], &b);
    s.addf(tr("Du, %s: %d Prozent", "You, %s: %d percent"), a.c(), (int)(frac(f[m].hp, g_hpMax) * 100 + 0.5f));
    if (f[m].stock > 0 && f[m].stock <= 5) s.addf(tr(", Power %d", ", power %d"), f[m].stock);
    if (f[m].meter > 0 && f[m].meter <= 0x80) s.addf(tr(", Leiste %d Prozent", ", gauge %d percent"), f[m].meter * 100 / 0x80);
    s.addf(tr(". Gegner, %s: %d Prozent", ". Opponent, %s: %d percent"), b.c(), (int)(frac(f[o].hp, g_hpMax) * 100 + 0.5f));
    int dx = f[o].x - f[m].x;
    s.addf(tr(", %s, Abstand %d", ", %s, distance %d"), dx >= 0 ? tr("rechts", "right") : tr("links", "left"), iabs(dx));
    s.add(".");
    if (S.playerSide == 0 && g_me < 0 && g_mode == 3) s.add(tr(" Deine Seite ist noch nicht erkannt, bewege dich kurz.", " Your side is not detected yet, move briefly."));
    speak(s.c(), true);
    plog("kampf", "Status: %s (Modus %d, Kampf %d)", s.c(), g_mode, g_fight);
    s.free_(); a.free_(); b.free_();
}

void battle_mark(Str* o) {
    Fighter f[2];
    bool ok0 = read_fighter(0, &f[0]), ok1 = read_fighter(1, &f[1]);
    o->addf("Kampf: Modus %d Neo %d Szene %d Haupt-PC %x, Bildschirm %d, Kampf %d, ich P%d (Punkte %d/%d), Boden %d, max %d",
            g_mode, g_neo, g_scene, g_mainPc, g_screen, g_fight, me() + 1, g_score[0], g_score[1], g_ground, g_hpMax);
    for (int i = 0; i < 2; i++) {
        if (!(i ? ok1 : ok0)) { o->addf("; P%d nicht lesbar", i + 1); continue; }
        o->addf("; P%d pc %x id %d ura %d LP %d (%x) x %d (%x) y %d (%x) Blick %d Leiste %d/%d Vorrat %d", i + 1, f[i].pc, f[i].id, f[i].ura, f[i].hp, f[i].hpRaw,
                f[i].x, f[i].xRaw, f[i].y, f[i].yRaw, f[i].dir, f[i].m0, f[i].m1, f[i].stock);
    }
}

void battle_init() {
    logf("Kampf: Kaempferbloecke %p / %p, Modus %p.", (void*)VA_P[0], (void*)VA_P[1], (void*)VA_MODE);
}
