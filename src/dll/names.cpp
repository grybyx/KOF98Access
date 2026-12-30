// Figurennamen (Figuren-ID im Kaempferblock +0x70) und Aufbereitung von Spieltexten fuer die Sprachausgabe.
#include "mod.h"

// Figuren-IDs (Byte im Kaempferblock +0x70 und in den Teamtabellen). 0x00-0x23 wie im Original,
// ab 0x24 aus der Teamtabelle des Spiels (0x140a1e30b) und Tests abgeleitet; EX-Fassungen ab 0x2f.
static const char* const NAMES[] = {
    "Kyo Kusanagi", "Benimaru Nikaido", "Goro Daimon", "Terry Bogard", "Andy Bogard", "Joe Higashi",          // 00-05
    "Ryo Sakazaki", "Robert Garcia", "Yuri Sakazaki", "Leona", "Ralf", "Clark",                              // 06-0b
    "Athena Asamiya", "Sie Kensou", "Chin Gentsai", "Chizuru Kagura", "Mai Shiranui", "King",                // 0c-11
    "Kim Kaphwan", "Chang Koehan", "Choi Bounge", "Yashiro Nanakase", "Shermie", "Chris",                    // 12-17
    "Ryuji Yamazaki", "Blue Mary", "Billy Kane", "Iori Yagami", "Mature", "Vice",                           // 18-1d
    "Heidern", "Takuma Sakazaki", "Saisyu Kusanagi", "Heavy D!", "Lucky Glauber", "Brian Battler",          // 1e-23
    "Rugal Bernstein", "Shingo Yabuki", "Kasumi Todoh", "Geese Howard", "Wolfgang Krauser", "Mr. Big",       // 24-29
    "Goenitz", "Orochi Iori", "Orochi Leona", "Orochi", "Eiji Kisaragi", "Blue Mary EX",                    // 2a-2f
    "Kyo Kusanagi EX", "Terry Bogard EX", "Andy Bogard EX", "Joe Higashi EX", "Ryo Sakazaki EX", "Robert Garcia EX", // 30-35
    "Yuri Sakazaki EX", "Mai Shiranui EX", "Billy Kane EX", "Orochi Yashiro", "Orochi Shermie", "Orochi Chris", // 36-3b
    "Omega Rugal", "King EX", "Ryuji Yamazaki EX", "Geese Howard EX",                                       // 3c-3f
};
static const int NNAMES = sizeof(NAMES) / sizeof(NAMES[0]);

const char* chara_name(int id) {
    if (id >= 0 && id < NNAMES) return NAMES[id];
    return 0;
}

// Kurzname aus dem Neo-Geo-Modus ("KYO", "BENIMARU", "HEAVY D!") -> voller Name, sonst 0
const char* chara_by_short(const char* sh) {
    char k[16]; int n = 0;
    for (const char* p = sh; *p && n < 15; p++) { char c = *p; if (c >= 'a' && c <= 'z') c -= 32; if ((c >= 'A' && c <= 'Z') || c == '.') k[n++] = c; }
    k[n] = 0;
    if (!n) return 0;
    for (int id = 0; id < 0x2f && id < NNAMES; id++) {
        // jedes Wort des Namens (ohne Leerzeichen und Satzzeichen) gegen den Kurznamen
        const char* nm = NAMES[id];
        char w[32]; int m = 0; char full[48]; int f = 0;
        for (const char* p = nm;; p++) {
            char c = *p; if (c >= 'a' && c <= 'z') c -= 32;
            bool letter = (c >= 'A' && c <= 'Z') || c == '.';
            if (letter && m < 31) w[m++] = c;
            if (letter && f < 47) full[f++] = c;
            if (!letter) { w[m] = 0; if (m && !str_cmp(w, k)) return nm; m = 0; }
            if (!*p) break;
        }
        full[f] = 0;
        if (!str_cmp(full, k)) return nm;
    }
    return 0;
}

// Raster der Mitgliederauswahl: 5 Zeilen x 9 Spalten, je drei Spalten ein Team (Anordnung wie in der Modusauswahl).
// Feld -> Figuren-ID (Teams 0-11 wie im Original, Zeile 5: Eiji/Kasumi/Shingo, Orochi/Rugal/Goenitz, Geese/Krauser/Mr. Big).
static const u8 GRID[45] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
    0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11,
    0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a,
    0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23,
    0x2e, 0x26, 0x25, 0x2d, 0x24, 0x2a, 0x27, 0x28, 0x29,
};
int grid_chara(int cell) { return cell >= 0 && cell < 45 ? GRID[cell] : -1; }
// Teamnamen in der Anordnung der Auswahl (Zeile * 3 + Block)
static const char* const TEAMS[15] = {
    "Hero Team", "Fatal Fury Team", "Art of Fighting Team", "Ikari Team", "Psycho Soldier Team", "Women Fighters Team",
    "Kim Team", "Orochi Team", "'97 Special Team", "Yagami Team", "Master Team", "American Sports Team",
    "Edit", "Rugal", "'96 Boss Team",
};
const char* grid_team(int cell) { if (cell < 0 || cell >= 45) return 0; int r = cell / 9, b = (cell % 9) / 3; return TEAMS[r * 3 + b]; }

// Name einer Figur (Kennung +0x1d6 wird nur protokolliert, ihre Bedeutung ist noch offen)
void chara_name_full(int id, int ura, Str* o) {
    (void)ura;
    const char* n = chara_name(id);
    if (!n) { o->addf(tr("Figur %d", "Character %d"), id); return; }
    o->add(n);
}

// ------------------------------------------------------------ Tastensymbole und Sonderzeichen
// Das Spiel schreibt Tastensymbole als Zeichen in die Texte: Pfeile fuer Richtungen, Kreis/Raute fuer A bis D,
// und "₿" + Buchstabe fuer Controller-Symbole (Glyphen aus Data\fonts\button.csv).
static const char* btn_glyph_name(char c) {
    switch (c) {
    case 'u': case 'U': case '^': return tr("hoch", "up");
    case 'd': case 'D': case 'v': return tr("runter", "down");
    case 'l': case 'L': case '<': return tr("links", "left");
    case 'r': case 'R': case '>': return tr("rechts", "right");
    case 'x': return tr("Kreuz", "cross");
    case 'o': return tr("Kreis", "circle");
    case 's': return tr("Quadrat", "square");
    case 't': return tr("Dreieck", "triangle");
    case 'A': return "A";
    case 'X': return "X";
    case 'Y': return "Y";
    case 'a': return "L1";
    case 'b': return "R1";
    case 'c': return "L2";
    case '1': return "R2";
    case '2': return "L3";
    case '3': return "R3";
    case 'p': return tr("Start", "start");
    default: return 0;
    }
}

// UTF-8-Zeichen dekodieren
static int utf8_dec(const char* s, int* len) {
    const u8* p = (const u8*)s;
    if (p[0] < 0x80) { *len = 1; return p[0]; }
    if ((p[0] & 0xE0) == 0xC0 && p[1]) { *len = 2; return ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); }
    if ((p[0] & 0xF0) == 0xE0 && p[1] && p[2]) { *len = 3; return ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); }
    if ((p[0] & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) { *len = 4; return ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); }
    *len = 1; return p[0];
}

static void add_word(Str* o, const char* w) {
    if (o->n && o->p[o->n - 1] != ' ' && o->p[o->n - 1] != '\n') o->addc(' ');
    o->add(w);
    o->addc(' ');
}

// Text fuer die Sprachausgabe aufbereiten: Symbole in Worte, Zeilenumbrueche in Satzpausen, Leerraum glaetten.
void speakable(const char* in, Str* o) {
    o->clear();
    if (!in) return;
    for (const char* s = in; *s;) {
        int len; int c = utf8_dec(s, &len);
        if (c == '\\' && s[1] == 'n') { o->add(". "); s += 2; continue; }
        if (c == '\n' || c == '\r') { if (o->n && o->p[o->n - 1] != '.' && o->p[o->n - 1] != ' ') o->add(". "); else o->addc(' '); s += len; continue; }
        if (c == 0x20BF) {   // ₿ + Buchstabe: Tastensymbol
            s += len;
            if (*s) {
                const char* n = btn_glyph_name(*s);
                if (n) add_word(o, n);
                s++;
            }
            continue;
        }
        const char* w = 0;
        switch (c) {
        case 0x2190: w = tr("zurück", "back"); break;          // ←
        case 0x2192: w = tr("vor", "forward"); break;           // →
        case 0x2191: w = tr("hoch", "up"); break;               // ↑
        case 0x2193: w = tr("runter", "down"); break;           // ↓
        case 0x2196: w = tr("hoch zurück", "up back"); break;   // ↖
        case 0x2197: w = tr("hoch vor", "up forward"); break;   // ↗
        case 0x2198: w = tr("runter vor", "down forward"); break; // ↘
        case 0x2199: w = tr("runter zurück", "down back"); break; // ↙
        case 0x25CB: w = "A"; break;                            // ○
        case 0x25C7: w = "B"; break;                            // ◇
        case 0x25CF: w = "C"; break;                            // ●
        case 0x25C6: w = "D"; break;                            // ◆
        case 0x263C: w = ""; break;                             // ☼ (Formatmarke)
        case 0x00B7: w = ","; break;                            // ·
        case 0x203B: w = ""; break;                             // ※
        case 0xFF5E: w = tr("bis", "to"); break;                // ～
        default: break;
        }
        if (w) {
            if (w[0] == ',') { o->add(", "); }
            else if (w[0]) add_word(o, w);
            s += len;
            // Formatmarke ☼ mit Ziffer (☼3) ueberspringen
            if (c == 0x263C && is_digit(*s)) s++;
            continue;
        }
        o->addn(s, len);
        s += len;
    }
    // Leerraum zusammenfassen
    Str t; t.init();
    bool sp = false;
    for (int i = 0; i < o->n; i++) {
        char ch = o->p[i];
        if (ch == ' ' || ch == '\t') { sp = true; continue; }
        if (sp && t.n && ch != ',' && ch != '.') t.addc(' ');
        if (sp && t.n && (ch == ',' || ch == '.') && t.p[t.n - 1] == ' ') t.n--;
        sp = false;
        t.addc(ch);
    }
    o->set(t.c());
    t.free_();
}

// Grossbuchstaben-Text (Menues des Spiels sind meist in Grossbuchstaben) in Satzschreibung, damit die
// Stimme nicht buchstabiert. Abkuerzungen (CPU, VS, MAX, LP, BGM ...) und Woerter bis 2 Zeichen bleiben gross.
static bool is_abbrev(const char* p, int n) {
    static const char* const A[] = {"CPU", "VS", "MAX", "LP", "LK", "SP", "SK", "BGM", "SE", "DM", "SDM", "EX", "KO", "OK", "KOF", "UM",
                                    "UMFE", "SNK", "NEOGEO", "USA", "JPN", "GCS", "GCA", "HP", "ID", "PC", "LB", "RB", "LT", "RT", "LS", "RS", 0};
    for (int i = 0; A[i]; i++) if ((int)strlen(A[i]) == n && memcmp(A[i], p, n) == 0) return true;
    return false;
}
void soften_caps(Str* o) {
    int n = o->n;
    char* p = o->p;
    if (!p) return;
    int i = 0;
    while (i < n) {
        if (!((p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= 'a' && p[i] <= 'z'))) { i++; continue; }
        int j = i; bool allUp = true;
        while (j < n && ((p[j] >= 'A' && p[j] <= 'Z') || (p[j] >= 'a' && p[j] <= 'z') || (u8)p[j] >= 0x80)) {
            if (p[j] >= 'a' && p[j] <= 'z') allUp = false;
            j++;
        }
        if (allUp && j - i > 2 && !is_abbrev(p + i, j - i)) for (int k = i + 1; k < j; k++) if (p[k] >= 'A' && p[k] <= 'Z') p[k] += 32;
        i = j;
    }
}
