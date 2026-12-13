#include "buttons_specifics.h"
#include "board.h"
#include "pieces.h"
#include "menu_main.h"
#include "evaluation.h"
#include "buttons.h"
#include "search.h"
#include "board_features.h"

using namespace std;

//deve avere accesso alle impostazioni
void start_button(void){
    //inizializza i bottoni specifici
    //Va alla sezione 2 : impostazioni
    start_button_obj.state = 0;
    menu_section = 1;
    return;
}

void play_button(void){ //=0
    //inizializza i bottoni specifici
    menu_buttons[PLAY].state = 0;
    change_section = true;
    //va al game
    return;
}

void turn_button(void){ //=1
    //inizializza i bottoni specifici
    settings[TURN] = !settings[TURN];
    if(!settings[TURN])
        menu_buttons[TURN].text = "Playing as Black";
    else
        menu_buttons[TURN].text = "Playing as White";
    return;
}

void bot_button(void){ //=2
    //inizializza i bottoni specifici
    settings[BOT] = !settings[BOT];
    if(!settings[BOT])
        menu_buttons[BOT].text = "Playing with a friend";
    else
        menu_buttons[BOT].text = "Playing with a bot";
    return;
}

void eval_button(void){ //=3
    //inizializza i bottoni specifici
    settings[EVAL] = !settings[EVAL];
    if(!settings[EVAL])
        menu_buttons[EVAL].text = "Evaluation bar not active";
    else
        menu_buttons[EVAL].text = "Evaluation bar active";
    return;
}

void audio_button(void){ //=4
    //inizializza i bottoni specifici
    settings[AUDIO] = !settings[AUDIO];
    if(!settings[AUDIO])
        menu_buttons[AUDIO].text = "Audio not active";
    else
        menu_buttons[AUDIO].text = "Audio active";
    return;
}

void take_back_move(void){
	//gestisco anche legality
	take_back_button.state = 0;
    search_gen++;
    choosing=0;
    held_piece = EMPTY;
    held_piece_sq = NO_SQ;
    arrows.clear();
    red_squares = 0ULL;
    eval_val = 0.0f;
	target_eval_val = 0.0f;

    //se stai giocando con bot: se è il tuo turno torni indietro di 2 mosse, 
    //se è ancora il turno del bot allora lo fai di 1
    //bool bot_turn=is_bot_turn();

	int rep = (!is_bot_turn() && settings[BOT])?2:1;

    //se è finita, stettings[BOT] || settings[ONLYBOT] e bot_turn
    if(currentp.end_game!=NO_ENDG)
        rep=2;
    //a fine game resta il turno di chi non ha fatto la mossa: se è checkmate o stalemate è di chi l'ha subita
	for(int i=0;i<rep && record.size()>1;i++){
		record.pop_back();
	}

    currentp = record[record.size()-1];
    current_legality = legality(currentp);


	if(is_bot_turn()){
		bot_asyinc(currentp, current_legality);
	}
	else if(settings[EVAL]){
		eval_asyinc(currentp);
	}
}

void rematch(void){

	turn_button();
	menu_buttons[TURN].state = !menu_buttons[TURN].state;

	board_reset();
}

void onlybot_button(void){
    settings[ONLYBOT] = !settings[ONLYBOT];

    if(!settings[ONLYBOT])
        menu_buttons[ONLYBOT].text = "Normal mode";
    else
        menu_buttons[ONLYBOT].text = "Only bot mode";

    return;
}