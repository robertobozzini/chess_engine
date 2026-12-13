#ifndef BOARD_FEATURES_H
#define BOARD_FEATURES_H

#include "main.h"
#include <cstdint>
#include <set>
#include "buttons.h"

extern uint8_t held_piece;
extern int held_piece_sq;
extern std::set<std::pair<Vector2,Vector2>>arrows;

extern uint64_t red_squares;

extern bool firstmove;
bool is_bot_turn(void);
void handle_mouse(void);
void handle_features(Vector2 board_pos, int sq);
bool handle_game(void);
void draw_features(void);
#endif // BOARD_FEATURES_H