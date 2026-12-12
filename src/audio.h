#ifndef AUDIO_H
#define AUDIO_H
#include "main.h"
#include "menu_main.h"
#include "buttons.h"

#include "board.h"
#include "pieces.h"


void load_audio(void);
void move_audio_play(const Move &move, bool ischeck, bool ended);

#endif