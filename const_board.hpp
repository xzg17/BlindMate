/*
 * const_board.hpp
 * このファイルの pushed_board などの盤面処理は HiraganaSuisho の Board.py を C++ に移植したものです。
 *   https://github.com/tayayan/HiraganaSuisho
 *   Copyright (c) 2023 tayayan
 *   Released under the MIT license (本文は LICENSE を参照)
 * xzg17 による変更・追加部分: Copyright 2026 xzg17, MIT-0
 */
#ifndef _CONST_BOARD_HPP_
#define _CONST_BOARD_HPP_



#include <cassert>
#include <memory>
#include <vector>
#include <algorithm>
#include <optional>

#include "enum_moves_ex.hpp"
#include "table.hpp"
#include "bitboard.hpp"

/* 指し手生成の入口。USE_BITBOARD で生成方式を切り替える(どちらも同じ手の集合を返す) */
inline MoveList gen_black_checks(board_type *board, hand_type *hand, int wk_pos){
#if USE_BITBOARD
    (void)wk_pos;
    return bb::black_check_moves_bb(board, hand);
#else
    return black_check_moves(board, hand, wk_pos);
#endif
};
/* 玉方(王手が掛かっている)の合法手 = 王手回避 */
inline MoveList gen_white_evasions(board_type *board, hand_type *hand, int wk_pos){
#if USE_BITBOARD
    (void)wk_pos;
    return bb::white_legal_bb(board, hand);
#else
    return white_legal_evite(board, hand, wk_pos);
#endif
};
inline MoveList gen_legal_moves(bool turn, board_type *board, hand_type *hand, int wk_pos){
#if USE_BITBOARD
    (void)wk_pos;
    return bb::legal_moves_bb(turn, board, hand);
#else
    return legal_moves(turn, board, hand, wk_pos);
#endif
};

class ConstBoard{
    public:
    const board_type board;
    const hand_type hand;
    const unsigned long long hash_value;
    const unsigned char wk_pos;
    const bool turn;
    /* 手の集合は必要になった時に初めて生成して覚えておく(遅延生成)。
         problem : 攻方番なら王手になる手 / 玉方番なら王手回避の手
         auth    : 攻方番の全合法手(王手でない手も含む)。
                   「王手にならない手が指せてしまうか」を見る時にだけ要る */
    mutable std::optional<MoveList > problem_cache;
    mutable std::optional<MoveList > auth_cache;
    ConstBoard(
        board_type _board, 
        hand_type _hand, 
        const unsigned char _wk_pos, 
        bool enum_auth_legal, 
        bool _turn
    ):
        board(_board),
        hand(_hand),
        hash_value(zob_hash(&_board)),
        wk_pos(_wk_pos),
        turn(_turn),
        problem_cache(),
        auth_cache()
    {};
    ConstBoard(
        board_type _board, 
        hand_type _hand, 
        const unsigned char _wk_pos, 
        bool enum_auth_legal, 
        bool _turn,
        std::size_t _hash_value
    ):
        board(_board),
        hand(_hand),
        hash_value(_hash_value),
        wk_pos(_wk_pos),
        turn(_turn),
        problem_cache(),
        auth_cache()
    {};
    ConstBoard(const ConstBoard &board) = default;
    int is_check()const{
        if(this->turn){
            return is_check_bking(&this->board);
        }else{
            return is_check_wking(&this->board, this->wk_pos);
        };
    };

    /* 着手後の局面。ハッシュは差分で更新する
       (全体から計算し直して照合するのは -DBMC_CHECK_HASH のときだけ。毎回やると着手が数倍遅くなる) */
    ConstBoard pushed_board(Move move, bool enum_auth_legal)const{
        board_type _new_board = this->board;
        hand_type _new_hand = this->hand;
        std::size_t _new_hash = this->hash_value;
#ifdef BMC_CHECK_HASH
        assert(zob_hash(&_new_board) == _new_hash);
#endif
        unsigned char _new_wk_pos = this->wk_pos;
        int move_to = GET_MOVE_TO(move);
        if((GET_MOVE_TYPE(move)) != DROP){
            int move_from = GET_MOVE_FROM(move);
            _new_hash ^= zob_table[_new_board[move_from]-1][move_from];
            if(move_from == _new_wk_pos){
                _new_wk_pos = move_to;
            };
            if(_new_board[move_to] != EMPTY){
                _new_hash ^= zob_table[_new_board[move_to]-1][move_to];
                if(_new_board[move_to] == W_ROOK || _new_board[move_to] == WP_ROOK){
                    _new_hand[0] += 1;
                }else if(_new_board[move_to] == W_BISHOP || _new_board[move_to] == WP_BISHOP){
                    _new_hand[1] += 1;
                }else if(_new_board[move_to] == W_GOLD){
                    _new_hand[2] += 1;
                }else if(_new_board[move_to] == W_SILVER || _new_board[move_to] == WP_SILVER){
                    _new_hand[3] += 1;
                }else if(_new_board[move_to] == W_KNIGHT || _new_board[move_to] == WP_KNIGHT){
                    _new_hand[4] += 1;
                }else if(_new_board[move_to] == W_LANCE || _new_board[move_to] == WP_LANCE){
                    _new_hand[5] += 1;
                }else if(_new_board[move_to] == W_PAWN || _new_board[move_to] == WP_PAWN){
                    _new_hand[6] += 1;
                }else if(_new_board[move_to] == B_ROOK || _new_board[move_to] == BP_ROOK){
                    _new_hand[7] += 1;
                }else if(_new_board[move_to] == B_BISHOP || _new_board[move_to] == BP_BISHOP){
                    _new_hand[8] += 1;
                }else if(_new_board[move_to] == B_GOLD){
                    _new_hand[9] += 1;
                }else if(_new_board[move_to] == B_SILVER || _new_board[move_to] == BP_SILVER){
                    _new_hand[10] += 1;
                }else if(_new_board[move_to] == B_KNIGHT || _new_board[move_to] == BP_KNIGHT){
                    _new_hand[11] += 1;
                }else if(_new_board[move_to] == B_LANCE|| _new_board[move_to] == BP_LANCE){
                    _new_hand[12] += 1;
                }else if(_new_board[move_to] == B_PAWN || _new_board[move_to] == BP_PAWN){
                    _new_hand[13] += 1;
                };
            };
            _new_board[move_to] = _new_board[move_from];
            if((GET_MOVE_TYPE(move)) == PROMOTE){
                _new_board[move_to] += PROMOTE_DIF;
            }
            _new_board[move_from] = EMPTY;
        }else{
            if(this->turn == true){
                if(GET_MOVE_FROM(move) == B_ROOK){
                    _new_hand[0] -= 1;
                }else if(GET_MOVE_FROM(move) == B_BISHOP){
                    _new_hand[1] -= 1;
                }else if(GET_MOVE_FROM(move) == B_GOLD){
                    _new_hand[2] -= 1;
                }else if(GET_MOVE_FROM(move) == B_SILVER){
                    _new_hand[3] -= 1;
                }else if(GET_MOVE_FROM(move) == B_KNIGHT){
                    _new_hand[4] -= 1;
                }else if(GET_MOVE_FROM(move) == B_LANCE){
                    _new_hand[5] -= 1;
                }else if(GET_MOVE_FROM(move) == B_PAWN){
                    _new_hand[6] -= 1;
                };
                _new_board[move_to] = GET_MOVE_FROM(move);
            }else{
                if(GET_MOVE_FROM(move) == B_ROOK){
                    _new_hand[7] -= 1;
                }else if(GET_MOVE_FROM(move) == B_BISHOP){
                    _new_hand[8] -= 1;
                }else if(GET_MOVE_FROM(move) == B_GOLD){
                    _new_hand[9] -= 1;
                }else if(GET_MOVE_FROM(move) == B_SILVER){
                    _new_hand[10] -= 1;
                }else if(GET_MOVE_FROM(move) == B_KNIGHT){
                    _new_hand[11] -= 1;
                }else if(GET_MOVE_FROM(move) == B_LANCE){
                    _new_hand[12] -= 1;
                }else if(GET_MOVE_FROM(move) == B_PAWN){
                    _new_hand[13] -= 1;
                };
                _new_board[move_to] = GET_MOVE_FROM(move) + TURN_DIF;
            };
        };
        _new_hash ^= zob_table[_new_board[move_to]-1][move_to];
#ifdef BMC_CHECK_HASH
        assert(zob_hash(&_new_board) == _new_hash);
#endif
        return ConstBoard(_new_board, _new_hand, _new_wk_pos, enum_auth_legal, !(this->turn), _new_hash);
    };
    /* 攻方番: 王手になる手 / 玉方番: 王手回避の手 */
    const MoveList & problem_moves()const{
        if(!(this->problem_cache)){
            board_type b = this->board;
            hand_type h = this->hand;
            this->problem_cache.emplace(this->turn ? gen_black_checks(&b, &h, this->wk_pos) : gen_white_evasions(&b, &h, this->wk_pos));
        };
        return *(this->problem_cache);
    };
    /* 手番側の全合法手。玉方番では王手回避の手と同じ */
    const MoveList & auth_moves()const{
        if(!(this->turn)){
            return this->problem_moves();
        };
        if(!(this->auth_cache)){
            board_type b = this->board;
            hand_type h = this->hand;
            this->auth_cache.emplace(gen_legal_moves(this->turn, &b, &h, this->wk_pos));
        };
        return *(this->auth_cache);
    };
    /* 攻方の歩打ちが合法か(legal_moves の歩打ちの判定と同じ: 二歩・行き所・自玉への王手・打歩詰)。
       王手になる手の集合(black_check_moves)には二歩・打歩詰の歩打ちも入るので、
       歩打ちだけはここで個別に確かめる。 */
    bool black_pawn_drop_legal(unsigned char to)const{
        if(this->hand[6] == 0 || this->board[to] != EMPTY || to < RANK2_START){
            return false;
        };
        board_type b = this->board;
        hand_type h = this->hand;
        unsigned char wk = 0;
        bool found_wk = false;
        for(int i = BOARD_START;i < BOARD_END;i++){
            if(b[i] == B_PAWN){
                #if USE_WALL
                if(i % 10 == to % 10){
                #else
                if(i % 9 == to % 9){
                #endif
                    return false; /* 二歩 */
                };
            };
            if(b[i] == W_KING){
                wk = i;
                found_wk = true;
            };
        };
        b[to] = WALL;
        if(is_check_bking(&b)){
            return false;
        };
        b[to] = EMPTY;
        #if USE_WALL
        const int front = wk + 10;
        #else
        const int front = wk + 9;
        #endif
        if(found_wk && to == front){
            /* 打歩詰 */
            b[to] = B_PAWN;
            if(legal_moves(false, &b, &h, this->wk_pos).size() == 0){
                return false;
            };
        };
        return true;
    };
    /* 攻方の手 move がこの局面で合法か(legal_moves の結果に含まれるかと同じ)を、
       全合法手を作らずにその 1 手だけで判定する */
    bool black_move_legal_single(const Move & move)const{
        const int to = GET_MOVE_TO(move);
        if(to < BOARD_START || BOARD_END <= to){
            return false;
        };
        if(GET_MOVE_TYPE(move) == DROP){
            const int piece = GET_MOVE_FROM(move);
            int idx;
            switch(piece){
                case B_ROOK:   idx = 0; break;
                case B_BISHOP: idx = 1; break;
                case B_GOLD:   idx = 2; break;
                case B_SILVER: idx = 3; break;
                case B_KNIGHT: idx = 4; break;
                case B_LANCE:  idx = 5; break;
                case B_PAWN:   idx = 6; break;
                default: return false;
            };
            if(this->hand[idx] == 0 || this->board[to] != EMPTY){
                return false;
            };
            if(piece == B_PAWN){
                return this->black_pawn_drop_legal(to);
            };
            if(piece == B_KNIGHT && to < RANK3_START){
                return false;
            };
            if(piece == B_LANCE && to < RANK2_START){
                return false;
            };
            board_type b = this->board;
            if(has_bking(&b)){
                b[to] = WALL;
                if(is_check_bking(&b)){
                    return false;
                };
            };
            return true;
        };
        if(GET_MOVE_TYPE(move) != NONPROMOTE && GET_MOVE_TYPE(move) != PROMOTE){
            return false;
        };
        const int from = GET_MOVE_FROM(move);
        if(from < BOARD_START || BOARD_END <= from || !IS_B(this->board[from])){
            return false;
        };
        const unsigned char target = this->board[to];
        if(!(IS_W(target) || target == EMPTY)){
            return false;
        };
        MoveList pm;
        black_piece_moves(&(this->board), from, pm);
        bool found = false;
        for(const Move & m:pm.v){
            if(m == move){
                found = true;
                break;
            };
        };
        if(!found){
            return false;
        };
        board_type b = this->board;
        if(has_bking(&b)){
            b[to] = b[from];
            b[from] = EMPTY;
            if(is_check_bking(&b)){
                return false;
            };
        };
        return true;
    };
    inline int is_legal(Move move)const{
        /* 王手になる手・王手回避の手は合法手(二歩・打歩詰も生成時に除いてある) */
        if(this->problem_moves().count(move)){
            return 1;
        };
        if(!(this->turn)){
            return 0;
        };
#if USE_BITBOARD
        return bb::black_move_legal_bb(&(this->board), &(this->hand), move) ? 1 : 0;
#else
        return this->black_move_legal_single(move) ? 1 : 0;
#endif
    };
    inline int is_mate()const{
        return (this->problem_moves().size() == 0);
    };
    inline int is_legal_in_problem(Move move)const{
        return (this->problem_moves().count(move));
    };
    
    inline bool remaining_piece()const{
        return (0 < this->hand[0]) || (0 < this->hand[1]) || (0 < this->hand[2]) || (0 < this->hand[3]) || (0 < this->hand[4]) || (0 < this->hand[5]) || (0 < this->hand[6]);
    }
    bool operator==(ConstBoard const & another_board)const{
        return (this->board == another_board.board) && (this->hand == another_board.hand);
    };
    bool operator<=(ConstBoard const & another_board)const{
        for(int i =BOARD_START;i<BOARD_END;i++){
            if(board[i] != another_board.board[i]){
                return false;
            };
        };
        for(int i =0;i<7;i++){
            if(hand[i] > another_board.hand[i]){
                return false;
            };
        };
        for(int i =7;i<14;i++){
            if(hand[i] < another_board.hand[i]){
                return false;
            };
        };
        return true;
    };
    bool operator>=(ConstBoard const & another_board)const{
        for(int i =BOARD_START;i<BOARD_END;i++){
            if(board[i] != another_board.board[i]){
                return false;
            };
        };
        for(int i =0;i<7;i++){
            if(hand[i] < another_board.hand[i]){
                return false;
            };
        };
        for(int i =7;i<14;i++){
            if(hand[i] > another_board.hand[i]){
                return false;
            };
        };
        return true;
    };
};
//*

template <> struct std::hash<ConstBoard>{
    inline std::size_t operator()(const ConstBoard & board)const{
        return board.hash_value;
    };
};
template <> struct std::hash<const ConstBoard>{
    inline std::size_t operator()(const ConstBoard & board)const{
        return board.hash_value;
    };
};

struct ConstBoardHash{
    std::size_t operator()(const std::unique_ptr<ConstBoard>& board)const{
        return board.get()->hash_value;   // 既に持っている zobrist 等
    }
};

struct ConstBoardEq{
    bool operator()(const std::unique_ptr<ConstBoard>& a, const std::unique_ptr<ConstBoard>& b)const{
        return *(a.get()) == *(b.get());
    }
};


inline std::size_t boards_hash(const std::unordered_set<const ConstBoard*> boards){
    std::size_t x = 0;
    for(const ConstBoard *b:boards){
        x += b->hash_value;
    };
    return x;
};
//*/

//typedef std::unordered_set<std::unique_ptr<ConstBoard>, ConstBoardHash, ConstBoardEq> all_board_type;
typedef std::unordered_set<ConstBoard> all_boards_type;
/* 候補局面の集合。中身は局面へのポインタの整列済み vector(重複なし)。
   以前は std::unordered_set<const ConstBoard*> だったが、ノードごとに集合を丸ごと持つので
   コピー・比較・メモリが重かった。insert は末尾に足すだけで、読むとき(begin/size/== など)に
   まとめて整列・重複除去する。使い方は unordered_set と同じ。 */
class BoardSet{
    mutable std::vector<const ConstBoard*> v;
    mutable bool dirty;
    inline void tidy()const{
        if(dirty){
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end()), v.end());
            v.shrink_to_fit();
            dirty = false;
        };
    };
    public:
    BoardSet():v(), dirty(false){};
    inline void insert(const ConstBoard *p){
        if(!v.empty() && !dirty && v.back() < p){
            v.push_back(p);
            return;
        };
        v.push_back(p);
        dirty = true;
    };
    inline std::size_t size()const{ tidy(); return v.size(); };
    inline bool empty()const{ return v.empty(); };
    inline std::vector<const ConstBoard*>::const_iterator begin()const{ tidy(); return v.begin(); };
    inline std::vector<const ConstBoard*>::const_iterator end()const{ tidy(); return v.end(); };
    inline std::size_t count(const ConstBoard *p)const{ tidy(); return std::binary_search(v.begin(), v.end(), p) ? 1 : 0; };
    bool operator==(const BoardSet & o)const{ tidy(); o.tidy(); return v == o.v; };
    bool operator!=(const BoardSet & o)const{ return !(*this == o); };
};
typedef BoardSet boards_type;

#endif