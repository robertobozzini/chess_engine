#include "game_main.h"
#include "board.h"
#include "menu_main.h"
#include "board_features.h"
#include "search.h"
#include "evaluation.h"
using namespace std;


float logoingscale = 0.3f;

void game_init(){
    corner.y=(ScreenHeight)/9;
	squaresize=corner.y;
	corner.y/=2;
	chessboardsize=squaresize*8;
	corner.x = (ScreenWidth - chessboardsize ) - corner.y;
	
    load_audio();
	load_pieces_textures();
	att_tables_init();
	zobrist_init();
	mtx_init();

    board_init();
}

bool game_event_handler(){
    if(IsKeyPressed(KEY_ESCAPE) || handle_features()){
        menu_section = 0;
        search_gen++;
        return true;
    }
    return false;
}

void game_drawer(){
	ClearBackground(BLACK);
	
	DrawTextureEx(
        logo,
        (Vector2){corner.y - (float)squaresize/4.0f,corner.y - (float)squaresize/4.0f},
        0,
        logoingscale,
        WHITE
    );

    board_draw();

}