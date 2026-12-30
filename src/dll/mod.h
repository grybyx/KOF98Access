// KOF98Access - gemeinsame Deklarationen
#pragma once
#include "rt.h"

#define MOD_NAME "KOF98Access"
#define MOD_VERSION "0.2.0"
#define MENU_VERSION 2
#define CONTROLS_VERSION 1

typedef uintptr_t uptr;

// ------------------------------------------------------------ Pfade und Protokoll
extern WCHAR g_gameDir[520];   // Spielordner mit abschliessendem Backslash
extern WCHAR g_modDir[520];    // Datenordner des Mods mit Backslash
extern WCHAR g_binDir[520];    // Programmordner des Mods (KOF98Access\) mit Backslash
extern bool g_exeKnown;        // bekannte Exe (Adressen gelten)
extern HMODULE g_self;
extern uptr g_exeBase;
extern bool g_isGame;          // nur im Spielprozess aktiv

void paths_init();
void log_init();
void logf(const char* f, ...);
void plog(const char* proto, const char* f, ...);   // Protokolle/<proto>_<Datum>.txt
void plog_raw(const char* proto, const char* text);
void log_flush();

// ------------------------------------------------------------ Einstellungen
struct Settings {
    int modLang;          // 0 automatisch, 1 Deutsch, 2 Englisch
    int rate;             // -10..10
    int volume;           // 0..100
    int duckSpeech;       // 0/1
    int duckTones;        // 0/1
    int duckLevel;        // 10..90 Prozent
    int readTexts;        // Texte des Spiels vorlesen (Menues, Hilfen, Meldungen)
    int readDescNames;    // zur Beschreibung den Namen des Eintrags ansagen
    int readInBattle;     // Texte auch waehrend des Kampfes vorlesen
    int menuTones;        // Toene im Mod-Menue vorspielen
    int toneVolume;       // 0..100
    // Kampf
    int oppTone;          // Peilton zum Gegner
    int oppToneVol;       // 0..200 Prozent
    int sideSwitch;       // 0 aus, 1 Glockentoene, 2 Glockentoene und Sprache
    int lowHealth;        // Warnung bei wenig eigener Energie
    int oppWeak;          // Gegner geschwaecht ansagen
    int roundInfo;        // Runde/Kampf gewonnen oder verloren ansagen
    int meterInfo;        // Super- und Ultra-Leiste bereit ansagen
    int fightStartTone;   // Ton, wenn der Kampf beginnt (Steuerung frei)
    int playerSide;       // 0 automatisch, 1 Spieler 1 (links), 2 Spieler 2 (rechts)
    // Controller
    int padMenuButton;    // 0 aus, 1 Ansicht + R3, 2 Ansicht lange halten
    int padL3Status;      // L3: Status
    int padR3Repeat;      // R3: Wiederholen
    int ctrlStops;        // Strg stoppt Sprache
    int verbose;          // ausfuehrliches Protokoll
    int menuEveryStart;   // Mod-Menue bei jedem Start
    int firstStartDone;
    int menuVersion;
    int controlsMode;     // Steuerungsansage: 0 aus, 1 nur beim ersten Mal, 2 bei jedem Spielstart
    int controlsShown;    // Fassung der Steuerungsansage, die schon gezeigt wurde
    // Lautstaerke je Tongruppe, 0..200 Prozent
    int selectVol, sideVol, projVol, fightVol, lowVol, weakVol, roundVol, powerVol;
    int readArcade;       // Texte des Arcade-Spiels (Geschichte, Continue, Hinweise)
    // Szenenbeschreibung auf Abruf
    int sceneEnabled, scenePad, sceneKey, sceneAutoUpdate, sceneCount, sceneNoteShown;
    int output;           // 0 SAPI (32 Bit), 1 OneCore (Prism), 2 Screenreader (Prism)
    // KOF 97
    int readSelect;       // Figurenauswahl, Modus und Reihenfolge ansagen
    int powerInfo;        // Power-Vorrat und MAX ansagen
    int projWarn;         // Warnung vor Geschossen
    int teamInfo;         // naechster Kaempfer im Team ansagen
    char voices[6][2][160];   // [Sprache][0 SAPI, 1 OneCore]
};
extern Settings S;
void settings_defaults(Settings* s);
void settings_load();
void settings_save();

// ------------------------------------------------------------ Sprache
enum { LANG_EN = 0, LANG_DE = 1, LANG_PT = 2, LANG_ES = 3, LANG_JA = 4, LANG_ZH = 5, LANG_COUNT = 6 };
int game_lang();      // Sprache der Spieltexte (stabil), Standard: Englisch
const char* lang_name(int l);   // Name der Sprache in der Mod-Sprache
int mod_lang();       // effektive Sprache der Mod-Texte
const char* tr(const char* de, const char* en);
const char* lang_code(int l);

void speech_start();
void speech_stop_server();
void speak(const char* text, bool interrupt = true, int lang = -1);
void speak_game(const char* text, bool interrupt);   // Spieltext in Spielsprache
void speech_silence();
bool speech_busy();
void speech_repeat();
void speech_apply_settings();
void tone(float freq, int ms, float pan, float vol, int wave = 0, float endFreq = 0, int delayMs = 0);
const char* speech_last();
int speech_voice_count(int lang);
const char* speech_voice_name(int lang, int idx);
void speech_reload_voices();
void speech_poll();   // Rueckmeldungen des Servers verarbeiten (Spielthread)

// Toene an einer Stelle
enum Sample { SND_CLICK = 0, SND_MENU_EDGE, SND_TOGGLE_ON, SND_TOGGLE_OFF, SND_MARK,
              SND_OPP, SND_OPP_AIR, SND_SIDE_BELL, SND_FIGHT, SND_LOW_HEALTH, SND_OPP_WEAK,
              SND_ROUND_WON, SND_ROUND_LOST, SND_METER, SND_MAX, SND_PROJ, SND_SELECT, SND_SCENE, SND_SCENE_DONE, SND_COUNT };
void play(Sample s, float pan = 0);
void play_ex(Sample s, float pan, float pitch, float vol);   // pitch: Faktor auf die Grundfrequenz
void speech_restart();
const char* output_name(int o);
int speech_output_running();
bool speech_output_mismatch();
const char* sample_name(Sample s);
const char* sample_desc(Sample s);

// Ducking (Core Audio, eigene Sitzung)
void duck_init();
void duck_set(bool speaking);
void duck_pulse(int ms);
void duck_restore_all();

// ------------------------------------------------------------ Eingabe
enum PadBtn { PB_UP = 0x1, PB_DOWN = 0x2, PB_LEFT = 0x4, PB_RIGHT = 0x8, PB_START = 0x10, PB_BACK = 0x20, PB_L3 = 0x40, PB_R3 = 0x80,
              PB_LB = 0x100, PB_RB = 0x200, PB_A = 0x1000, PB_B = 0x2000, PB_X = 0x4000, PB_Y = 0x8000 };
void input_init();
void input_update();               // einmal je Takt
bool key_down(int vk);
bool key_pressed(int vk);          // Flanke seit letztem Takt
bool key_released(int vk);
bool shift_down();
bool ctrl_down();
bool alt_down();
WORD pad_buttons();                // physisch (aller Controller zusammen)
WORD pad_pressed();                // Flanken
WORD pad_released();
float pad_ly();
float pad_lx();
float pad_raw_lx();                // ohne Totzone, fuer die Seitenerkennung
bool pad_connected();
DWORD real_xinput_get_state(DWORD idx, XINPUT_STATE* st);
extern volatile WORD g_padMask;      // vor dem Spiel verborgene Tasten
extern volatile bool g_blockGamePad; // alle Tasten verbergen (Mod-Menue)
void input_wait_release();
bool input_any_down();             // irgendeine Taste oder ein Knopf (ohne Strg, Alt, Umschalt, Windows, Maus)
bool input_any_pressed();          // neu gedrueckt seit dem letzten Aufruf
void input_any_reset();
u64 input_last_press();            // Zeit des letzten neuen Drucks

// ------------------------------------------------------------ Mod-Menue
void modmenu_run(bool firstStart);   // modal, blockiert den aufrufenden Thread
bool modmenu_open();
void open_url(const char* url);
void modmenu_persist(int* field);    // Wert gilt auch nach "Verwerfen"
struct PickItem { char text[400]; char help[600]; };
int menu_pick(const char* intro, PickItem* it, int n, int sel);   // Auswahl; -1 zurueck, -2 Spiel wird beendet
bool modal_pump();                   // Fensternachrichten in modalen Schleifen, false = WM_QUIT
bool altf4_modal();                  // Alt+F4 in modalen Schleifen: Spiel schliessen, true = Schleife verlassen

// ------------------------------------------------------------ Spiel
void game_init();
void game_tick();          // Spielthread, jeder Takt
void game_on_shutdown();
void game_read_screen();   // F2
void game_repeat_menu();   // F3
void game_status();        // F5 / L3
void game_keyhelp();       // F4
void game_mark(bool full); // F12 / Strg+F12
int game_lang_raw();       // -1 unbekannt, sonst LANG_*

// Huellen-Menues von Code Mystics (shell.cpp)
bool shell_in_menu();       // Menue der Huelle sichtbar
bool shell_in_game();       // kein Menue ueber dem Spiel
bool shell_online();
void shell_repeat();        // F3
void shell_read_screen();   // F2
void soften_caps(Str* o);
// Neo-Geo-Textebene (fix.cpp)
bool fix_active();
// Auswahl (select.cpp)
int select_screen();
void select_reannounce();
bool select_armed();
// Kampf (fight.cpp)
int fight_mode();
bool fight_neo();
u32 fight_mainpc();
int fight_my_side();        // 0 = Spieler 1, 1 = Spieler 2

// Tastenbelegung (controls.cpp)
// Reihenfolge wie in Data\~options.bin und im Menue CONTROLS
enum GameAct { ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT, ACT_START, ACT_SELECT, ACT_LP, ACT_SP, ACT_LK, ACT_SK,
               ACT_LPLK, ACT_SPSK, ACT_LPSP, ACT_LKSK, ACT_LPLKSP, ACT_TAUNT, ACT_COMMAND, ACT_COUNT };
int controls_load(int player, int* codes);
const char* controls_code_name(int dev, int code);
const char* controls_name(int act);
void controls_text(Str* o, bool withMod);
void controls_say();
void controls_check();

// Szenenbeschreibung auf Abruf (scene.cpp)
enum SceneAct { SC_TOGGLE = 100, SC_MODEL, SC_TEST, SC_CHECK, SC_LICENSE, SC_INFO, SC_DELOLD, SC_DELALL };
void scene_menu(int act);
void scene_state_text(Str* o);
void scene_model_text(Str* o);
void scene_key_text(Str* o);
void scene_offer_update();
void scene_pump();
bool scene_tick(bool fg);
bool scene_chord_busy();
WORD scene_pad_mask();
void scene_install_hook();
void scene_shutdown();
void scene_set_enabled(bool on);
bool png_write(const WCHAR* path, const u8* rgb, int w, int h);

// Kampf (battle.cpp)
void battle_init();
void battle_tick();
bool battle_fighting();     // Kampf laeuft, Steuerung frei
bool battle_active();
bool battle_online();
void battle_status();
void battle_mark(Str* o);

// Inline-Hooks (hook.cpp)
void* hook_install(uptr addr, const u8* expect, int len, void* repl, const char* name);

// Speicher sicher lesen
bool rd(void* dst, uptr src, size_t n);
u32 rdd(uptr a);
u16 rdw(uptr a);
u64 rdq(uptr a);
bool rdstr(uptr a, char* out, int cap);
int probe_faults();
u8 rdb(uptr a);
float rdf(uptr a);
bool readable(uptr a, size_t n);

// ------------------------------------------------------------ Kern
extern HWND g_gameWnd;
extern DWORD g_mainThread;
extern volatile bool g_shutdown;
void core_tick();
void core_shutdown(const char* why);
