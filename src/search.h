#ifndef SEARCH_H
#define SEARCH_H
#include "main.h"
#include "board.h"
#include "pieces.h"
#include<thread>
#include<atomic>

extern int max_depth;
extern int max_check_rep;
extern bool limited_check_rep;

extern std::atomic<int> search_gen;

extern std::atomic<bool> bot_ready;
extern Move bot_move;

struct TTEntry{ 
    uint64_t kx, data; //kx = key ^ data
    //data = valore, profondità, tipo e mossa
};
enum{ TT_EXACT, TT_LOWER, TT_UPPER };

extern constexpr int TT_BITS = 22;//(2^20 * 16) B * 4 = 16*4 MB = 64 MB
extern constexpr uint64_t TT_MASK = (1ULL<<TT_BITS)-1;//22 bit piu piccoli della chiave (da 0 a 121)

extern TTEntry tt[1ULL<<TT_BITS];

extern uint64_t zob_piece[2][6][64], zob_castle[16], zob_ep[8], zob_side;
void zobrist_init();
uint64_t zob_key(const Position&);

float try_moves(int depth, Position state, const Move &mv, std::vector<Position>& hist, float alpha, float beta, int id, int check_rep, bool evasion);

void eval_asyinc(Position& state);

void do_best_move(const Position& state,const Legality& leg, std::vector<Position>&hist, int id);
void bot_asyinc(const Position& state, const Legality &leg);


#endif