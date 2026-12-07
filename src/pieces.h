#ifndef PIECES_H
#define PIECES_H
#include "main.h"
#include "board.h"

enum Piece : uint8_t { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, EMPTY};
extern Texture2D texall[2][6];
extern float piece_value[7];
extern float scalepiece;



enum Dir: uint8_t {E, W, N, S, NE, NW, SE, SW}; //e = east, w = west, n = north, s = south, ne = north-east, ...
extern int direction[8];//quanto devi aggiungere ad un quadrato per spostarlo in quella direzione

extern uint64_t pawn_att[2][64], knight_att[64], king_att[64], ray[8][64]; //attack tables

void att_tables_init(void);

extern uint64_t between[64][64], line[64][64];

uint64_t bishop_attacks(const uint64_t &occ, int sq);
uint64_t rook_attacks(const uint64_t& occ, int sq);

uint64_t attackers(const Position &state, int sq, bool by, uint64_t occ);

struct Legality { 
    int ksq; 
    uint64_t checkers, pinned, check_mask; 
};

extern Legality current_legality;
Legality legality(const Position &state);

uint64_t find_moves(const Position &state, const Legality &L, uint8_t piece, int sq);

void load_pieces_textures(void);
void draw_piece(bool turn, uint8_t piece, Vector2 pos);
void pieces_draw(bool turn);
#endif