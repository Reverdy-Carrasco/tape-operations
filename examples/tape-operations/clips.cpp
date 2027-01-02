// tape operations (OP-1 Field, OS 1.7.3) : les clips. Reprend shift-lifting v29, avec des réglages renommés.
//
// SHIFT+LIFT garde la structure des clips de la boucle ; DROP repose chaque clip à sa place et ne touche pas
// à ce qui se trouve dans les silences. Tout se fait dans les commandes du firmware, sur leur propre thread :
//
//   sl_capture  dans la commande « lift de toutes les pistes » (0x8f00b24c), après les coupes aux bords de la
//               boucle et avant la copie du son : note les clips de [début, fin) avec leurs fondus.
//   sl_drop     à la place des deux appels du « drop worker » (0x8f00a870) : l'appelle une fois par clip.
//   sl_offset   décalage, en octets, ajouté à la lecture du presse-papiers (stubs op1f_sl_read, op1f_sl_read_mix).
//
// Aucun réglage. Ce qui se pose sur une place vide se pose tout de suite. Par-dessus un clip, une fenêtre demande (prompt.cpp) :
//
//   OVERWRITE  le son posé remplace ce qui est sur la bande. Pour SHIFT+DROP, la place est d'abord vidée (make_room).
//   OVERDUB    il s'y ajoute, avec le mixage de SHIFT+DROP (0x8f020d90) ; pour DROP, appelé piste par piste.
//
// Le slide reste celui d'origine.
//
// Undo, tape.json et fondus restent ceux du firmware. Si le presse-papiers n'est plus celui de notre capture
// (LIFT simple, slide, son du sampler, redémarrage), le DROP est celui d'origine. De même vers les pistes 5 à 8 du pack
// « 8 tracks ».

#include "build_r6e_card.h"
#include "mixdown.h"
#include "prompt.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned short u16;

typedef void (*LogFn)(int level, const char* file, int line, const char* format, ...);
typedef void* (*StoreFn)();
typedef void (*PutBackFn)(u32 track, i32 clip, i32 kind);
typedef void (*WorkerFn)(const void* record, u32 src, u32 dst, i32 pos, i32 end, i32 mix);
typedef i32 (*AtFn)(u32 track, i32 position);
typedef i32 (*AddFn)(void* store, const i32* record);
typedef void (*KeepEdgeFn)(u32 track, i32 clip, i32 kind);
typedef void (*MixFn)(const void* params);
typedef void (*ClearFn)(u32 track, i32 start, i32 end);
typedef void (*LightFn)(i32 track, i32 start, i32 end, i32 all);
#define STOCK_CLIP_AT     ((AtFn)0x8d4edfa0u)
#define STOCK_CLIP_ADD    ((AddFn)0x8d4ee574u)       // fait la place : raccourcit, coupe ou retire ce qui est dessous
#define STOCK_KEEP_EDGE   ((KeepEdgeFn)0x8f00a120u)  // garde 512 frames d'un bord, comme le fait CUT
#define STOCK_DROP_MIX    ((MixFn)0x8f020d90u)       // lit la bande, y ajoute le presse-papiers, réécrit
#define STOCK_CLEAR       ((ClearFn)0x8f01f73cu)     // écrit des zéros ; réserve toute la longueur en mémoire
#define STOCK_LIGHT       ((LightFn)0x8fc809fcu)
#define STOCK_LOG         ((LogFn)0x8c053a20u)
#define STOCK_CLIP_STORE  ((StoreFn)0x8d4ed944u)
#define STOCK_PUT_BACK    ((PutBackFn)0x8f00a284u)   // remet les 512 frames d'avant fondu (0 : début, 1 : fin)
#define STOCK_DROP_WORKER ((WorkerFn)0x8f00a870u)

static const char LOG_FILE[] = "op1f/tape-operations.cpp";

enum { STORE_CLIPS = 512, STASH_MAX = 256, RECORD_WORDS = 7, TRACKS = 4 };
enum { CH = 0, PAD = 1, START = 5, STOP = 6 };       // mots d'un enregistrement de clip
enum { FADE_IN = 128, FADE_OUT = 256 };                // ceux du firmware
enum { CHUNK_FRAMES = 16384 };                          // un bloc de la bande
enum { BITS_AT = 0x3800, FREE_AT = 0x3840, PAD_FRAMES = 512, CONTENT_TAPE = 1 };

// L'état du presse-papiers du firmware.
struct Clipboard {
    u32 word0;
    const i32* begin;                                // les pistes prises
    const i32* end;
    const i32* room;
    i32 volumes[4];
    i32 pans[4];
    i32 records[TRACKS][RECORD_WORDS];
    i32 length;                                      // +0xa0
    i32 content;                                     // +0xa4
};
#define CLIPBOARD ((const volatile Clipboard*)0x84bdd944u)

struct Clip { i32 w[RECORD_WORDS]; };                // START et STOP relatifs au début de la section

static Clip stash[STASH_MAX];
static i32 stash_n;
static i32 stash_length;
static u32 stash_tracks;
static i32 stash_records[TRACKS][RECORD_WORDS];      // ceux du presse-papiers : son identité

extern "C" u32 sl_offset asm("op1f_sl_offset");
u32 sl_offset;

extern "C" void sl_capture(const i32* command) asm("op1f_sl_capture");
extern "C" void sl_drop(const void* record, u32 src, u32 dst, i32 pos, i32 end, i32 mix) asm("op1f_sl_drop");

extern "C" u32 sl_slide asm("op1f_sl_slide");         // le drop en cours termine un slide
u32 sl_slide;
static i32 fade_frames;                              // longueur du son ajouté ; 0 : pas de fondu
static bool fade_start, fade_end;

extern "C" void sl_fade(i32* frames, u32 offset, u32 bytes) asm("op1f_sl_fade");

// Sans question posée (rien dessous, ou la demande d'un autre pack) : DROP remplace, SHIFT+DROP ajoute, comme à l'origine.
static bool overdub_drop() { return prompt_choice() == OVERDUB; }
static bool replace_mix() { return prompt_choice() == OVERWRITE; }

void sl_forget() { stash_n = 0; }

static u32 clipboard_tracks() {
    u32 mask = 0;
    for (const i32* t = CLIPBOARD->begin; t != CLIPBOARD->end; ++t) mask |= 1u << (*t & 31);
    return mask;
}

static bool is_ours(i32 length) {
    if (!stash_n || CLIPBOARD->content != CONTENT_TAPE) return false;
    if (CLIPBOARD->length != stash_length || length != stash_length) return false;
    if (clipboard_tracks() != stash_tracks) return false;
    for (i32 t = 0; t < TRACKS; ++t)
        for (i32 k = 0; k < RECORD_WORDS; ++k)
            if (CLIPBOARD->records[t][k] != stash_records[t][k]) return false;
    return true;
}

// command : +0x14 début, +0x18 fin de la section.
void sl_capture(const i32* command) {
    const i32 from = command[5], to = command[6];
    stash_n = 0;
    const i32* store = (const i32*)STOCK_CLIP_STORE();
    if (!store || to <= from) return;
    const u32 tracks = clipboard_tracks();
    const volatile u16* bits = (const volatile u16*)((const char*)store + BITS_AT);

    i32 n = 0;
    for (i32 id = 0; id < STORE_CLIPS; ++id) {
        if (!(bits[id >> 4] & (1u << (id & 15)))) continue;
        const volatile i32* r = store + id * RECORD_WORDS;
        Clip c;
        for (i32 k = 0; k < RECORD_WORDS; ++k) c.w[k] = r[k];
        if (!(tracks & (1u << (c.w[CH] & 31))) || c.w[STOP] <= from || c.w[START] >= to) continue;
        if (n == STASH_MAX) {
            STOCK_LOG(3, LOG_FILE, 1, "more than %d clips: this lift stays a block", (i32)STASH_MAX);
            return;
        }
        // Le firmware ne le fait que pour le clip au début de la section : sans cela, les bords des autres
        // clips seraient copiés déjà fondus, puis fondus une seconde fois au drop.
        if (c.w[STOP] - c.w[START] >= PAD_FRAMES) {
            if (c.w[PAD] >= 0) STOCK_PUT_BACK((u32)c.w[CH], id, 0);
            if (c.w[PAD + 1] >= 0) STOCK_PUT_BACK((u32)c.w[CH], id, 1);
        }
        // Une coupe refusée par le firmware (bord à une frame près) laisse un clip qui dépasse.
        if (c.w[START] < from) c.w[START] = from;
        if (c.w[STOP] > to) c.w[STOP] = to;
        c.w[START] -= from;
        c.w[STOP] -= from;
        i32 at = n++;                                // rangés par début
        for (; at > 0 && stash[at - 1].w[START] > c.w[START]; --at) stash[at] = stash[at - 1];
        stash[at] = c;
    }
    stash_length = to - from;
    stash_tracks = tracks;
    for (i32 t = 0; t < TRACKS; ++t)
        for (i32 k = 0; k < RECORD_WORDS; ++k) stash_records[t][k] = CLIPBOARD->records[t][k];
    stash_n = n;
    STOCK_LOG(3, LOG_FILE, 1, "lift: %d clips in [%d..%d], tracks 0x%x", n, from, to, tracks);
}

// Appelée après chaque lecture du presse-papiers par le mixage (op1f_sl_read_mix) : fond les bords du son ajouté,
// et lui seul. offset : la place de ce morceau dans le son ajouté.
void sl_fade(i32* frames, u32 offset, u32 bytes) {
    if (!fade_frames) return;
    const i32 first = (i32)(offset >> 3), last = first + (i32)(bytes >> 3);
    if (fade_start)
        for (i32 f = first; f < last && f < FADE_IN; ++f) {
            i32* at = frames + 2 * (f - first);
            at[0] = (at[0] >> 7) * f;
            at[1] = (at[1] >> 7) * f;
        }
    if (fade_end) {
        i32 f = fade_frames - FADE_OUT;
        if (f < first) f = first;
        for (; f < last; ++f) {
            i32* at = frames + 2 * (f - first);
            const i32 left = fade_frames - 1 - f;
            at[0] = (at[0] >> 8) * left;
            at[1] = (at[1] >> 8) * left;
        }
    }
}

static bool on_a_clip(const char* store, u32 track, i32 from, i32 to) {
    const volatile u16* bits = (const volatile u16*)(store + BITS_AT);
    for (i32 id = 0; id < STORE_CLIPS; ++id) {
        if (!(bits[id >> 4] & (1u << (id & 15)))) continue;
        const volatile i32* r = (const volatile i32*)store + id * RECORD_WORDS;
        if ((u32)r[CH] == track && r[START] < to && r[STOP] > from) return true;
    }
    return false;
}

// Ajoute à la bande [from, to) de dst le son du presse-papiers à partir de la frame `at`.
static void mix_in(char* store, u32 src, u32 dst, i32 from, i32 to, i32 at, bool fade_a, bool fade_b) {
    const i32 record[RECORD_WORDS] = { (i32)dst, -1, -1, -1, -1, from, to };
    const i32 id = STOCK_CLIP_ADD(store, record);
    if (id < 0) return;
    STOCK_LIGHT((i32)dst, from, to, 0);
    // L'état que lit le mixage : sa liste de pistes. Avec une seule, il ajoute le son tel quel.
    const i32 source = (i32)src;
    const struct { u32 word0; const i32* begin; const i32* end; } state = { 0, &source, &source + 1 };
    const struct { const void* state; u32 dst; i32 pos, frames; const volatile i32* volumes; const volatile i32* pans; }
        params = { &state, dst, from, to - from, CLIPBOARD->volumes, CLIPBOARD->pans };
    fade_frames = to - from;
    fade_start = fade_a;
    fade_end = fade_b;
    sl_offset = (u32)at << 3;
    STOCK_DROP_MIX(&params);
    sl_offset = 0;
    fade_frames = 0;
    // Là où un clip en place a été coupé, le son continue : garder les bords comme après un CUT.
    const i32 before = from >= 2 ? STOCK_CLIP_AT(dst, from - 2) : -1;
    const i32 after = STOCK_CLIP_AT(dst, to + 1);
    if (before >= 0 && before != id) {
        STOCK_KEEP_EDGE(dst, before, 3);
        STOCK_KEEP_EDGE(dst, before, 1);
        STOCK_KEEP_EDGE(dst, id, 2);
        STOCK_KEEP_EDGE(dst, id, 0);
    }
    if (after >= 0 && after != id) {
        STOCK_KEEP_EDGE(dst, id, 3);
        STOCK_KEEP_EDGE(dst, id, 1);
        STOCK_KEEP_EDGE(dst, after, 2);
        STOCK_KEEP_EDGE(dst, after, 0);
    }
}

// SHIFT+DROP sur REPLACE : vide [from, to) de dst avant le mixage du firmware. Un clip y est posé d'abord : il retire,
// raccourcit ou coupe ceux d'en dessous, et le drop worker, qui prend ensuite sa place, fond les deux bords comme pour
// un DROP simple (sur un clip plus long, le mixage laisse la fin sans fondu : le son y continue, ici non).
static void make_room(char* store, u32 dst, i32 from, i32 to) {
    if (to <= from) return;
    const i32 record[RECORD_WORDS] = { (i32)dst, -1, -1, -1, -1, from, to };
    if (*(const volatile i32*)(store + FREE_AT) < 4 || STOCK_CLIP_ADD(store, record) < 0) {
        STOCK_LOG(3, LOG_FILE, 1, "shift + drop: too few free clips, added to the tape");
        return;
    }
    for (i32 at = from; at < to;) {
        i32 next = (at / CHUNK_FRAMES + 1) * CHUNK_FRAMES;
        if (next > to) next = to;
        STOCK_CLEAR(dst, at, next);
        at = next;
    }
    STOCK_LOG(3, LOG_FILE, 1, "shift + drop: track %u cleared in [%d..%d]", dst, from, to);
}

// Combien de clips notés sont à poser depuis src ; 0 : la section se pose en un bloc.
static i32 clips_from(const char* store, u32 src, u32 dst, i32 length) {
    // Pistes 5 à 8 (pack « 8 tracks ») : il fait la copie et le mixage avec son propre code, qui ne passe pas par
    // sl_offset ; chaque clip recevrait le début du presse-papiers. La section s'y pose donc en un bloc.
    if (src >= TRACKS || dst >= TRACKS || !is_ours(length)) return 0;
    i32 n = 0;
    for (i32 k = 0; k < stash_n; ++k) n += (u32)stash[k].w[CH] == src;
    // Chaque clip posé prend un enregistrement, deux s'il coupe un clip en place.
    const i32 free_clips = *(const volatile i32*)(store + FREE_AT);
    if (n && free_clips < 2 * n + 2) {
        STOCK_LOG(3, LOG_FILE, 1, "drop: %d free clips for %d, dropped as a block", free_clips, n);
        return 0;
    }
    return n;
}

// Pour la question seulement. Deux bords qui se chevauchent de moins de NEAR frames (6 ms) ne comptent pas.
static bool over(const char* store, u32 track, i32 from, i32 to) {
    enum { NEAR = 256 };
    const volatile u16* bits = (const volatile u16*)(store + BITS_AT);
    for (i32 id = 0; id < STORE_CLIPS; ++id) {
        if (!(bits[id >> 4] & (1u << (id & 15)))) continue;
        const volatile i32* r = (const volatile i32*)store + id * RECORD_WORDS;
        if ((u32)r[CH] != track) continue;
        const i32 a = r[START], b = r[STOP], near = to - from > 2 * NEAR && b - a > 2 * NEAR ? NEAR : 0;
        if (a < to - near && b > from + near) return true;
    }
    return false;
}
bool sl_covers(u32 src, u32 dst, i32 pos, i32 end, bool whole) {
    const char* store = (const char*)STOCK_CLIP_STORE();
    if (!store) return false;
    if (whole || !clips_from(store, src, dst, end - pos)) return over(store, dst, pos, end);
    for (i32 k = 0; k < stash_n; ++k)
        if ((u32)stash[k].w[CH] == src && over(store, dst, pos + stash[k].w[START], pos + stash[k].w[STOP])) return true;
    return false;
}

void sl_drop(const void* record, u32 src, u32 dst, i32 pos, i32 end, i32 mix) {
    char* store = (char*)STOCK_CLIP_STORE();
    if (mix || sl_slide || !store) {
        if (mix && !sl_slide && store && replace_mix()) make_room(store, dst, pos, end);
        STOCK_DROP_WORKER(record, src, dst, pos, end, mix);
        return;
    }
    const bool overdub = overdub_drop();
    const i32 n = clips_from(store, src, dst, end - pos);
    i32 mixed = 0;
    if (!n) {
        if (overdub && on_a_clip(store, dst, pos, end)) {
            mix_in(store, src, dst, pos, end, 0, true, true);
            mixed = 1;
        } else {
            STOCK_DROP_WORKER(record, src, dst, pos, end, 0);
        }
        STOCK_LOG(3, LOG_FILE, 1, "drop: track %u to %u, block at %d, %d mixed", src, dst, pos, mixed);
        return;
    }
    const Clip* previous = 0;
    for (i32 k = 0; k < stash_n; ++k) {
        const Clip& c = stash[k];
        if ((u32)c.w[CH] != src) continue;
        const Clip* next = 0;
        for (i32 j = k + 1; j < stash_n && !next; ++j)
            if ((u32)stash[j].w[CH] == src) next = &stash[j];
        const i32 from = pos + c.w[START], to = pos + c.w[STOP];
        if (overdub && on_a_clip(store, dst, from, to)) {
            // Pas de fondu là où le son continue dans le clip voisin de la section (un CUT).
            const bool joined_a = previous && previous->w[STOP] == c.w[START] && (c.w[PAD + 2] >= 0 || previous->w[PAD + 3] >= 0);
            const bool joined_b = next && next->w[START] == c.w[STOP] && (c.w[PAD + 3] >= 0 || next->w[PAD + 2] >= 0);
            mix_in(store, src, dst, from, to, c.w[START], !joined_a, !joined_b);
            ++mixed;
        } else {
            sl_offset = (u32)c.w[START] << 3;        // une frame : 8 octets
            STOCK_DROP_WORKER(c.w, src, dst, from, to, 0);
            sl_offset = 0;
        }
        previous = &c;
    }
    STOCK_LOG(3, LOG_FILE, 1, "drop: track %u to %u, %d clips at %d, %d mixed", src, dst, n, pos, mixed);
}
