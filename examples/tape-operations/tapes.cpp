// tape operations (OP-1 Field, OS 1.7.3) : LIFT et DROP d'une cassette entière, dans la liste des cassettes.
//
//   LIFT  retient la cassette de la ligne. Rien n'est copié : le presse-papiers de la bande n'est pas touché.
//   DROP  en fait une copie dans le type affiché. Même type : c'est le CLONE de la liste (shift + T3), sur cette cassette.
//         Autre type : le son, les clips et les réglages sont copiés, et le type écrit dans tape.json est celui de la liste.
//
// Une cassette ne se pose pas sur un type qui dure moins longtemps. L'originale ne change jamais.
//
// Les types de nos packs (« mini 4-track », « micro 4-track », « disk mini max », « op-1 tape », « 8 tracks » à partir de
// 30) sont reconnus par ce que ces packs déclarent ; aucun n'est nécessaire. Les cassettes d'un jeu (MINI, MICRO) partagent
// un emplacement de la machine : une seule est dans les fichiers de l'OS, les autres sont dans user/pf/tape types. Ici ces
// fichiers sont seulement lus ; une cassette d'un jeu est créée par NEW, donc par le pack du type, puis remplie.
//
// Tout se fait sur le thread des touches, comme le CLONE d'origine : la liste montre sa fenêtre de copie.

#include "build_r6e_card.h"
#include "tapes.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define FW(type, a)  ((type)(a##u))
#define W(a)         (*(volatile u32*)(a##u))

#define LIST_KEY      FW(int (*)(void*, const u32*), 0x8c0d8750)      // une touche de la liste ; celles des packs y passent
#define LIST_SHIFTED  FW(int (*)(void*, const u32*), 0x8c0d852a)      // la même, shift tenu
#define LIST_ROWS     FW(void (*)(void*, int), 0x8c0d719c)            // refait les lignes ; 1 : se place sur la cassette chargée
#define LIST_FILL     FW(void (*)(void*), 0x8c0d6e88)
#define LIST_SCREEN   FW(void* (*)(), 0x8fc85340)
#define LIST_BOX      FW(void (*)(void*, int), 0x8fc84f6c)            // 0 les lignes, 4 la fenêtre de copie
#define LIST_PART     FW(void (*)(u32), 0x8c0d6a1c)                   // son trait : un flottant de 0 à 1
#define POPUP         FW(void (*)(int, const void*), 0x8fc60014)      // « DELETED » et un nom ; 0 : l'icône de cassette
#define POPUP_SCREEN  0x84c9b008u                                     // son document est au deuxième mot
#define POPUP_LEFT    W(0x84c9afec)                                   // le temps qu'il lui reste, baisse à chaque image
#define FIND_NODE     FW(u8* (*)(u32, const char*, int), 0x8fc25cc0)
#define SCREEN_DRAW   FW(void (*)(void*), 0x8fc25778)
#define SET_LINE      FW(void (*)(void*, const char*), 0x8fc3a436)
#define BOX_TITLE     ((void*)W(0x84ca0060))                          // la ligne « CLONING REEL » de la fenêtre de copie
#define BOX_SHOWN     W(0x84ca006c)
#define LIST_SHUT     FW(int (*)(), 0x8fca2220)
#define CLONE_NAME    FW(void (*)(void*, const void*), 0x8c0d7cec)    // le nom que CLONE donnerait
#define MODE          FW(void (*)(int), 0x8c0bce20)
#define ACTIVE        W(0x08018bd4)                                   // ce qui reçoit les touches
#define LOAD          FW(void (*)(int, int), 0x8c0d6c84)              // (emplacement, 1 : vient d'être faite)
#define EJECT         FW(void (*)(), 0x8c0d6c30)
#define STOP          FW(void (*)(), 0x8c0c3414)
#define LOADED        FW(int (*)(), 0x8fc219a8)
#define FREE_PLACE    FW(int (*)(), 0x8d4fcc6c)                       // -1 : les huit sont prises
#define NO_LABEL      FW(int (*)(int), 0x8d4fcb90)
#define SET_LABEL     FW(void (*)(int, const void*), 0x8d4fca4c)
#define LABELS        FW(void (*)(void*), 0x8d4fc298)
#define LABELS_END    FW(void (*)(void*), 0x8c0d7068)
#define CHUNK_FREE    FW(int (*)(u32), 0x8fc223bc)                    // dans la cassette chargée
#define PLACE_TYPE    FW(int (*)(int), 0x8d4f2bf0)
#define TAPE_DOC      FW(const void* (*)(), 0x8d4f2b80)
#define PART_OPEN     FW(int (*)(const char*), 0x8d501008)
#define PART_READ     FW(int (*)(int, u32, u32, void*), 0x8d500688)
#define PART_WRITE    FW(int (*)(int, u32, u32, const void*), 0x8d500b88)
#define PART_IS_OPEN(n) (*(volatile u8*)(0x84020c4cu + 20u * (u32)(n) + 16u))   // la cassette N a le rang N
#define PART_CLOSE    FW(void (*)(int), 0x8d500438)
#define ROOM_GET      FW(void* (*)(u32, u32), 0x8d4e4324)
#define ROOM_FREE     FW(void (*)(void*), 0x8d4e43a4)
#define FILE_OPEN     FW(int (*)(const char*, const char*), 0x8fc22180)
#define FILE_READ     FW(int (*)(int, void*, u32), 0x8c0a4fc0)
#define FILE_WRITE    FW(int (*)(int, const void*, u32), 0x8c0a5204)
#define FILE_CLOSE    FW(int (*)(int), 0x8c0a4d2c)
#define FILE_SIZE     FW(int (*)(const char*), 0x8c051f9c)            // -1 : pas de fichier
#define FILE_RENAME   FW(void (*)(const char*, const char*), 0x8fc222f4)
#define FILE_REMOVE   FW(int (*)(const char*), 0x8fcbefb4)
#define JSON_MAKE     FW(void (*)(void*, int), 0x8c085ba8)
#define JSON_END      FW(void (*)(void*), 0x8c0844e0)
#define JSON_FILE     FW(int (*)(const char*, void*), 0x8c0534d0)
#define JSON_WRITE    FW(int (*)(const void*, const void*), 0x8c053168)
#define JSON_HAS      FW(int (*)(const void*, const char*), 0x8c085068)
#define JSON_GET      FW(const void* (*)(const void*, const char*), 0x8c084f74)
#define JSON_ITEM     FW(const void* (*)(const void*, u32), 0x8c084ee0)
#define JSON_INT      FW(int (*)(const void*), 0x8c084840)
#define JSON_REAL     FW(unsigned long long (*)(const void*), 0x8c084af0)   // un double
#define JSON_SIZE     FW(int (*)(const void*), 0x8c084c22)
#define JSON_AT       FW(void* (*)(void*, const char*), 0x8c085e84)
#define JSON_SET      FW(void* (*)(void*, const void*), 0x8c0845b8)
#define JSON_NUMBER   FW(void (*)(void*, int), 0x8c083b1c)
#define REAL_Q31      FW(u32 (*)(unsigned long long), 0x040212cc)
#define FLOAT         FW(u32 (*)(i32), 0x04021854)
#define DIVIDE        FW(u32 (*)(u32, u32), 0x040219e4)
#define ADD           FW(u32 (*)(u32, u32), 0x040218e2)
#define TEXT_MAKE     FW(void (*)(void*, const char*), 0x8c03e434)
#define FREE          FW(void (*)(void*), 0x8d4e63cc)
#define SAVE_SOON     FW(void (*)(), 0x8c0c2280)                      // le tape.json de la cassette chargée sera écrit
#define LEVELS        ((volatile u32*)0x11b01eb0u)                    // volumes et panoramiques de la cassette chargée

enum { LIFT_KEY = 10, DROP_KEY = 11, NEW_KEY = 8, LIST_MODE = 1, LIST_STATE = 0x58 / 4, LIST_VECTOR = 0x60 / 4, LIST_TYPE = 0x7c / 4, LIST_AT = 0x84 / 4 };
enum { PLACES = 8, MOST = 12, CHUNKS = 8192, MAP_WORDS = 4 * 969, MAP_FILE = 4 + 2 * MAP_WORDS, NAME_ROOM = 40 };
enum { STUDIO = 0, DISK = 3, OP1 = 4, EIGHT = 5, SETS = 16 };         // les types, comme la liste les numérote
enum { LIST = 50 };                                                  // l'écran
enum { NOTHING = 0, LIFTED, DROPPED, TOO_SHORT, NO_ROOM, NO_TAPE, EIGHT_TRACKS, FAILED, FOUR_TRACKS };

// Ce que déclarent les packs d'un type de cassette (examples/tapes/op1f_tape_type.h de leurs dépôts), forme 1.
struct TapeType { u32 bytes; const char* key; const char* title; u32 order, tapes, seconds; };
struct TapeLength { u32 bytes, type, seconds; };
struct TapeOwn { u32 bytes; const char* member; u32 made_as; };      // un type à une cassette par emplacement : MIXTAPE, deux pistes
struct Tapes { u32 bytes, form; volatile u32* length[5]; const TapeType* type; const TapeLength* longer; const void *go_long, *is; const TapeOwn* own; };
extern "C" {
extern const Tapes __attribute__((weak)) op1f_tapes_micro OP1F_NAMED("op1f_tapes_micro");
extern const Tapes __attribute__((weak)) op1f_tapes_mini OP1F_NAMED("op1f_tapes_mini");
extern const Tapes __attribute__((weak)) op1f_tapes_disk OP1F_NAMED("op1f_tapes_disk");
extern const Tapes __attribute__((weak)) op1f_tapes_mix OP1F_NAMED("op1f_tapes_mix");
extern const u32 __attribute__((weak)) op1f_ext_api OP1F_NAMED("op1f_ext_api");             // « 8 tracks »
extern const u32 __attribute__((weak)) op1f_eight_tracks OP1F_NAMED("op1f_eight_tracks");   // à partir de 30 : un type de cassette
extern void __attribute__((weak)) op1f_tape_long(int) OP1F_NAMED("op1f_tape_long");
}
static const Tapes* pack(int i) {
    const Tapes* p = i == 0 ? &op1f_tapes_micro : i == 1 ? &op1f_tapes_mini : &op1f_tapes_disk;
    return p && p->form == 1 ? p : 0;
}
static bool no_types() { return &op1f_ext_api != 0 && &op1f_eight_tracks == 0; }   // un « 8 tracks » d'avant 30 : ces packs ne démarrent pas

extern "C" const Op1fCard op1f_card_tape_operations OP1F_NAMED("op1f_card_tape_operations");
static const char LOG_FILE[] = "op1f/tape-operations.cpp";
static const char P_JSON[] = "user/pf/tape-operations.json", P_MAP[] = "user/pf/tape-operations.map";
static volatile u32 opened;                                          // notre fenêtre vient de s'ouvrir
static volatile u32 word;                                            // le titre de notre fenêtre, 0 : aucune
static volatile u32 dropping;                                        // un DROP est en cours : la fenêtre de copie le dit
static void say(u32 what, const char* name);

// ---- les types

static bool same(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static const TapeType* type_of(int code) {                            // un type de jeu, rangé comme dans la liste
    if (no_types() || code < (int)SETS) return 0;
    const TapeType* t[2] = { pack(0) ? pack(0)->type : 0, pack(1) ? pack(1)->type : 0 };
    if (t[0] && t[1] && t[0]->order > t[1]->order) { const TapeType* x = t[0]; t[0] = t[1]; t[1] = x; }
    if (!t[0]) { t[0] = t[1]; t[1] = 0; }
    return code - (int)SETS < 2 ? t[code - SETS] : 0;
}
static const Tapes* mix() {                                          // « mixtape »
    const Tapes* p = &op1f_tapes_mix;
    return !no_types() && p && p->form == 1u && p->bytes >= sizeof(Tapes) && p->own && p->type ? p : 0;
}
static int mix_code() { return mix() ? (int)SETS + (type_of(SETS) != 0) + (type_of(SETS + 1) != 0) : -1; }      // après les jeux
static u32 disk_seconds() {
    if (no_types() || !pack(2) || !pack(2)->longer || (&op1f_ext_api != 0 && &op1f_tape_long == 0)) return 360;
    return pack(2)->longer->seconds;
}
static u32 seconds_of(int code) {
    if (code == mix_code()) return mix()->type->seconds;
    if (code >= (int)SETS) return type_of(code) ? type_of(code)->seconds : 0u;
    return code == (int)DISK ? disk_seconds() : 360u;
}

// ---- les fichiers

static u32 put(char* out, u32 at, const char* s) { while (*s) out[at++] = *s++; out[at] = 0; return at; }
static u32 put2(char* out, u32 at, u32 n) { out[at] = (char)('0' + (n >= 10u)); out[at + 1] = (char)('0' + (n >= 10u ? n - 10u : n)); out[at + 2] = 0; return at + 2; }
static void unit_path(char* out, int place, const char* tail) { put(out, put2(out, put(out, 0, "user/tape"), (u32)place + 1u), tail); }
static void set_path(char* out, int place, int tape, const char* tail) {
    u32 at = put2(out, put(out, 0, "user/pf/tape types/s"), (u32)place + 1u);
    if (tape >= 0) at = put2(out, put(out, at, "m"), (u32)tape + 1u);
    put(out, at, tail);
}
static u32 sum_of(const void* data, u32 bytes) {                      // celle des fichiers des jeux
    const u8* p = (const u8*)data;
    u32 s = 0x9e3779b9u;
    for (u32 i = 0; i < bytes; ++i) s = ((s << 5) | (s >> 27)) ^ (p[i] + 0x7f4a7c15u + i);
    return s;
}
static bool read_all(const char* path, void* to, u32 bytes) {
    if (FILE_SIZE(path) != (i32)bytes) return false;
    const int f = FILE_OPEN(path, "rb");
    if (f < 0) return false;
    const int got = FILE_READ(f, to, bytes);
    FILE_CLOSE(f);
    return got == (i32)bytes;
}
static bool write_all(const char* path, const void* from, u32 bytes) {
    const int f = FILE_OPEN(path, "w+b");
    if (f < 0) return false;
    const int put = FILE_WRITE(f, from, bytes);
    FILE_CLOSE(f);
    return put == (i32)bytes;
}

struct Set { u32 magic, tapes, seconds, now, used; char key[12]; u32 sum; };
struct Names { u32 magic; char name[MOST][NAME_ROOM]; u32 sum; };
enum : u32 { SET_MAGIC = 0x3254434du, NAMES_MAGIC = 0x314e434du };
static Names names;
static bool set_read(int place, Set* s) {                             // le jeu de cet emplacement, si son pack est là
    char path[48];
    set_path(path, place, -1, ".bin");
    if (!read_all(path, s, sizeof *s) || s->magic != SET_MAGIC || s->sum != sum_of(s, sizeof *s - 4u) || s->tapes > (u32)MOST || s->now >= s->tapes) return false;
    for (int c = SETS; type_of(c); ++c) if (same(type_of(c)->key, s->key)) return true;
    return false;
}
static int code_of_set(const Set* s) { for (int c = SETS; type_of(c); ++c) if (same(type_of(c)->key, s->key)) return c; return -1; }
static bool there(const Set* s, int tape) { return tape == (int)s->now || (s->used >> tape & 1u); }
static bool has_room(const Set* s) { for (int t = 0; t < (int)s->tapes; ++t) if (!there(s, t)) return true; return false; }
static void names_read(int place) {
    char path[48];
    set_path(path, place, -1, ".names");
    if (read_all(path, &names, sizeof names) && names.magic == NAMES_MAGIC && names.sum == sum_of(&names, sizeof names - 4u)) return;
    for (u32 i = 0; i < sizeof names / 4u; ++i) ((volatile u32*)&names)[i] = 0;
}

// ---- les noms

struct Text { u32 own; union { char in[16]; char* out; }; u32 length, room, more[5]; };
static void text_of(Text* t, const char* from) {
    for (u32 i = 0; i < sizeof(Text) / 4u; ++i) ((volatile u32*)t)[i] = 0;
    TEXT_MAKE(t, from);
}
static const char* said(const Text* t) { return t->room >= 16u ? t->out : t->in; }
static void text_end(Text* t) { if (t->room >= 16u) FREE(t->out); }
static void copy_name(char* to, const char* from) { u32 n = 0; for (; from[n] && n + 1u < (u32)NAME_ROOM; ++n) to[n] = from[n]; to[n] = 0; }
static void label(int place, char* out) {
    struct { u32 own; u8 *first, *end, *room; } all;
    LABELS(&all);
    out[0] = 0;
    if (all.first + place * 32 < all.end) copy_name(out, said((const Text*)(all.first + place * 32)));
    LABELS_END(&all);
}
static void name_of(int place, int tape, char* out) {                 // celui que montre la ligne
    label(place, out);
    if (tape < 0) return;
    names_read(place);
    if (names.name[tape][0]) { copy_name(out, names.name[tape]); return; }
    u32 n = 0;
    while (out[n] && n + 4u < (u32)NAME_ROOM) ++n;
    out[n++] = '-';
    if (tape >= 9) out[n++] = '1';
    out[n++] = (char)('0' + (tape >= 9 ? tape - 9 : tape + 1));
    out[n] = 0;
}
static void clone_label(int place, const char* name) {
    Text from, to;
    text_of(&from, name[0] ? name : "tape");
    for (u32 i = 0; i < sizeof(Text) / 4u; ++i) ((volatile u32*)&to)[i] = 0;
    CLONE_NAME(&to, &from);
    SET_LABEL(place, &to);
    text_end(&to);
    text_end(&from);
}
static void name_in_set(int place, int tape, const char* given) {     // le même, avec un numéro si le jeu l'a déjà
    char name[NAME_ROOM], path[48];
    copy_name(name, given);
    names_read(place);
    u32 n = 0;
    while (name[n]) ++n;
    if (n + 4u > (u32)NAME_ROOM) n = NAME_ROOM - 4;
    for (u32 k = 2; k < 14u; ++k) {
        bool held = false;
        for (int t = 0; t < (int)MOST; ++t) held = held || (t != tape && same(names.name[t], name));
        if (!held) break;
        name[n] = '-';
        if (k < 10u) { name[n + 1u] = (char)('0' + k); name[n + 2u] = 0; } else put2(name, n + 1u, k);
    }
    for (u32 i = 0; i < (u32)NAME_ROOM; ++i) names.name[tape][i] = 0;
    copy_name(names.name[tape], name);
    names.magic = NAMES_MAGIC;
    names.sum = sum_of(&names, sizeof names - 4u);
    set_path(path, place, -1, ".names");
    write_all(path, &names, sizeof names);
}

// La fenêtre de l'OS quand une cassette est effacée, avec notre titre. Le sien est un dessin : il est caché pendant ce temps,
// et le nôtre est écrit à sa place, dans la police de l'OS (tapes_frame).
static void own_title(bool shown) {
    u8* node = *(volatile u32*)(POPUP_SCREEN + 4u) ? FIND_NODE(POPUP_SCREEN, "deleted", 1) : 0;
    if (node) *(volatile u8*)(node + 0x5c) = shown;
}
static void say(u32 what, const char* name) {
    Text t;
    text_of(&t, name[0] ? name : "(empty)");                         // le mot de l'OS pour un emplacement vide
    own_title(false);
    opened = 1;
    word = what;
    POPUP(0, &t);
    text_end(&t);
}

// ---- la cassette retenue

static struct { bool held; int place, tape, code; char name[NAME_ROOM]; } lifted;      // tape : -1 hors d'un jeu

static u32 whole_of(u32 f) { const u32 p = f >> 23; return p < 127u || p > 150u ? 0u : ((f & 0x7fffffu) | 0x800000u) >> (150u - p); }
// La ligne i : un jeu a une ligne par cassette, toutes avec son emplacement ; le rang dit laquelle.
static bool row_at(const u32* list, u32 i, int* place, int* tape) {
    const i32* rows = (const i32*)list[LIST_VECTOR];
    const i32* end = (const i32*)list[LIST_VECTOR + 1];
    if (!rows || end <= rows || i >= (u32)(end - rows)) return false;
    *place = rows[i];
    *tape = -1;
    if ((u32)*place >= (u32)PLACES) return true;                      // une cassette de « vtape »
    Set s;
    if (!set_read(*place, &s)) return true;
    u32 above = 0;
    for (u32 k = 0; k < i; ++k) above += rows[k] == *place;
    for (int t = 0; t < (int)s.tapes; ++t) if (there(&s, t) && above-- == 0u) { *tape = t; return true; }
    return false;
}
static void lift(u32* list) {
    int place, tape;
    if (!row_at(list, whole_of(list[LIST_AT]), &place, &tape)) { say(NO_TAPE, ""); return; }
    if ((u32)place >= (u32)PLACES) { say(FAILED, ""); return; }
    lifted.held = true;
    lifted.place = place;
    lifted.tape = tape;
    lifted.code = (int)list[LIST_TYPE];
    name_of(place, tape, lifted.name);
    say(LIFTED, lifted.name);
}
static bool still_there() {                                          // effacée ou remplacée depuis : on ne pose rien
    if (!lifted.held || NO_LABEL(lifted.place)) return false;
    Set s;
    const bool set = set_read(lifted.place, &s);
    if (set != (lifted.tape >= 0) || (set && (!there(&s, lifted.tape) || code_of_set(&s) != lifted.code))) return false;
    if (!set && lifted.code < (int)OP1 && PLACE_TYPE(lifted.place) != lifted.code) return false;
    char name[NAME_ROOM];
    name_of(lifted.place, lifted.tape, name);
    return same(name, lifted.name);
}
static void source_path(char* out, const char* unit, const char* ours) {
    Set s;
    if (lifted.tape >= 0 && set_read(lifted.place, &s) && lifted.tape != (int)s.now) set_path(out, lifted.place, lifted.tape, ours);
    else unit_path(out, lifted.place, unit);
}

// ---- le document

struct Json { u32 w[4]; };
static void number(Json* doc, const char* key, int n) {
    Json v;
    JSON_NUMBER(&v, n);
    JSON_SET(JSON_AT(doc, key), &v);
    JSON_END(&v);
}
static const char EIGHT_KEY[] = "op1f_8_tracks", OP1_KEY[] = "op1f_op1_tape", SIDES_KEY[] = "tape_mixdowns", SOUNDS_KEY[] = "tape_sounds";
static bool on_five(const Json* doc, const char* key, int first = 4) {  // un clip sur les pistes 5 à 8, ou à partir d'une autre
    if (!JSON_HAS(doc, key)) return false;
    const void* clips = JSON_GET(doc, key);
    for (int i = JSON_SIZE(clips) - 1; i >= 0; --i) {
        const void* clip = JSON_ITEM(clips, (u32)i);
        if (JSON_HAS(clip, "ch") && JSON_INT(JSON_GET(clip, "ch")) >= first) return true;
    }
    return false;
}
// La cassette lue, avec le type de la destination. beside : elle rejoint un jeu qui existe, dont la nouvelle cassette est
// chargée ; elle prend alors les faces A et B de ce jeu et n'emporte pas le numéro de sons de l'originale.
static bool document(const char* from, const char* to, int code, bool beside) {
    Json doc;
    JSON_MAKE(&doc, 0);
    bool good = JSON_FILE(from, &doc) && JSON_HAS(&doc, "tape_type");
    if (good) {
        number(&doc, "tape_type", code == mix_code() ? (int)mix()->own->made_as : code >= (int)OP1 ? (int)STUDIO : code);
        if (code == mix_code()) number(&doc, mix()->own->member, 1);
        if (code == (int)OP1 || JSON_HAS(&doc, OP1_KEY)) number(&doc, OP1_KEY, code == (int)OP1);
        if (&op1f_eight_tracks != 0 || JSON_HAS(&doc, EIGHT_KEY)) number(&doc, EIGHT_KEY, code == (int)EIGHT);
        if (beside) {
            Json none;
            const void* now = TAPE_DOC();
            JSON_MAKE(&none, 0);
            if (JSON_HAS(&doc, SOUNDS_KEY)) JSON_SET(JSON_AT(&doc, SOUNDS_KEY), &none);
            if (now && JSON_HAS(now, SIDES_KEY)) JSON_SET(JSON_AT(&doc, SIDES_KEY), JSON_GET(now, SIDES_KEY));
            else if (JSON_HAS(&doc, SIDES_KEY)) JSON_SET(JSON_AT(&doc, SIDES_KEY), &none);
            JSON_END(&none);
        }
        Text t;
        text_of(&t, to);
        good = JSON_WRITE(&t, &doc) != 0;
        text_end(&t);
    }
    JSON_END(&doc);
    return good;
}
// Correction d'un défaut de l'OS, pour toutes les copies (CLONE, DROP, et celles des autres packs). Une cassette faite par
// copie est chargée comme une neuve : volumes à fond et panoramiques au centre, alors que son tape.json a ceux de
// l'originale. Ici, à la fin de cette branche du chargement, ils sont repris du document. Le modèle d'une cassette neuve
// (NEW) n'a pas de mixer_params : rien ne change pour elle. Du stub à 0x8c0c36ee, qui remplace l'appel de SAVE_SOON.
extern "C" void copied_levels(const void* doc) asm("op1f_copied_levels");
void copied_levels(const void* doc) {
    if (doc && JSON_HAS(doc, "mixer_params")) {
        const void* all = JSON_GET(doc, "mixer_params");
        if (JSON_SIZE(all) == 8) for (u32 i = 0; i < 8u; ++i) LEVELS[i] = REAL_Q31(JSON_REAL(JSON_ITEM(all, i)));
    }
    SAVE_SOON();
}

// ---- le son : bloc par bloc, comme le CLONE de l'OS, mais dans les blocs libres de la destination

static u16 map[2 + MAP_WORDS];
static u32 busy[CHUNKS / 32];                                        // les blocs à ne pas écrire
static u32 blocks_read(const char* path, bool* good) {
    *good = read_all(path, map, MAP_FILE) && map[0] == 0x424du && map[1] == 1u;
    u32 n = 0;
    for (u32 i = 2; *good && i < 2u + (u32)MAP_WORDS; ++i) n += map[i] < (u32)CHUNKS;
    return n;
}
static u32 blocks_free() {                                           // dans la cassette chargée
    u32 n = 0;
    for (u32 i = 0; i < (u32)CHUNKS / 32u; ++i) busy[i] = 0;
    for (u32 i = 0; i < (u32)CHUNKS; ++i) if (CHUNK_FREE(i)) ++n; else busy[i >> 5] |= 1u << (i & 31u);
    return n;
}
static int part_of(int place, bool* mine) {                          // celle de la cassette chargée est déjà ouverte
    *mine = !PART_IS_OPEN(place);
    if (!*mine) return place;
    char name[16];
    put(name, put2(name, put(name, 0, "tape"), (u32)place + 1u), ".raw");
    return PART_OPEN(name);
}
static bool sound(int place, u32 all, const char* to) {
    bool mine_a = false, mine_b = false;
    const int a = all ? part_of(lifted.place, &mine_a) : -1, b = all ? part_of(place, &mine_b) : -1;
    void* room = all ? ROOM_GET(0x200, 0x20000) : 0;
    bool good = !all || (a >= 0 && b >= 0 && room);
    u32 next = 0, done = 0;
    for (u32 i = 2; good && i < 2u + (u32)MAP_WORDS; ++i) {
        const u32 chunk = map[i];
        if (chunk >= (u32)CHUNKS) { map[i] = 0xffff; continue; }
        while (next < (u32)CHUNKS && (busy[next >> 5] >> (next & 31u) & 1u)) ++next;
        good = next < (u32)CHUNKS && PART_READ(a, chunk << 17, 0x20000, room) >= 0 && PART_WRITE(b, next << 17, 0x20000, room) >= 0;
        map[i] = (u16)next++;
        if ((++done & 15u) == 0u) LIST_PART(DIVIDE(FLOAT((i32)done), FLOAT((i32)all)));
    }
    if (room) ROOM_FREE(room);
    if (b >= 0 && mine_b) PART_CLOSE(b);
    if (a >= 0 && mine_a) PART_CLOSE(a);
    return good && write_all(to, map, MAP_FILE);
}

// ---- DROP

static void box_title() {                                            // « cloning reel » devient « dropping reel »
    char line[NAME_ROOM];
    put(line, put(line, 0, "dropping "), said((const Text*)((const u8*)LIST_SCREEN() + 0x28u)));
    SET_LINE(BOX_TITLE, line);
}
static void copy_box() { LIST_BOX(LIST_SCREEN(), 4); box_title(); dropping = 2; LIST_PART(0); }
static void leave(u32* list) { MODE(2); LIST_BOX(LIST_SCREEN(), 0); LIST_ROWS(list, 1); }      // la fin du CLONE de l'OS
static u32 refuse(u32* list, u32 why) { LIST_BOX(LIST_SCREEN(), 0); LIST_ROWS(list, 0); return why; }
static bool on_five_of(const char* path, int first = 4) {
    Json doc;
    JSON_MAKE(&doc, 0);
    const bool yes = JSON_FILE(path, &doc) && (on_five(&doc, "op1f_clips", first) || on_five(&doc, "clips", first));
    JSON_END(&doc);
    return yes;
}

static u32 to_same(u32* list) {                                      // le CLONE de la liste, sur la ligne retenue
    for (u32 i = 0;; ++i) {
        int place, tape;
        if (!row_at(list, i, &place, &tape)) return NO_TAPE;
        if (place != lifted.place || tape != lifted.tape) continue;
        Set s;
        if (FREE_PLACE() < 0 && !(tape >= 0 && set_read(place, &s) && has_room(&s))) return NO_ROOM;
        dropping = 1;                                                // sa fenêtre est celle de l'OS : tapes_frame change le titre
        list[LIST_AT] = ADD(FLOAT((i32)i), 0x3f000000u);
        const u32 key = NEW_KEY;
        LIST_SHIFTED(list, &key);
        return DROPPED;
    }
}

// Une cassette reste chargée pendant la copie du son, à l'arrêt. Sans cassette, un pack qui range une valeur dans tape.json
// (« tape recall ») arrêterait la machine : l'OS n'a alors plus où l'écrire (db2.cpp:146).
static u32 to_other(u32* list, int code) {
    char from[48], path[48], sound_to[48], json_to[48];
    bool good;
    const int free = FREE_PLACE();
    int before = LOADED(), place = free, tape = -1;
    Set s;
    const bool in_set = code >= (int)SETS && code != mix_code();
    if (in_set) {
        bool room = free >= 0;
        for (int p = 0; p < (int)PLACES && !room; ++p) room = !NO_LABEL(p) && set_read(p, &s) && code_of_set(&s) == code && has_room(&s);
        if (!room) return NO_ROOM;
    } else if (free < 0) return NO_ROOM;
    STOP();
    if (in_set) {                                                    // NEW : la prochaine cassette d'un jeu, ou un nouveau jeu
        const u32 key = NEW_KEY;
        LIST_KEY(list, &key);
        place = before = LOADED();
        if (place < 0 || place == lifted.place || !set_read(place, &s) || code_of_set(&s) != code) return FAILED;
        tape = (int)s.now;
        MODE((int)list[LIST_MODE]);                                  // NEW a quitté la liste
        list[LIST_TYPE] = (u32)code;
        copy_box();
    } else {
        copy_box();
        if (lifted.place == before) { EJECT(); LOAD(before, 0); }    // écrit ce qui n'est encore qu'en mémoire
    }
    source_path(from, "_map.bin", ".map");
    const u32 all = blocks_read(from, &good);
    source_path(from, ".json", ".json");
    if (!good) return refuse(list, FAILED);
    if (code != (int)EIGHT && lifted.tape < 0 && on_five_of(from)) return refuse(list, EIGHT_TRACKS);
    if (code == mix_code()) {                                        // deux pistes : rien ne doit rester sur les pistes 3 et 4
        u32 more = on_five_of(from, 2);
        for (u32 i = 2u + (u32)MAP_WORDS / 2u; i < 2u + (u32)MAP_WORDS; ++i) more |= map[i] < (u32)CHUNKS;
        if (more) return refuse(list, FOUR_TRACKS);
    }
    const bool beside = tape >= 0 && place != free;
    if (tape >= 0) {
        if (blocks_free() < all) {                                   // les undo des autres cassettes du jeu tiennent la place : changer
            LOAD(lifted.place, 0);                                   // d'emplacement les libère
            LOAD(place, 0);
            blocks_free();
        }
        put(sound_to, 0, P_MAP);
        put(json_to, 0, P_JSON);
    } else {
        for (u32 i = 0; i < (u32)CHUNKS / 32u; ++i) busy[i] = 0;
        set_path(path, place, -1, ".bin");
        if (FILE_SIZE(path) >= 0) {                                  // un jeu effacé pendant que son pack n'était pas là
            EJECT(); LOAD(before, 0);                                // le pack, s'il est revenu, l'oublie à ce chargement
            if (FILE_SIZE(path) >= 0) FILE_REMOVE(path);
        }
        unit_path(path, place, "_ext.bin");                          // la suite de la cassette qui était là : pistes 5 à 8, ou après 6 min
        if (FILE_SIZE(path) >= 0) FILE_REMOVE(path);
        unit_path(sound_to, place, "_map.bin");
        unit_path(json_to, place, ".json");
    }
    // Le son, puis tape.json, puis le nom : sans nom, l'emplacement reste libre, et une coupure ne laisse rien.
    if (!sound(place, all, sound_to) || !document(from, json_to, code, beside)) return refuse(list, FAILED);
    if (!beside) clone_label(place, lifted.name);
    if (tape >= 0) {
        name_in_set(place, tape, lifted.name);
        EJECT();                                                     // ses fichiers vides sont écrits une dernière fois, puis remplacés
        unit_path(path, place, "_map.bin");
        FILE_RENAME(P_MAP, path);
        unit_path(path, place, ".json");
        FILE_RENAME(P_JSON, path);
    }
    LOAD(place, beside ? 0 : 1);                                     // 1 : comme un CLONE, les packs lui donnent ses faces et ses sons
    op1f_log(3, LOG_FILE, 2, "tape operations: tape %d (%d) dropped as type %d: place %d (%d), %d blocks", lifted.place + 1, lifted.tape + 1, code, place + 1, tape + 1, (int)all);
    leave(list);
    return DROPPED;
}

static u32 drop(u32* list) {
    const int code = (int)list[LIST_TYPE];
    if (!still_there()) { lifted.held = false; return NO_TAPE; }
    u32 is = lifted.tape >= 0 || lifted.code >= (int)SETS ? seconds_of(lifted.code) : 360u;
    if (lifted.tape < 0) {
        char path[48];
        Json doc;
        unit_path(path, lifted.place, ".json");
        JSON_MAKE(&doc, 0);
        const bool read = JSON_FILE(path, &doc), eight = read && (on_five(&doc, "op1f_clips") || on_five(&doc, "clips"));
        // DISK MINI de 12 min, sauf un ancien disque fait avec huit pistes
        if (read && lifted.code == (int)DISK && !eight && !(JSON_HAS(&doc, EIGHT_KEY) && JSON_INT(JSON_GET(&doc, EIGHT_KEY)) == 1)) is = disk_seconds();
        JSON_END(&doc);
    }
    if (code == lifted.code && (lifted.tape >= 0 || code == (int)EIGHT || is > 360u)) return to_same(list);
    if (seconds_of(code) < is) return TOO_SHORT;
    if (is > 360u) return FAILED;                                    // DISK MINI de 12 min vers MIXTAPE : non prévu
    return to_other(list, code);
}

// Le thread des touches, avant la liste. LIFT et DROP n'y font rien à l'origine.
int tapes_input(const Op1fInput* e) {
    if (e->screen != (unsigned)LIST || e->thread != (unsigned)OP1F_KEY_THREAD || (e->what != (unsigned)OP1F_DOWN && e->what != (unsigned)OP1F_DOWN_SHIFT)) return 0;
    if (e->key != (unsigned)LIFT_KEY && e->key != (unsigned)DROP_KEY) return 0;
    u32* list = (u32*)ACTIVE;
    if (!list || ((const u32*)list[0])[3] != 0x8c0d8750u) return 0;
    if (list[LIST_STATE] != 0u || BOX_SHOWN != 0u || LIST_SHUT()) return 1;       // un nom en cours, DELETE?
    if (e->key == (unsigned)LIFT_KEY) { lift(list); return 1; }
    const u32 end = drop(list);
    dropping = 0;
    if (end != (u32)DROPPED) say(end, end == (u32)NO_TAPE ? "" : lifted.name);
    return 1;
}

void tapes_frame(const Op1fFrame* now) {
    static u32 left;
    static void* picture;
    static u32 tried;
    static const char* const WORDS[] = { "", "lifted", "dropped", "too short", "no room", "no tape", "8 tracks", "not done", "4 tracks" };
    if (dropping == 1u && BOX_SHOWN == 4u) { box_title(); dropping = 2; }
    const u32 what = word, was = left, is = POPUP_LEFT;
    left = is;
    if (!what) return;
    const bool ours = opened != 0 || is <= was;                      // remontée sans nous : l'OS l'a rouverte, pour DELETED
    opened = 0;
    if ((i32)is <= 0 || !ours) { word = 0; own_title(true); return; }          // fermée : le titre de l'OS revient
    if (!picture && tried < 4u) { ++tried; picture = op1f_picture(&op1f_card_tape_operations, "tape_ops_popup.svg"); }
    if (!picture || !now->canvas || what > (u32)FOUR_TRACKS) return;
    op1f_text_set(picture, "to_title", WORDS[what], 0, OP1F_CENTRE);
    void* as_screen[2] = { 0, picture };
    SCREEN_DRAW(as_screen);
}
