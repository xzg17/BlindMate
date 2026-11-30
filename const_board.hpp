#ifndef _CONST_BOARD_HPP_
#define _CONST_BOARD_HPP_



#include <cassert>
#include <memory>

#include "enum_moves_ex.hpp"
#include "table.hpp"

class ConstBoard{
    public:
    const board_type board;
    const hand_type hand;
    const unsigned long long hash_value;
    const unsigned char wk_pos;
    const bool has_auth;
    const bool turn;
    const std::unordered_set<Move> legal_moves_set_in_problem;
    const std::unordered_set<Move> authentic_legal_moves_set;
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
        has_auth(enum_auth_legal),
        turn(_turn), 
        legal_moves_set_in_problem(_turn ? black_check_moves(&_board, &_hand, _wk_pos) : white_legal_evite(&_board, &_hand, _wk_pos)),
        authentic_legal_moves_set(enum_auth_legal ? (_turn ? legal_moves(_turn, &_board, &_hand, _wk_pos):white_legal_evite(&_board, &_hand, _wk_pos)) : std::unordered_set<Move>(0))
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
        has_auth(enum_auth_legal),
        turn(_turn), 
        legal_moves_set_in_problem(_turn ? black_check_moves(&_board, &_hand, _wk_pos) : white_legal_evite(&_board, &_hand, _wk_pos)),
        authentic_legal_moves_set(enum_auth_legal ? (_turn ? legal_moves(_turn, &_board, &_hand, _wk_pos):white_legal_evite(&_board, &_hand, _wk_pos)) : std::unordered_set<Move>(0))
    {};
    ConstBoard(const ConstBoard &board) = default;
    int is_check()const{
        if(this->turn){
            return is_check_bking(&this->board);
        }else{
            return is_check_wking(&this->board, this->wk_pos);
        };
    };

    ConstBoard pushed_board(Move move, bool enum_auth_legal)const{
        board_type _new_board = this->board;
        hand_type _new_hand = this->hand;
        std::size_t _new_hash = this->hash_value;
        assert(zob_hash(&_new_board) == _new_hash && 1);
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
        assert(zob_hash(&_new_board) == _new_hash);
        return ConstBoard(_new_board, _new_hand, _new_wk_pos, enum_auth_legal, !(this->turn), _new_hash);
    };
    inline int is_legal(Move move)const{
        assert(this->has_auth == true);
        return (this->authentic_legal_moves_set.count(move));
    };
    inline int is_mate()const{
        return (this->legal_moves_set_in_problem.size() == 0);
    };
    inline int is_legal_in_problem(Move move)const{
        return (this->legal_moves_set_in_problem.count(move));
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
typedef std::unordered_set<const ConstBoard*> boards_type;

#endif