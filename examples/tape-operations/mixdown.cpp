// tape operations (OP-1 Field, OS 1.7.3) : LIFT et DROP sur un mixdown, page COM, partie MIXDOWN active.
//
//   LIFT  copie la face affichée dans le presse-papiers de la bande, comme le LIFT d'un clip d'une seule piste. La face
//         reste. DROP et SHIFT+DROP sur la bande sont alors ceux du firmware : piste au choix, autre cassette, undo.
//   DROP  écrit ce mixdown sur la face affichée, à la place de ce qu'elle contient. Seulement un mixdown pris ici : un clip
//         de la bande ne remplace jamais une face.
//
// La copie passe par la file des éditions du firmware (0x84bdd8a8), celle de ses propres LIFT et DROP, avec deux codes à
// nous, reconnus à 0x8f00bd5e (op1f_mix_job). Tant que le travail n'est pas fini, sa demande reste dans la file : le firmware
// refuse toute autre édition, et chaque passage de sa boucle principale en fait une tranche, pour que la bande et l'écran
// continuent. L'enregistreur des mixdowns tourne sur ce même thread.
//
// Le son : 16 bits sur une face, 32 bits dans le presse-papiers. Les 16 bits sont les bits hauts, donc une face posée sur
// une autre est identique au bit près.
//
// Avec « tape mixdowns », la table des partitions et les durées sont déjà celles de la cassette chargée. Deux choses à
// connaître de ce pack : les durées permises (9:59 par face, 12:00 pour les deux) et la place de ce qui dépasse 64 Mio, à
// la fin de l'autre face, par blocs de 64 Kio à rebours. Il refuse une durée quand les faces ne sont pas à la cassette
// chargée (une cassette de vtape) : c'est essayé avant d'écrire quoi que ce soit.

#include "build_r6e_card.h"
#include "mixdown.h"
#include "tapes.h"
#include "prompt.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned char u8;

#define W(a)            (*(volatile u32*)(a))
#define B(a)            (*(volatile u8*)(a))
#define PART(n)         (0x84020c4cu + 20u * (u32)(n))        // +4 début (512 Kio), +16 ouverte
#define SIDE_NOW        0x84021c54u                            // l'enregistreur : 0 repos, 1 lecture, 2 prise, 3 change de face
#define SIDE_ASKED      0x84021c58u
#define SIDE_SHOWN      0x84021c5cu
#define SIDE_AT         0x849c14e4u
#define SIDE_LENGTH(s)  (0x8401f058u + 4u * (s))              // en frames
#define SIDE_LIMIT_CODE 0x8d502080u                            // la limite d'une prise, que « tape mixdowns » remplace
#define TAPE_MOVES      0x11905a04u
#define OUTPUT_CTL      0x849a8b04u                            // crans de l'encodeur (+0x18) / crans par choix (+0x14) : 0 MIXDOWN, 1 la radio
#define SIDE_SERVICE    ((void (*)(void))0x8d502310u)
#define SIDE_SET_A      ((void (*)(u32))0x8d4efb28u)
#define SIDE_SET_B      ((void (*)(u32))0x8d4efbf0u)
#define PART_OPEN       ((i32 (*)(const char*))0x8d501008u)
#define PART_CLOSE      ((i32 (*)(i32))0x8d500438u)
#define PART_READ       ((PartIo)0x8d500688u)
#define PART_WRITE      ((PartIo)0x8d500b88u)
#define PART_SYNC       ((void (*)(void))0x8d500f94u)
typedef i32 (*PartIo)(i32 part, u32 at, u32 bytes, void* data);
#define HEAP_GET        ((void* (*)(u32, u32))0x8d4e4324u)    // alignement, taille
#define HEAP_FREE       ((void (*)(void*))0x8d4e43a4u)
#define EDITS_BUSY      ((i32 (*)(void))0x8f00bfbcu)
#define EDIT_INIT       ((void (*)(void*))0x8f0098a2u)
#define EDIT_PUSH       ((void (*)(void*, const void*))0x8f009af8u)
#define EDITS           ((void*)0x84bdd8a8u)
#define CLIP_FORGET     ((void (*)(void))0x8f00b194u)         // vide le presse-papiers
#define CLIP_TRACKS     ((void (*)(void*, const void*))0x8f0099a4u)
#define CLIP_KEEP       ((void (*)(void))0x8f009e94u)         // écrit user/clipboard.json
#define CLIP            0x84bdd944u
#define LOG             ((void (*)(int, const char*, int, const char*, ...))0x8c053a20u)

static const char LOG_FILE[] = "op1f/tape-operations.cpp";
static const char* const SIDE_NAME[2] = { "album/side_a.raw", "album/side_b.raw" };
static const char* const CLIP_NAME[2] = { "clipboard/track_1.raw", "clipboard/track_2.raw" };

enum { SIDE_PART = 8, CLIP_PART = 11, PART_OPENED = 16 };
enum { LIFT_KEY = 10, DROP_KEY = 11, OUTPUT_SCREEN = 44, COM_SCREEN = 47 };
enum { JOB_LIFT = 0x4d49584c, JOB_DROP = 0x4d495844 };         // les codes dans la file
enum { CHUNK = 16384, HALF = 0x4000000, HALF_FRAMES = HALF / 4, BLOCK = CHUNK * 4 };
enum { CLIP_HALF = 0x8000000 };                                 // une piste du presse-papiers : 128 Mio, 6:20
enum { STOCK_LIMIT = 15875968, STOCK_LIMIT_LDI = 0x3f80 };
enum { SIDE_MOST = 599 * 44100, BOTH_MOST = 720 * 44100 + 22050 };   // ceux de « tape mixdowns »
enum { SLICE_MOVING = 6400000, SLICE_STILL = 32000000 };       // cycles par passage : 16 ms, 80 ms
enum { LIFTING = 1, DROPPING, LIFTED, DROPPED, TOO_LONG, EMPTY, NOTHING, FAILED };

static struct {
    u32 on, drop, side, frames, at;
    i32 album, clip[2];
    short* narrow;
    i32* wide;
} job;
static u32 lifted;                                              // la longueur du mixdown dans le presse-papiers, 0 : aucun
static volatile u32 working;                                    // demandé ou en cours
static volatile u32 word;                                       // pour l'écran : ce qui se passe, << 24 | les 1/1000 faits
static volatile u32 word_n;

static void say(u32 what, u32 done) { word = (what << 24) | done; if (what >= LIFTED) ++word_n; }
static u32 cycles() { u32 c; __asm__ volatile("%0 = CYCLES;" : "=d"(c)); return c; }
static bool part_free(u32 n) { return B(PART(n) + PART_OPENED) == 0; }

// Le presse-papiers porte notre marque : un début négatif, qu'aucun clip de la bande ne peut avoir. Seules les marges de cet
// enregistrement sont lues par le DROP du firmware.
static bool holds_mixdown() {
    const u32 first = W(CLIP + 4), last = W(CLIP + 8);
    return lifted && last - first == 4 && W(first) == 0 && W(CLIP + 0xa4) == 1 && W(CLIP + 0xa0) == lifted
        && W(CLIP + 0x30 + 20) == 0u - lifted && W(CLIP + 0x30 + 24) == 0;
}

static bool longer_sides() { return *(const volatile unsigned short*)(SIDE_LIMIT_CODE + 4) != STOCK_LIMIT_LDI || W(SIDE_LIMIT_CODE) != 0x00f2da01u; }
static u32 side_limit(u32 side) {
    if (!longer_sides()) return STOCK_LIMIT;
    const u32 other = W(SIDE_LENGTH(side ^ 1u)), room = other < (u32)BOTH_MOST ? (u32)BOTH_MOST - other : 0u;
    return room < (u32)SIDE_MOST ? room : (u32)SIDE_MOST;
}
static void side_set(u32 side, u32 frames) { if (side) SIDE_SET_B(frames); else SIDE_SET_A(frames); }

// Un bloc de la face : au-delà de 64 Mio, il est à la fin de l'autre.
static bool side_io(PartIo io, u32 at, u32 bytes) {
    if (at < (u32)HALF) return io(job.album, at, bytes, job.narrow) == (i32)bytes;
    const u32 over = at - (u32)HALF, mine = PART(SIDE_PART + job.side) + 4, own = W(mine);
    if (over >= (u32)HALF) return false;
    W(mine) = W(PART(SIDE_PART + (job.side ^ 1u)) + 4);
    const i32 got = io(job.album, (u32)HALF - (u32)BLOCK - over, bytes, job.narrow);
    W(mine) = own;
    return got == (i32)bytes;
}
// Un bloc du presse-papiers : au-delà de 6:20, il est dans la piste 2, libre puisqu'une seule est prise.
static bool clip_io(PartIo io, u32 at, u32 bytes) {
    const u32 half = at >= (u32)CLIP_HALF;
    return io(job.clip[half], half ? at - (u32)CLIP_HALF : at, bytes, job.wide) == (i32)bytes;
}

static void finish(u32 what) {
    PART_SYNC();
    if (job.album >= 0) PART_CLOSE(job.album);
    for (u32 i = 0; i < 2; ++i) if (job.clip[i] >= 0) PART_CLOSE(job.clip[i]);
    if (job.narrow) HEAP_FREE(job.narrow);
    if (job.wide) HEAP_FREE(job.wide);
    LOG(3, LOG_FILE, 1, "mixdown %s: side %u, %u frames, end %u", job.drop ? "drop" : "lift", job.side, job.frames, what);
    job.on = 0;
    working = 0;
    say(what, 0);
}

static bool begin(bool drop) {
    job.on = 1;
    job.drop = drop;
    job.at = job.frames = 0;
    job.album = job.clip[0] = job.clip[1] = -1;
    job.narrow = 0;
    job.wide = 0;
    if (W(SIDE_NOW) == 2 || W(SIDE_ASKED) == 2) { finish(0); return false; }   // une prise n'est jamais coupée
    if (W(SIDE_NOW) || W(SIDE_ASKED)) { W(SIDE_ASKED) = 0; SIDE_SERVICE(); }    // la lecture s'arrête, comme avec T2
    job.side = B(SIDE_SHOWN) != 0;
    if (W(SIDE_NOW) || !part_free(SIDE_PART) || !part_free(SIDE_PART + 1) || !part_free(CLIP_PART) || !part_free(CLIP_PART + 1)) {
        finish(FAILED);
        return false;
    }
    if (drop && !holds_mixdown()) { finish(NOTHING); return false; }
    job.album = PART_OPEN(SIDE_NAME[job.side]);                 // ouverte, sa place ne change plus, même si la cassette change
    job.frames = drop ? lifted : W(SIDE_LENGTH(job.side));
    if (!job.frames) { finish(EMPTY); return false; }
    if (drop && job.frames > side_limit(job.side)) { finish(TOO_LONG); return false; }
    job.clip[0] = PART_OPEN(CLIP_NAME[0]);
    if (job.frames > (u32)HALF_FRAMES) job.clip[1] = PART_OPEN(CLIP_NAME[1]);
    job.narrow = (short*)HEAP_GET(32, CHUNK * 4);
    job.wide = (i32*)HEAP_GET(32, CHUNK * 8);
    if (job.album < 0 || job.clip[0] < 0 || (job.frames > (u32)HALF_FRAMES && job.clip[1] < 0) || !job.narrow || !job.wide) {
        finish(FAILED);
        return false;
    }
    if (drop) {
        const u32 before = W(SIDE_LENGTH(job.side));
        side_set(job.side, before == 1 ? 2 : 1);                // refusée : la face n'est pas à cette cassette
        if (W(SIDE_LENGTH(job.side)) != (before == 1 ? 2u : 1u)) { finish(FAILED); return false; }
        side_set(job.side, 0);                                  // rien ne compte avant la fin
    } else {
        CLIP_FORGET();
        lifted = 0;
        sl_forget();
    }
    return true;
}

static bool copy_chunk() {
    const u32 left = job.frames - job.at, n = left < (u32)CHUNK ? left : (u32)CHUNK;
    if (job.drop) {
        if (!clip_io(PART_READ, job.at * 8u, n * 8u)) return false;
        const i32* from = job.wide;
        short* to = job.narrow;
        for (u32 i = 0; i < 2 * n; ++i) to[i] = (short)(from[i] >> 16);
        if (!side_io(PART_WRITE, job.at * 4u, n * 4u)) return false;
    } else {
        if (!side_io(PART_READ, job.at * 4u, n * 4u)) return false;
        const short* from = job.narrow;
        i32* to = job.wide;
        for (u32 i = 0; i < 2 * n; ++i) to[i] = (i32)((u32)(i32)from[i] << 16);
        if (!clip_io(PART_WRITE, job.at * 8u, n * 8u)) return false;
    }
    job.at += n;
    return true;
}

static void done() {
    if (job.drop) {
        side_set(job.side, job.frames);
        W(SIDE_AT) = 0;
        finish(DROPPED);
        return;
    }
    static const i32 one = 0;                                   // la piste 1 du presse-papiers
    const struct { u32 word0; const i32* begin; const i32* end; const i32* room; } tracks = { 0, &one, &one + 1, &one + 1 };
    CLIP_TRACKS((void*)CLIP, &tracks);
    W(CLIP + 0x30) = 0;
    for (u32 k = 1; k < 5; ++k) W(CLIP + 0x30 + 4 * k) = 0xffffffffu;
    W(CLIP + 0x30 + 20) = 0u - job.frames;
    W(CLIP + 0x30 + 24) = 0;
    W(CLIP + 0xa4) = 1;                                         // le contenu : de la bande
    W(CLIP + 0xa0) = job.frames;
    lifted = job.frames;
    CLIP_KEEP();
    finish(LIFTED);
}

// Du stub à 0x8f00bd5e, sur la boucle principale. Réponse : 0 le travail continue au prochain passage, 1 il est fini, 2 la
// demande n'est pas à nous.
extern "C" u32 mix_step(u32 code) asm("op1f_mix_step");
u32 mix_step(u32 code) {
    if (code != (u32)JOB_LIFT && code != (u32)JOB_DROP) return 2;
    if (!job.on && !begin(code == (u32)JOB_DROP)) return 1;
    const u32 from = cycles(), slice = W(TAPE_MOVES) ? SLICE_MOVING : SLICE_STILL;
    do {
        if (!copy_chunk()) { finish(FAILED); return 1; }
        if (job.at == job.frames) { done(); return 1; }
    } while (cycles() - from < slice);
    u32 part = job.frames >> 10, all = 0;                       // sans division
    if (part) for (u32 left = job.at; left >= part; left -= part) ++all;
    say(job.drop ? DROPPING : LIFTING, all);
    return 0;
}

// Le thread des touches, avant la page COM.
extern "C" int tape_operations_input(const Op1fInput* e) OP1F_NAMED("tape_operations_input");
int tape_operations_input(const Op1fInput* e) {
    if (prompt_input(e)) return 1;                             // la question d'un DROP
    if (tapes_input(e)) return 1;                              // la liste des cassettes
    if (e->what != (unsigned)OP1F_DOWN && e->what != (unsigned)OP1F_DOWN_SHIFT) return 0;
    if (e->thread != (unsigned)OP1F_KEY_THREAD || (e->screen != (unsigned)OUTPUT_SCREEN && e->screen != (unsigned)COM_SCREEN)) return 0;
    const u32 key = e->key;
    // Pendant la copie la face est ouverte : ni lecture, ni prise, ni disque MTP.
    if (working && ((key >= 6 && key <= 9) || (key >= 54 && key <= 57))) return 1;
    if (e->screen != (unsigned)OUTPUT_SCREEN || e->what != (unsigned)OP1F_DOWN || (key != LIFT_KEY && key != DROP_KEY)) return 0;
    if ((i32)W(OUTPUT_CTL + 0x18) >= (i32)W(OUTPUT_CTL + 0x14)) return 0;   // la radio
    if (working || EDITS_BUSY()) return 1;
    u32 edit[17];
    for (u32 i = 0; i < 17; ++i) edit[i] = 0;
    EDIT_INIT(edit);
    edit[0] = key == LIFT_KEY ? JOB_LIFT : JOB_DROP;
    working = 1;
    EDIT_PUSH(EDITS, edit);
    return 1;
}

// L'écran : sous MIXDOWN, ce qui se fait, et un trait qui avance.
extern "C" void tape_operations_frame(const Op1fFrame* now) OP1F_NAMED("tape_operations_frame");
void tape_operations_frame(const Op1fFrame* now) {
    prompt_frame(now);
    tapes_frame(now);
    static u32 seen, since;
    static const char* const WORDS[] = { "", "LIFTING", "DROPPING", "LIFTED", "DROPPED", "TOO LONG", "EMPTY", "NO MIXDOWN", "NOT DONE" };
    const u32 is = word, what = is >> 24;
    if (seen != word_n) { seen = word_n; since = now->ms; }
    if (!what || what > FAILED || now->screen != (unsigned)OUTPUT_SCREEN || !now->canvas) return;
    if (what >= LIFTED && now->ms - since > 1500u) return;
    const u32 ink = what >= TOO_LONG ? OP1F_COLOUR(255, 40, 16) : OP1F_COLOUR(214, 216, 200);
    const int wide = op1f_paint_text(0, 0, 0, WORDS[what], ink, 1);
    op1f_paint_text(now->canvas, 157 - (wide >> 1), 168, WORDS[what], ink, 1);
    if (what < LIFTED) {
        op1f_paint_box(now->canvas, 108, 162, 98, 1, OP1F_COLOUR(60, 70, 80));
        op1f_paint_box(now->canvas, 108, 162, (int)(((is & 0xffffffu) * 98u) >> 10), 1, ink);
    }
}
