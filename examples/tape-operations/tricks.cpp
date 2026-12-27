// tape operations (OP-1 Field, OS 1.7.3) : les tape tricks, touches 4 (break), 5 (reverse) et 6 (chop).
//
// À l'origine, break tient une position « dans le temps » (0x11905a48) : elle part de la tête à l'appui, le pilote
// audio l'avance à chaque bloc (0x8f020208, avec le retour de boucle), et la lecture y saute au relâchement.
// Reverse et chop n'en ont pas : la lecture repart de là où ils ont laissé la tête.
//
//   STOCK    ce qui précède, sans rien changer.
//   IN TIME  reverse et chop reprennent aussi dans le temps. Une position à nous, avancée par la même fonction du
//            firmware, au sens de lecture d'avant l'appui. Plusieurs touches tenues : le saut a lieu à la dernière.
//   FREE     break reprend là où est la tête au relâchement : après son inertie, ou là où l'encodeur bleu l'a menée.
//
// Seulement pendant la lecture : à l'arrêt et à l'enregistrement, tout reste d'origine. STOP ou une prise pendant
// l'appui annulent la reprise dans le temps. Les flèches (avance et retour rapides) ne l'annulent pas : la position
// continue à la vitesse de lecture, et la reprise attend que touches et flèches soient toutes relâchées. La
// lecture repart alors à sa place et à sa vitesse, sans l'élan qu'une flèche a pu laisser.
//
// Le thread des touches écrit l'appui, le pilote audio (qui l'interrompt) la position.

#include "build_r6e_card.h"

typedef int i32;
typedef unsigned int u32;
typedef unsigned char u8;

#define TRANSPORT    (*(volatile i32*)0x11905a04u)   // 0 arrêt, 1 enregistrement, 2 lecture, 3 avance rapide
#define TRAVEL       ((volatile i32*)0x11905a10u)          // deux mots : le chemin parcouru, la vitesse sans signe
#define HEAD         (*(const volatile i32*)0x11905a18u)   // 1/64 de frame
#define MOVE_ASKED   (*(const volatile i32*)0x848ce51cu)   // frame où aller, -1 : aucun
#define CHOPPING     (*(volatile u8*)0x11905a2du)          // tombe à 0 à la fin du segment après le relâchement
#define BREAK_TIME   (*(volatile i32*)0x11905a48u)         // la position dans le temps de break
#define TARGET_SPEED (*(volatile i32*)0x11905a58u)         // signée
#define PLAY_REVERSE (*(const volatile u8*)0x849a8b65u)    // lecture lancée par SHIFT+PLAY
#define LOOP_ENGAGED (*(volatile u8*)0x11905a4eu)
#define LOOP_IN      (*(const volatile i32*)0x84c62220u)   // frames
#define LOOP_OUT     (*(const volatile i32*)0x84c62224u)
#define LOOP_SET     (*(const volatile u8*)0x11905a4du)
#define AT_ONCE      (*(volatile u8*)0x11905a4cu)          // 1 : prendre la vitesse visée sans inertie
#define TAPE_SPEED   (*(const volatile short*)0x84c62228u) // demi-tons, 1/1024
#define PLAY_STATE   (*(const volatile i32*)0x848ce528u)   // 8 : lecture, même pendant une avance rapide

typedef void (*TimeFn)(i32* speed, i32* ramp, i32 target, u32 standing);
typedef i32 (*SpeedFn)();
typedef i32 (*SpeedTableFn)(i32 semitones);
typedef void (*SetPositionFn)(i32 frame);
#define STOCK_KEEP_TIME    ((TimeFn)0x8f020208u)
#define STOCK_SPEED        ((SpeedFn)0x8f01fc50u)     // la vitesse visée, horloge externe comprise
#define STOCK_SPEED_TABLE  ((SpeedTableFn)0x8f01fb3cu)
#define STOCK_SET_POSITION ((SetPositionFn)0x8f01ff94u)

enum { BREAK = 1, REVERSE = 2, CHOP = 4 };
enum { STOCK = 0, IN_TIME = 1, FREE = 2 };
enum { TAPE_TRICKS = 2, PLAYING = 2, WINDING = 3, STATE_PLAY = 8, WIND_SPEED = 0x40000000 };

extern "C" const Op1fCard op1f_card_tape_operations OP1F_NAMED("op1f_card_tape_operations");

static volatile u32 held;                     // les touches tenues
static volatile i32 in_time;         // 1 : `position` avance avec le temps
static volatile i32 position;        // 1/64 de frame, un bloc en avance : le saut attend un bloc, le temps d'un fondu
static volatile i32 ahead;           // 0 : ce bloc d'avance reste à prendre
static volatile i32 loop;            // la boucle retient `position`, où que soit la tête
static bool from_head;               // break, enfoncé en FREE, reprendra à la tête

extern "C" void tricks_block(i32 speed) asm("op1f_tricks_block");
extern "C" void tricks_down(u32 trick) asm("op1f_tricks_down");
extern "C" void tricks_up(u32 trick) asm("op1f_tricks_up");
extern "C" i32 tricks_break_up() asm("op1f_tricks_break_up");

static i32 size_of(i32 speed) { return speed < 0 ? -speed : speed; }

// La vitesse qu'aurait la lecture, sans son sens.
static i32 playing_speed(i32 speed) {
    if (TRANSPORT == WINDING) {
        const i32 target = TARGET_SPEED;
        TRANSPORT = PLAYING;
        TARGET_SPEED = STOCK_SPEED_TABLE(TAPE_SPEED >> 10);
        speed = STOCK_SPEED();
        TARGET_SPEED = target;
        TRANSPORT = WINDING;
    }
    return size_of(speed);
}

// La fonction de break ne fait revenir la boucle qu'au bloc suivant : sauter hors de la boucle la ferait quitter.
static i32 resume_at(i32 at, i32 looping) {
    if (looping) {
        const i32 frame = (i32)((u32)at >> 6);
        if (frame >= LOOP_OUT && !PLAY_REVERSE) return LOOP_IN << 6;
        if (frame <= LOOP_IN && PLAY_REVERSE) return LOOP_OUT << 6;
    }
    return at;
}

static void resume() {
    CHOPPING = 0;                    // sans attendre la fin du segment
    STOCK_SET_POSITION((i32)((u32)resume_at(position, loop) >> 6));
    AT_ONCE = 1;                     // une flèche a pu laisser de l'élan
    in_time = 0;
}

// Une fois par bloc, avant que le firmware ne lise la bande.
void tricks_block(i32 speed) {
    if (!in_time) return;
    if (TRANSPORT != PLAYING && TRANSPORT != WINDING) {
        in_time = 0;
        return;
    }
    // Tout est relâché. La vitesse d'une flèche est remplacée juste après l'état du transport : l'attendre.
    if (!held && TRANSPORT == PLAYING && size_of(TARGET_SPEED) != WIND_SPEED) {
        resume();
        return;
    }
    speed = playing_speed(speed);
    if (PLAY_REVERSE) speed = -speed;
    if (!LOOP_SET) {
        loop = 0;
    } else if (!loop) {              // la règle du firmware : elle prend quand la position est dedans
        const i32 frame = (i32)((u32)position >> 6);
        loop = LOOP_IN < frame && frame < LOOP_OUT;
    }
    // La fonction de break travaille sur ses propres mots : on lui prête les nôtres le temps de l'appel.
    const i32 of_break = BREAK_TIME, target = TARGET_SPEED, travel = TRAVEL[0], size = TRAVEL[1];
    const u8 engaged = LOOP_ENGAGED;
    i32 unused[2];
    BREAK_TIME = position;
    TARGET_SPEED = speed;            // son signe choisit le bord où la boucle reprend
    LOOP_ENGAGED = (u8)loop;
    if (!ahead) STOCK_KEEP_TIME(&unused[0], &unused[1], speed, 0);
    ahead = 1;
    STOCK_KEEP_TIME(&unused[0], &unused[1], speed, 0);
    position = BREAK_TIME;
    LOOP_ENGAGED = engaged;
    BREAK_TIME = of_break;
    TARGET_SPEED = target;
    TRAVEL[0] = travel;
    TRAVEL[1] = size;
}

void tricks_down(u32 trick) {
    if (held & trick) {              // un relâchement manqué
        held = 0;
        in_time = 0;
    }
    const i32 mode = op1f_option(&op1f_card_tape_operations, TAPE_TRICKS);
    const bool winding = TRANSPORT == WINDING && PLAY_STATE == STATE_PLAY;
    const bool first = !held;
    held |= trick;                   // d'abord : le pilote audio ne conclut plus
    // `in_time` sans touche tenue : une flèche l'est encore, le temps continue.
    if (first && !in_time && mode == IN_TIME && (TRANSPORT == PLAYING || winding)) {
        position = HEAD;
        loop = LOOP_ENGAGED;
        ahead = 0;
        in_time = 1;
    }
    if (trick == BREAK) from_head = mode == FREE && TRANSPORT == PLAYING;
}

// Reverse ou chop relâché, le firmware ayant fini son propre travail : tricks_block reprend au bloc suivant.
void tricks_up(u32 trick) {
    held &= ~trick;
}

// Break relâché : la position où le firmware va sauter.
i32 tricks_break_up() {
    i32 at = BREAK_TIME;
    if (from_head) {
        // Un déplacement demandé par l'encodeur attend le bloc suivant.
        at = MOVE_ASKED >= 0 ? MOVE_ASKED << 6 : resume_at(HEAD, LOOP_ENGAGED);
    } else if (in_time && held == BREAK) {
        if (TRANSPORT == PLAYING) {
            CHOPPING = 0;
            at = resume_at(position, loop);
            in_time = 0;
        } else {
            at = HEAD;               // une flèche est encore tenue : tricks_block reprendra
        }
    }
    from_head = false;
    held &= ~(u32)BREAK;
    return at;
}
