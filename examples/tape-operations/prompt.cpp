// tape operations (OP-1 Field, OS 1.7.3) : DROP ou SHIFT+DROP par-dessus des clips, sur la bande.
//
// La touche fait sa demande comme à l'origine. Quand la boucle des éditions la prend (0x8f00bd5e, op1f_mix_job), elle est
// retirée de la file si ce qu'elle pose recouvre un clip, et une fenêtre demande : T1 OVERWRITE, T2 OVERDUB. La réponse
// refait la même demande, par la fonction du firmware, à la position de l'appui. Rien n'attend dans la file entre-temps :
// la bande tourne, et rien n'est écrit sans réponse. Sur une place vide, le drop se fait tout de suite, sans question.
//
// T3, T4, LIFT, DROP et SPLIT ferment la fenêtre sans rien poser, et c'est tout ce qu'ils font. Quitter l'écran de bande, REC,
// ou toute autre édition (un slide) la ferment aussi. Lecture, boucle, notes et encodeurs restent libres.
//
// Un drop demandé par un autre pack, sans la touche, n'est jamais retenu : il se fait comme à l'origine.

#include "build_r6e_card.h"
#include "prompt.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned char u8;

#define W(a)          (*(volatile u32*)(a##u))
#define TRANSPORT     W(0x11905a04)                            // 0 arrêt, 1 enregistrement, 2 lecture
#define EDITS_BUSY    ((i32 (*)(void))0x8f00bfbcu)
#define DROP_ONE      ((i32 (*)(u32, i32, u32, u32, u32))0x8f00c254u)   // piste, position, fin d'un slide, mixé, tête laissée là
#define DROP_ALL      ((void (*)(i32))0x8f00c370u)
#define DROP_SNAP     ((i32 (*)(u32, i32, i32))0x8f00aa7cu)    // la position que prendra un drop simple, près d'un temps
#define DROP_WORKER   ((void (*)(const void*, u32, u32, i32, i32, i32))0x8f00a870u)
#define BEFORE_EDIT   ((void (*)(void))0x8c0c3414u)            // ce que fait la touche DROP, bande arrêtée, avant sa demande
#define SNAPSHOT      ((void (*)(i32, i32))0x8fc23128u)        // l'undo
#define LIGHT         ((void (*)(i32, i32, i32, i32))0x8fc809fcu)
#define LIGHT_OFF     ((void (*)(void))0x8fc809ccu)
#define MOVE_HEAD     ((void (*)(i32))0x8f01ff94u)
#define SCREEN_DRAW   ((void (*)(void*))0x8fc25778u)
#define CLIP_FIRST    W(0x84bdd948)                            // la liste des pistes prises : début, fin
#define CLIP_LAST     W(0x84bdd94c)
#define CLIP_LENGTH   ((i32)W(0x84bdd9e4))
#define CLIP_CONTENT  W(0x84bdd9e8)

enum { TAPE_MODE = 2, LAST_FRAME = 0x00f23fa0, STOCK_TRACKS = 4 };
enum { ONE = 0, ALL = 1, MIX = 2 };                            // les codes de la file
enum { T1 = 6, T2 = 7, T3 = 8, SPLIT = 12, DROP_KEY = 11, REC = 33, COM = 44 };
enum { CLOSED = 0, ASKING = 1, ANSWERED = 2 };

extern "C" const Op1fCard op1f_card_tape_operations OP1F_NAMED("op1f_card_tape_operations");
extern "C" void sl_drop(const void* record, u32 src, u32 dst, i32 pos, i32 end, i32 mix) asm("op1f_sl_drop");

static volatile u32 shown, answered_at;                        // la fenêtre ; pour l'écran
static volatile u32 answer;                                    // la réponse, jusqu'à ce que la demande refaite soit prise
static u32 chosen;                                             // le choix pour le drop en cours
static u32 pressed;                                            // la touche DROP vient d'être pressée sur l'écran de bande
static u32 tape_screen;
static struct { u32 code, track, stay; i32 pos; } held;        // la demande retenue

unsigned prompt_choice() { return chosen; }

static void close() { if (shown == (u32)ASKING) { shown = CLOSED; LIGHT_OFF(); } }

// « 8 tracks » pose lui-même une section qui touche les pistes 5 à 8, sans passer par nos places : pour OVERDUB, la même suite,
// piste par piste avec notre drop.
static void all_over(const i32* command) {
    const i32 *first = (const i32*)command[2], *last = (const i32*)command[3];
    const i32 pos = command[5], end = pos + CLIP_LENGTH;
    static const i32 plain[7] = { 0, -1, -1, -1, -1, 0, 0 };
    i32 blocks = 0;
    for (const i32* t = first; t != last; ++t) blocks += ((end - 1) >> 14) - (pos >> 14) + 1;
    SNAPSHOT(blocks, -1);
    for (const i32* t = first; t != last; ++t)
        sl_drop(*t < (i32)STOCK_TRACKS ? (const void*)(0x84bdd974u + 28u * (u32)*t) : (const void*)plain, (u32)*t, (u32)*t, pos, end, 0);
    LIGHT_OFF();
    if (!TRANSPORT) MOVE_HEAD(end);
}

// Du stub à 0x8f00bd5e, pour chaque demande du firmware. 1 : elle sort de la file sans être faite.
extern "C" u32 ask_drop(const i32* command) asm("op1f_ask_drop");
u32 ask_drop(const i32* command) {
    const u32 code = (u32)command[0], given = answer, key = pressed;
    answer = NOT_ASKED;
    chosen = NOT_ASKED;
    close();
    if (code > (u32)MIX) return 0;
    pressed = 0;
    const i32 *first = (const i32*)command[2], *last = (const i32*)command[3], *from = (const i32*)CLIP_FIRST;
    if (first == last || from == (const i32*)CLIP_LAST || !CLIP_CONTENT) return 0;
    if (given) {
        chosen = given;
        if (code != (u32)ALL || given != (u32)OVERDUB) return 0;
        bool beyond = false;
        for (const i32* t = first; t != last; ++t) beyond = beyond || *t >= (i32)STOCK_TRACKS;
        if (!beyond) return 0;
        all_over(command);
        return 1;
    }
    if (!key || (code != (u32)ALL && ((const u8*)command)[0x40])) return 0;   // pas la touche, ou la fin d'un slide (mot absent d'ALL)
    const i32 length = CLIP_LENGTH;
    i32 pos = command[5];
    if (code != (u32)ALL) pos = DROP_SNAP((u32)*first, pos, length);
    if (length <= 0 || pos < 0 || pos + length > (i32)LAST_FRAME) return 0;            // le firmware le refusera
    bool covers = false;
    if (code == (u32)ALL) { for (const i32* t = first; t != last; ++t) covers = covers || sl_covers((u32)*t, (u32)*t, pos, pos + length, false); }
    else covers = sl_covers((u32)*from, (u32)*first, pos, pos + length, code == (u32)MIX);
    if (!covers) return 0;
    held.code = code;
    held.track = (u32)*first;
    held.stay = ((const u8*)command)[0x42];
    held.pos = command[5];
    if (code == (u32)ALL) LIGHT(-1, pos, pos + length, 1); else LIGHT(*first, pos, pos + length, 0);
    shown = ASKING;
    return 1;
}

// Le thread des touches, avant la bande : le même que la boucle des éditions.
int prompt_input(const Op1fInput* e) {
    if (e->what != (unsigned)OP1F_DOWN && e->what != (unsigned)OP1F_DOWN_SHIFT) return 0;
    const u32 key = e->key;
    if (shown != (u32)ASKING) {
        pressed = key == (u32)DROP_KEY && e->mode == (unsigned)TAPE_MODE;
        if (pressed) tape_screen = e->screen;
        return 0;
    }
    if (key == (u32)T1 || key == (u32)T2) {
        if (EDITS_BUSY()) return 1;
        if (TRANSPORT == 1u) { close(); return 1; }
        LIGHT_OFF();
        if (!TRANSPORT) BEFORE_EDIT();
        answer = key == (u32)T1 ? OVERWRITE : OVERDUB;
        answered_at = 0;
        shown = (u32)ANSWERED + (key == (u32)T2);
        if (held.code == (u32)ALL) DROP_ALL(held.pos); else DROP_ONE(held.track, held.pos, 0, held.code == (u32)MIX, held.stay);
        if (!EDITS_BUSY()) answer = NOT_ASKED;                 // refusée par le firmware
        return 1;
    }
    if (key >= (u32)T3 && key <= (u32)SPLIT) { close(); return 1; }
    if (key <= 5u || key == (u32)REC || key == (u32)COM) close();
    return 0;
}

void prompt_frame(const Op1fFrame* now) {
    static void* picture;
    static u32 tried;
    u32 is = shown;
    if (!is) return;
    if (now->mode != (unsigned)TAPE_MODE || now->screen != tape_screen) { if (is == (u32)ASKING) close(); else shown = CLOSED; return; }
    if (is != (u32)ASKING) {                                   // la touche choisie, un instant
        if (!answered_at) answered_at = now->ms | 1u;
        else if (now->ms - answered_at > 200u) { shown = CLOSED; return; }
    }
    if (!picture && tried < 4u) {
        ++tried;
        picture = op1f_picture(&op1f_card_tape_operations, "tape_ops_ask.svg");
        if (picture) {
            op1f_text_set(picture, "ta_title", "drop on clips?", 0, OP1F_CENTRE);
            op1f_text_set(picture, "ta_word1", "overwrite", 0, OP1F_CENTRE);
            op1f_text_set(picture, "ta_word2", "overdub", 0, OP1F_CENTRE);
        }
    }
    if (!picture || !now->canvas) return;
    op1f_show(op1f_node(picture, "ta_on1"), is == (u32)ANSWERED);
    op1f_show(op1f_node(picture, "ta_on2"), is == (u32)ANSWERED + 1u);
    void* as_screen[2] = { 0, picture };
    SCREEN_DRAW(as_screen);
}
