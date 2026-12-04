#include "evaluation.h"
#include "board.h"
#include "pieces.h"
#include "board_features.h"
#include "menu_main.h"
#include "search.h"
#include <chrono>
#include <climits>

constexpr int max_depth = 6; //max search depth (half turns) -> mettere even cosi piuttosto di blunderare non fa
const int max_capture_depth = INT_MAX;//2*max_depth; //max depth of all captures (including the normal depth) even per stesso motivo


std::atomic<int>search_gen{0};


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


constexpr float INF = 1.0e8 + 7;
constexpr float MATE = 1.0e6 + 7;
long long nmoves = 0;
long long maxnmoves=1138640;

float try_moves(int depth, Position state, const Move &mv, std::vector<Position>& hist, float alpha, float beta, int id){
	//std::cout<<depth<<" "<<id<<std::endl;
	if(id!=search_gen)
		return 0.0f;//non serve piu
	nmoves++;

	if(mv.flag != NO_MOVE)
		apply_move(state, mv);

	if((depth>=max_depth && mv.flag!=CAPTURE) || depth>= max_capture_depth){
		return evaluate_pos(state);
	}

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

	

	//float (*best)(float a, float b);
	//best = (state.w_to_move)?std::fmaxf:std::fminf;
	sort_moves(moves, state.w_to_move, depth<max_depth);
	bool checked = 0;

	if(depth > max_depth && 1){ //quiescenza (rinuncio a catture)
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

	for(Move& move: moves){
		if(id != search_gen)
			break;//stop searching

		if((depth>=max_depth && move.flag!=CAPTURE))//se sono gia a max_depth e non è cattura ignoro
			continue;
		
		checked = 1;

		float val_move = try_moves(depth+1, state, move, hist, alpha, beta, id);

		if(state.w_to_move){
			ris = std::max(ris, val_move);
			alpha = std::max(ris, alpha);
		}
		else {
			ris = std::min(ris, val_move);
			beta = std::min(ris, beta);
		}
		//ris = best(ris, val_move);
		if(alpha>=beta)
			break;
	}

	if(!checked)
		ris = evaluate_pos(state);

	hist.pop_back();
	//state = record[record.size()-1];//sistemo lo stato
	
	return ris;

}

void eval_asyinc(Position& state){
	int id = ++search_gen;
	std::thread([state, id, hist=record]() mutable{
		float alpha = -INF;
		float beta = INF;
		float r = try_moves(0, state, emptymv, hist, alpha, beta, id);
		if(id == search_gen)target_eval_val = r;
		//std::cout<<" eval: "<<id<<" - "<< search_gen<< " - ris: "<<r<<std::endl;
	}).detach();
}

std::atomic<bool> bot_ready;
Move bot_move;
const int max_npieces=32;

void do_best_move(const Position& state,const Legality& leg, std::vector<Position>&hist, int id){
	auto t0 = std::chrono::steady_clock::now();
	
	//std::cout<<"start move"<<std::endl;
	nmoves=0;

	std::vector<Move>bot_moves;
	gen_moves(state, leg, bot_moves);
	sort_moves(bot_moves, state.w_to_move, true);

	float best;
	best = (state.w_to_move)? -INF:INF;

	float alpha = -INF;
	float beta = INF;
	float* pivot = (state.w_to_move)? &alpha:&beta;//what to update //= !settings[TURN]

	std::vector<Move>eq_moves;
	//to make some random moves
	int npieces = __builtin_popcountll(state.all);
	
	const float eps = 0.05f*(2.0f*gamestate_val-((float)npieces/(float)max_npieces)*gamestate_val) ;//devo fare in base a stadio del gioco: a fine game hai un eps leggermente piu grande(?).
	
	for(Move& move: bot_moves){
		if(id != search_gen)
			return;
		nmoves++;

		float val_move = try_moves(1, state, move, hist, alpha, beta, id);

		if(state.w_to_move ? val_move > best + eps : val_move < best - eps){
			eq_moves.clear();
			best = val_move;
			eq_moves.push_back(move);
		}
		else if(fabsf(val_move - best) <= eps)
			eq_moves.push_back(move);

		if(state.w_to_move) 
			alpha = std::max(alpha, best - eps);
		else 
			beta = std::min(beta, best + eps);
	}

	if(id == search_gen){

		//std::cout<<"ris from this move: "<<best<<" turn: "<<state.w_to_move<<std::endl;
		bot_move = (eq_moves.empty())? emptymv: eq_moves[rand()%((int)eq_moves.size())];//why is it making bad moves?
		bot_ready = true;

		if(settings[EVAL]) 
			target_eval_val = best;
		
		double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		long long moves_s = 1000*nmoves/(ms);
		maxnmoves = max(moves_s, maxnmoves);
		std::cout << "bot " << ms << " ms, " << nmoves<<" nodes, "<<moves_s<<" nodes/s, max:"<<maxnmoves<<std::endl;
	}

	
	//change_turn_bot(state, leg, ris, bot_moves);
}

void bot_asyinc(const Position& state, const Legality &leg){
	int id = ++search_gen;
	//std::cout<<"start of search: "<<id<<std::endl;
	std::thread([state, leg, id, hist = record]() mutable{
		bot_ready = false;
		bot_move = emptymv;
		
		do_best_move(state, leg, hist, id);
	}).detach();
}