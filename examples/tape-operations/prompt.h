#pragma once
// prompt.cpp, vu de clips.cpp et de mixdown.cpp : la fenêtre OVERWRITE / OVERDUB d'un DROP posé sur des clips.
enum { NOT_ASKED = 0, OVERWRITE = 1, OVERDUB = 2 };
unsigned prompt_choice();                                   // le choix pour le drop en cours
int prompt_input(const Op1fInput* e);
void prompt_frame(const Op1fFrame* now);
// clips.cpp : le son du presse-papiers pris sur src, posé en [pos, end) de dst, recouvre-t-il un clip ? whole : toute la zone.
bool sl_covers(unsigned src, unsigned dst, int pos, int end, bool whole);
