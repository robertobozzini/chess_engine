#ifndef CHESSBOARD_H
#define CHESSBOARD_H

#include "main.h"
#include <cstdint>
#include <cstring>
#include <unistd.h>


enum Square : int { 
A1, A2, A3, A4, A5, A6, A7, A8, 
B1, B2, B3, B4, B5, B6, B7, B8, 
C1, C2, C3, C4, C5, C6, C7, C8, 
D1, D2, D3, D4, D5, D6, D7, D8, 
E1, E2, E3, E4, E5, E6, E7, E8, 
F1, F2, F3, F4, F5, F6, F7, F8, 
G1, G2, G3, G4, G5, G6, G7, G8, 
H1, H2, H3, H4, H5, H6, H7, H8,
	NO_SQ };

struct Move { 
    int from, to; 
    uint8_t piece, captured, promo, flag; 
}; // captured/promo = EMPTY se assenti

enum MoveFlag : uint8_t { NORMAL, DOUBLE_PUSH, EN_PASSANT, CASTLE, CAPTURE, NO_MOVE };
enum CastleRight : uint8_t { WK = 1, WQ = 2, BK = 4, BQ = 8 };

struct Position {
    uint64_t pieces[2][6];   //[color][type] -> in un solo numero mi salvo tutte le posizioni in cui un pezzo di un colore si trova: se il bit è 1 se ne trova 1
    uint64_t occ[2]; //occupied: fai gli or tra i 6 pezzi di un colore
    uint64_t all; //or di occ[0] e occ[1]
    uint8_t  type_on[64]; 
    bool w_to_move; //white to move?
    uint8_t castling; 
    //int8_t enpas_sq; //casa di en passant: -1 se nessuna
    //uint8_t halfmove; 
	Move lastmove;
	int end_game; //0 = no end game, 1 = tie, 2 = checkmate

	uint64_t key; //zobrist hash della posizione
};

extern uint64_t zob_piece[2][6][64], zob_castle[16], zob_ep[8], zob_side;
void zobrist_init();
uint64_t zob_key(const Position&);

extern bool choosing;
extern Position startingp;
extern Position currentp;
extern Position emptyp;

extern Move emptymv;

extern std::vector<Position>record;

extern Vector2 corner;
extern int squaresize, chessboardsize;
extern Move mv;

//BIT OPERATIONS ON BOARD
inline int lsb(uint64_t bb) { 
	if(bb == 0)
		return NO_SQ;//thecnically its -1 but i cant
	return __builtin_ctzll(bb); 
}//HAVE TO CHECK ITS NOT 64 when i use it: almost impossible but who knows -> possible if no pieces of a type
inline int msb(uint64_t bb) { 
	if(bb == 0)
		return NO_SQ;//this time its correct
	return 63 - __builtin_clzll(bb); //63 - leading 0s
}
inline int pop_lsb(uint64_t& bb) { 
	int s = lsb(bb); 
	bb &= bb - 1; 
	return s; //remind to check if 64
} 

inline bool is_occ(uint64_t bb, int sq){ 
	return bb >> sq & 1; 
}//checks if square number sq is occupied in board bb
inline void set_bit(uint64_t& bb, int sq){
	bb |= 1ULL << sq; 
}
inline void clear_bit(uint64_t& bb, int sq) { 
	bb &= ~(1ULL << sq); 
}

void clear_board_piece(Position& board, bool color, int sq, int piece);
void set_board_piece(Position& board, bool color, int sq, int piece);

bool on_board(Vector2 pos);
bool in_board(Vector2 coord);
int invert_onb(int sq);
Vector2 invert_coord(Vector2 coord);

int coord_to_sq(Vector2 coord);
Vector2 sq_to_coord(int sq);

Vector2 chessboard_pos(Vector2 abs_pos);



void board_reset(void);
void board_init(void);

Move build_move(const Position &s, int from, int to);
void apply_move(Position &p, const Move &m);

void change_turn(const Move &m);
// void change_turn_bot(Position& state, Legality &L, const Move &new_move, const std::vector<Move>&moves);
void board_draw(void);

#endif // CHESSBOARD_H