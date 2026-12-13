#include "audio.h"


static Sound s_move, s_capt, s_cast, s_check, s_end;

void load_audio(void){
    s_move = LoadSound("Assets/sounds/move.wav");
    s_capt = LoadSound("Assets/sounds/capture.wav");
    s_cast = LoadSound("Assets/sounds/castle.wav");
    s_check = LoadSound("Assets/sounds/check.wav");
    s_end = LoadSound("Assets/sounds/end.wav");
}

void move_audio_play(const Move &move, bool ischeck, bool ended){

    if(ended)
        PlaySound(s_end);
    else if(ischeck)
        PlaySound(s_check);
    else if(move.flag==CAPTURE || move.flag==EN_PASSANT)
        PlaySound(s_capt);
    else if(move.flag==CASTLE)
        PlaySound(s_cast);
    else 
        PlaySound(s_move);

}