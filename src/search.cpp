#include "evaluation.h"
#include "board.h"
#include "pieces.h"
#include "menu_main.h"
#include "search.h"
#include <chrono>
#include<string.h>
#include <random>

int max_depth; //max search depth (half turns) -> mettere even cosi piuttosto di blunderare non fa
int max_check_rep;//max repetition of checks in try moves
bool limited_check_rep=0;

constexpr bool measure_dt=0;//measure time for moves in bot

std::atomic<int>search_gen{0};
std::atomic<bool> bot_ready;
Move bot_move;
const int max_npieces=32;

std::chrono::steady_clock::time_point t0;

constexpr float INF = 1.0e8 + 7;
constexpr float MATE = 1.0e6 + 7;

long long nmoves = 0;//counter for nodes visited
long long maxnmoves=1364599;//best performance nodes/s i measured in my games until now

constexpr int TT_BITS = 22;//(2^20 * 16) B * 4 = 16*4 MB = 64 MB
constexpr uint64_t TT_MASK = (1ULL<<TT_BITS)-1;//22 bit piu piccoli della chiave (da 0 a 121)

TTEntry tt[1ULL<<TT_BITS];//TRANSITION TABLE

uint64_t zob_piece[2][6][64], zob_castle[16], zob_ep[8], zob_side;

void zobrist_init(){
	std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);//fixed seed.

	for(auto &c: zob_piece) 
		for(auto &p: c) 
			for(auto &sq: p) 
				sq = rng();//per ogni pezzo di un certo colore in una certa casa c'è una chiave corrispondente
	
	for(int i=1;i<16;i++) //key for all castle possibilities: WK = 1, WQ = 2, BK = 4, BQ = 8 
		zob_castle[i] = rng();//zob_castle[0] =0 (no xor)
	
	for(auto &e: zob_ep) 
		e = rng();//en passant: one for each coloumn

	zob_side = rng();//side to move (key to xor for blacks turn, whites turn is 0: no xor)
}
uint64_t zob_key(const Position& p){//ricalcolo da zero: setup e controlli
	uint64_t key = 0;
	for(int c=0;c<2;c++){
		for(int t=PAWN;t<=KING;t++){ 
			uint64_t bb = p.pieces[c][t]; 
			while(bb) 
				key ^= zob_piece[c][t][pop_lsb(bb)]; 
		}
	}
	if(!p.w_to_move) 
		key ^= zob_side;

	key ^= zob_castle[p.castling];
	
	if(p.lastmove.flag == DOUBLE_PUSH) 
		key ^= zob_ep[p.lastmove.to % 8];
	
	return key;
}


static float to_tt(float s, int d){ 
	return s > MATE/2 ? s + d : s < -MATE/2 ? s - d : s; 
}//matto: distanza dal nodo
static float from_tt(float s, int d){ 
	return s > MATE/2 ? s - d : s < -MATE/2 ? s + d : s; 
}

void sort_moves(std::vector<Move>& moves, bool white, bool order_quiets){
	//per l'alpha beta: prima i tattici (catture, promozioni, arrocco) ordinati, poi i tranquilli per guadagno posizionale
	auto tactical = [](const Move& m){ 
		return m.captured != EMPTY || m.promo != EMPTY || m.flag == CASTLE; 
	};

	auto mid = std::partition(moves.begin(), moves.end(), tactical);

	auto move_score = [](const Move& mv){
		float s = 0.0f;

		if(mv.captured != EMPTY) s += 100.0f + 10.0f*piece_value[mv.captured] - piece_value[mv.piece]; // vittima grossa, attaccante piccolo
		if(mv.promo != EMPTY) s += 80.0f + piece_value[mv.promo];
		if(mv.flag == CASTLE) s += 50.0f;
		return s;
	};

	std::sort(moves.begin(), mid, [&](const Move& a, const Move& b){ 
		return move_score(a) > move_score(b); 
	});
	if(order_quiets) //miglioramento in posizione
		std::sort(mid, moves.end(), [white](const Move& a, const Move& b){ 
		return move_pst_gain(a, white) > move_pst_gain(b, white); });
	
}

float try_moves(int depth, Position state, const Move &mv, std::vector<Position>& hist, float alpha, float beta, int id, int check_rep=0, bool evasion = false){
	bool only_captures = depth>=max_depth;

	//bool toskip = mv.flag!=CAPTURE && mv.flag != NO_MOVE;
	
	if(id!=search_gen)
		return 0.0f;

	if(measure_dt)
		nmoves++;

	if(mv.flag != NO_MOVE)
		apply_move(state, mv);

	bool ischeck=0;

	if(only_captures)
		ischeck = (bool)attackers(state, lsb(state.pieces[state.w_to_move][KING]), !state.w_to_move, state.all);//bitboard degli attaccanti
	
	//toskip = toskip && !ischeck && !evasion;//se non è nessuna delle tre (scacco, no move o capture) allora skippa
	if(depth >= 63) 
		return evaluate_pos(state);

	//if((only_captures && toskip)|| depth>=63)
	//	return evaluate_pos(state);
	

	Legality hypot_legality = legality(state);//hypotethical

	static thread_local std::vector<Move> pool[64];//un vettore per profondita': evita malloc/realloc a ogni nodo
	std::vector<Move>& moves = pool[depth];

	moves.clear();
	gen_moves(state, hypot_legality, moves);

	hist.push_back(state);//if all is ok i push back for checking stuff

	state.end_game = check_endgame(hypot_legality, moves, hist);
	

	float ris=(state.w_to_move)? -INF: INF;//worst case
	
	if(state.end_game != NO_ENDG){
		hist.pop_back();
		return (state.end_game == TIE)?0.0f:(state.w_to_move)? -(MATE-depth) : (MATE-depth);//checkmate = worst case
	}

	const int rem = max_depth - depth;
	const float a0 = alpha, b0 = beta;
	Move ttm = emptymv; 
	bool has_ttm = false;

	if(!only_captures){
		const TTEntry& entry = tt[state.key & TT_MASK];
		uint64_t data = entry.data;
		if((entry.kx^data)==state.key){//for safety
			has_ttm = true;
			//recreate the move from the data

			uint32_t sb = (uint32_t)data; 
			float saved_v; //32 bit float: bits from 0 to 31 is for the ris
			memcpy(&saved_v, &sb, 4);//4 bytes: 32 bits
			saved_v = from_tt(saved_v, depth);

			int entry_rem = (data>>32)&255;//remaining (depth for which the entry is saved): bits from 32 to 39
			int entry_flag = (data>>40)&3;//flag of the entry (EXACT ecc): bits 40 - 41

			ttm.from = (data>>42)&63;//bits 42 - 47
			ttm.to = (data>>48)&63;//48 - 53
			ttm.promo = (data>>54)&15;//54 - 57
			
			if(entry_rem >= rem && (entry_flag == TT_EXACT || 
					(entry_flag == TT_LOWER && saved_v >= beta) || 
					(entry_flag == TT_UPPER && saved_v <= alpha))){
				hist.pop_back();
				return saved_v;
			}
		}
	}


	sort_moves(moves, state.w_to_move, !only_captures);
	bool checked = 0;
	Move bestm = emptymv; 

	if(has_ttm){//provo per prima la mossa migliore trovata in passato
		auto it = std::find_if(moves.begin(), moves.end(), [&](const Move& m){ 
			return m.from==ttm.from && m.to==ttm.to && m.promo==ttm.promo; 
		});
		if(it != moves.end()) 
			std::rotate(moves.begin(), it, it+1);//fa scalare tutto in modulo praticamente: it va a inizio e basta
	}

	if(only_captures && !hypot_legality.checkers){ //quiescenza (rinuncio a catture)
		ris = evaluate_pos(state);

		if(state.w_to_move) 
			alpha = std::max(alpha, ris); 
		else 
			beta = std::min(beta, ris);

		if(alpha >= beta){ 
			hist.pop_back(); 
			return ris; 
		}
	}
	check_rep+=ischeck?1:0;
	const bool ext= (hypot_legality.checkers != 0UL) && 
					(!only_captures || check_rep <= max_check_rep);
	bool skip;
	for(Move& move: moves){
		if(id != search_gen)
			break;//stop searching

		skip = limited_check_rep && check_rep>=max_check_rep;
		if(only_captures && ((move.captured==EMPTY && move.promo==EMPTY && !ext) || skip))//se sono gia a max_depth e non è cattura ignoro
		 	continue;
		
		checked = 1;

		float val_move = try_moves(depth+1, state, move, hist, alpha, beta, id, check_rep, ext);


		if(state.w_to_move && val_move > ris){
			bestm = move; 
			
			ris = std::max(ris, val_move);
			alpha = std::max(ris, alpha);
		}
		else if(!state.w_to_move && val_move < ris){
			bestm = move; 
			
			ris = std::min(ris, val_move);
			beta = std::min(ris, beta);
		}

		if(alpha>=beta)
			break;
	}
	hist.pop_back();
	
	if(id!=search_gen){
		//hist.pop_back();
		return 0.0f;
	}

	if(!checked)
		ris = evaluate_pos(state);

	

	if(checked && !only_captures){
		//encode data
		int entry_flag;
		if(ris<=a0)	entry_flag=TT_UPPER;
		else if(ris>=b0) entry_flag = TT_LOWER;
		else entry_flag = TT_EXACT;

		
		float sc = to_tt(ris, depth); 
		uint32_t sb; 
		memcpy(&sb, &sc, 4);
		
		uint64_t data = (uint64_t)sb | //ris
				(uint64_t)rem<<32 | //rem
				(uint64_t)entry_flag<<40 | //flag
				(uint64_t)bestm.from<<42 | //sq from
				(uint64_t)bestm.to<<48 | //sq to
				(uint64_t)bestm.promo<<54; //promotion
		
		tt[state.key & TT_MASK] = TTEntry{ state.key ^ data, data };
		
	}
	return ris;

}

void eval_asyinc(Position& state){
	int id = ++search_gen;
	std::thread([state, id, hist=record]() mutable{
		float alpha = -INF;
		float beta = INF;
		hist.pop_back();
		float r = try_moves(0, state, emptymv, hist, alpha, beta, id);
		if(id == search_gen)target_eval_val = r;
		//std::cout<<" eval: "<<id<<" - "<< search_gen<< " - ris: "<<r<<std::endl;
	}).detach();
}

void do_best_move(const Position& state,const Legality& leg, std::vector<Position>&hist, int id){
	
	if(measure_dt){
		t0 = std::chrono::steady_clock::now();
		nmoves=0;
	}

	std::vector<Move>bot_moves;
	gen_moves(state, leg, bot_moves);
	sort_moves(bot_moves, state.w_to_move, true);

	const TTEntry& entry= tt[state.key & TT_MASK];
	const uint64_t data = entry.data;
	if((entry.kx^data)==state.key){//mossa trovata nella ricerca precedente: provala per prima

		int f=(data>>42)&63;
		int t=(data>>48)&63;
		int p=(data>>54)&15;
		auto it = std::find_if(bot_moves.begin(), bot_moves.end(), [&](const Move& m){ 
			return m.from==f && m.to==t && m.promo==p; });

		if(it != bot_moves.end()) 
			std::rotate(bot_moves.begin(), it, it+1);
	}

	float best;
	best = (state.w_to_move)? -INF:INF;

	float alpha = -INF;
	float beta = INF;

	std::vector<Move>eq_moves;
	//to make some random moves
	int npieces = std::popcount(state.all);
	
	const float eps = 0.03f*(2.0f*gamestate_val-((float)npieces/(float)max_npieces)*gamestate_val) ;//devo fare in base a stadio del gioco: a fine game hai un eps leggermente piu grande(?).
	
	for(Move& move: bot_moves){
		if(id != search_gen)
			return;

		if(measure_dt)nmoves++;

		float val_move = try_moves(1, state, move, hist, alpha, beta, id);

		if(state.w_to_move ? val_move > best + eps : val_move < best - eps){
			eq_moves.clear();
			best = val_move;
			eq_moves.push_back(move);
		}
		else if(fabsf(val_move - best) <= eps)
			eq_moves.push_back(move);

		if(state.w_to_move) 
			alpha = std::max(alpha, best - eps - 0.001f);
		else 
			beta = std::min(beta, best + eps + 0.001f);
	}

	if(id == search_gen){

		bot_move = (eq_moves.empty())? emptymv: eq_moves[rand()%((int)eq_moves.size())];//why is it making bad moves?
		bot_ready = true;

		if(settings[EVAL]) 
			target_eval_val = best;

		if(measure_dt){
			double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
			long long moves_s = 1000*nmoves/(ms);
			maxnmoves = std::max(moves_s, maxnmoves);
			std::cout << "bot: " << ms << " ms, " << nmoves<<" nodes, "<<moves_s<<" nodes/s, max:"<<maxnmoves<<std::endl;
		}

	}

}

void bot_asyinc(const Position& state, const Legality &leg){
	int id = ++search_gen;
	std::thread([state, leg, id, hist = record]() mutable{
		bot_ready = false;
		bot_move = emptymv;
		
		do_best_move(state, leg, hist, id);
	}).detach();
}