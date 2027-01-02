/* tape operations, les clips : les cinq stubs de shift-lifting v29. Chacun remplace 8 octets qui commencent et finissent sur une limite
 * d'instruction (le v19 tombait au milieu de l'instruction de 8 octets 0x8f00a99c, d'où l'exception 33).
 */
.text
.align 2

/* 0x8f00b352, CALL.a string_clear dans le lift de toutes les pistes. P5 : la commande. */
.global op1f_sl_lift
.type op1f_sl_lift, STT_FUNC
op1f_sl_lift:
    [--SP] = RETS;
    [--SP] = R0;
    SP += -12;
    R0 = P5;
    CALL op1f_sl_capture;
    SP += 12;
    R0 = [SP++];
    RETS = [SP++];
    P1.H = 0x8c05;
    P1.L = 0x2744;
    JUMP (P1);
.size op1f_sl_lift, .-op1f_sl_lift

/* 0x8f00ad26 : l'appel du drop worker et le test de fin de boucle (DROP de plusieurs pistes). */
.global op1f_sl_drop_all
.type op1f_sl_drop_all, STT_FUNC
op1f_sl_drop_all:
    R1 = R2;
    P1.H = op1f_sl_slide;
    P1.L = op1f_sl_slide;
    R3 = 0;
    [P1] = R3;
    [--SP] = RETS;
    SP += -24;
    R3 = [SP + 40];
    [SP + 12] = R3;
    R3 = [SP + 44];
    [SP + 16] = R3;
    R3 = [SP + 48];
    [SP + 20] = R3;
    CALL op1f_sl_drop;
    SP += 24;
    RETS = [SP++];
    CC = P5 == P4;
    RTS;
.size op1f_sl_drop_all, .-op1f_sl_drop_all

/* 0x8f00abc6 : CALL drop worker; R0 = B[P5 + 0x40] (Z) (DROP d'une seule piste). */
.global op1f_sl_drop_one
.type op1f_sl_drop_one, STT_FUNC
op1f_sl_drop_one:
    P1.H = op1f_sl_slide;
    P1.L = op1f_sl_slide;
    R3 = B[P5 + 0x40] (Z);              /* pas 0 : la fin d'un slide */
    [P1] = R3;
    [--SP] = RETS;
    SP += -24;
    R3 = [SP + 40];
    [SP + 12] = R3;
    R3 = [SP + 44];
    [SP + 16] = R3;
    R3 = [SP + 48];
    [SP + 20] = R3;
    CALL op1f_sl_drop;
    SP += 24;
    RETS = [SP++];
    R0 = B[P5 + 0x40] (Z);
    RTS;
.size op1f_sl_drop_one, .-op1f_sl_drop_one

/* 0x8f02110e, CALL.a lecture du presse-papiers dans la copie d'un drop. R1 : position en octets. */
.global op1f_sl_read
.type op1f_sl_read, STT_FUNC
op1f_sl_read:
    P1.H = op1f_sl_offset;
    P1.L = op1f_sl_offset;
    R3 = [P1];
    R1 = R1 + R3;
    P1.H = 0x8d50;
    P1.L = 0x0688;
    JUMP (P1);
.size op1f_sl_read, .-op1f_sl_read

/* 0x8f020eb6, le même appel dans le mixage (SHIFT+DROP, et notre OVERDUB) : lit, puis fond les bords du son lu.
 * Le tampon est le quatrième argument, sur la pile. */
.global op1f_sl_read_mix
.type op1f_sl_read_mix, STT_FUNC
op1f_sl_read_mix:
    [--SP] = RETS;
    [--SP] = R1;
    [--SP] = R2;
    SP += -16;
    R3 = [SP + 40];
    [SP + 12] = R3;
    P1.H = op1f_sl_offset;
    P1.L = op1f_sl_offset;
    R3 = [P1];
    R1 = R1 + R3;
    P1.H = 0x8d50;
    P1.L = 0x0688;
    CALL (P1);
    R0 = [SP + 40];
    R1 = [SP + 20];
    R2 = [SP + 16];
    CALL op1f_sl_fade;
    SP += 16;
    R2 = [SP++];
    R1 = [SP++];
    RETS = [SP++];
    RTS;
.size op1f_sl_read_mix, .-op1f_sl_read_mix

/* 0x8f00bd5e, dans la boucle des éditions : le test qui écarte les codes de demande inconnus (12 et plus).
 * R0 : le code de la demande. R7 : la demande. P5 et R6 : la file. Un code du firmware continue à 0x8f00bd66, avec P1 = R0. */
.global op1f_mix_job
.type op1f_mix_job, STT_FUNC
op1f_mix_job:
    R1 = 0xc;
    CC = R0 < R1 (IU);
    IF !CC JUMP .Lother;
    R0 = R7;                             /* la demande : 1, elle sort de la file sans être faite (une question est posée) */
    CALL op1f_ask_drop;
    CC = R0 == 1;
    IF CC JUMP .Lleaves;
    P1 = R7;
    P1 = [P1];
    P2.H = 0x8f00;
    P2.L = 0xbd66;
    JUMP (P2);
.Lother:
    CALL op1f_mix_step;
    CC = R0 == 1;
    IF !CC JUMP .Lstays;
.Lleaves:
    R0 = R6;                             /* fini : la demande sort de la file, comme après celles du firmware */
    P1.H = 0x8f00;
    P1.L = 0x9794;
    CALL (P1);
.Lstays:
    P1.H = 0x8f00;
    P1.L = 0xbdd2;
    JUMP (P1);
.size op1f_mix_job, .-op1f_mix_job

/* 0x8c0c36ee, à la fin du chargement d'une cassette neuve ou copiée, les niveaux d'usine déjà posés. R7 : son document.
 * L'appel du firmware est refait par op1f_copied_levels ; puis le cadre est rendu, et la fonction finit chez elle. */
.global op1f_copied
.type op1f_copied, STT_FUNC
op1f_copied:
    R0 = R7;
    CALL op1f_copied_levels;
    P1.H = 0x8c0c;
    P1.L = 0x36f6;
    SP += 24;
    (R7:4, P5:5) = [SP++];
    JUMP (P1);
.size op1f_copied, .-op1f_copied
