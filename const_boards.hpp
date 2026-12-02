#ifndef _CONST_BOARDS_HPP_
#define _CONST_BOARDS_HPP_




#include <unordered_map>
#include <tuple>
#include <optional>
#include "const_board.hpp"
#include "info.hpp"

std::size_t boards_hash(const boards_type & boards, const std::size_t _type){
    std::size_t x = _type;
    for(const ConstBoard *board:boards){
        x ^= fmix64(board->hash_value);
    };
    return x;
};

/* 候補局面のすべてで玉方に合法手が無い(＝どの局面でも詰んでいる)か */
inline bool all_boards_mated(const boards_type & boards){
    for(const ConstBoard *board:boards){
        if(!(board->is_mate())){
            return false;
        };
    };
    return true;
};

inline MoveList black_actions(const boards_type & boards, bool remain_retry){
    MoveList pseudo_check_set;
    MoveList _set;
    for(const ConstBoard *board:boards){
        for(Move move:board->problem_moves()){
            pseudo_check_set.insert(move);
        };
    };
    pseudo_check_set.finalize();
    bool legal_in_blind;
    for(const Move move:pseudo_check_set){
        legal_in_blind = true;
        for(const ConstBoard *board:boards){
            if(board->is_legal(move)){
                if(!(board->is_legal_in_problem(move))){
                    legal_in_blind = false;
                    break;
                };
            }else{
                if(!remain_retry){
                    legal_in_blind = false;
                    break;
                };
            };
        };
        if(legal_in_blind){
            _set.insert(move);
        };
    };
    _set.finalize();
    return _set;
};

class BlackBoards{
    public:
    const int ill;
    const boards_type boards;
    /* enumerate == false のとき(手数制限に到達したノード)は着手生成を省略する。
       このノードは必ず終端(不詰)として扱われるので合法手集合は使われない。 */
    const bool enumerated;
    const std::size_t _hash;
    /* 攻方の候補手は、ノードを実際に訪れた時に初めて生成する(遅延生成)。
       置換表に既にあるノードを作り直した場合や、生成されたが一度も訪れない子ノードでは
       生成しないで済む。 */
    mutable std::optional<MoveList > moves_cache;
    BlackBoards(
        boards_type boards,
        int ill,
        bool enumerate
    ):
        ill(ill),
        boards(boards),
        enumerated(enumerate),
        _hash(boards_hash(boards, 0)),
        moves_cache(){
    };
    BlackBoards(
        boards_type boards,
        int ill
    ):BlackBoards(boards, ill, true){};
    BlackBoards():ill(DEFAULT_ILL), boards(), enumerated(false), _hash(0), moves_cache(){};
    const MoveList & legal_moves_set_in_problem()const{
        if(!(this->moves_cache)){
            this->moves_cache.emplace(this->enumerated ? black_actions(this->boards, 0 < this->ill) : MoveList());
        };
        return *(this->moves_cache);
    };
    bool operator==(BlackBoards const & other)const{
        return (this->boards == other.boards) && (this->ill == other.ill);
    };
};

inline std::unordered_map<ans_info, boards_type> white1_actions(const Move &move, const boards_type &boards, all_boards_type *all_boards){
    std::unordered_map<ans_info, boards_type> _map; 
    unsigned char piece;
    ans_info info;
    for(const ConstBoard *board:boards){
        if(!(board->is_legal(move))){
            info = make_ians_info(move);
            if(!(_map.count(info))){
                _map.emplace(info, boards_type());
            };
            assert(all_boards->count(*board));
            _map[info].insert(board);
        }else{
            piece = board->board[GET_MOVE_TO(move)];
            ans_info info = make_bans_info(make_b_info(move, piece_to_piece_type(piece)));
            if(!(_map.count(info))){
                _map.emplace(info, boards_type());
            };
            ConstBoard b = board->pushed_board(move, false);
            
            /* 局面表に既にあればそれを、無ければ登録したものを使う(表を引くのは1回) */
            auto result = all_boards->insert(b);
            _map[info].insert(&(*result.first));
        };
    };
    return _map;
};

class WhiteBoards1{
    public:
    const int ill;
    const Move last_black_move;
    const boards_type boards;
    const std::size_t _hash;
    all_boards_type * const all_boards;
    /* 審判の応答ごとの候補局面。ノードを展開する時に初めて作る(遅延生成) */
    mutable std::optional<std::unordered_map<ans_info, boards_type> > dict_cache;

    WhiteBoards1(
        const boards_type boards, 
        int ill, 
        Move move,
        all_boards_type *all_boards
    ):
        ill(ill),
        last_black_move(move), 
        boards(boards),
        _hash(boards_hash(boards, 1)),
        all_boards(all_boards),
        dict_cache(){};
    WhiteBoards1():ill(DEFAULT_ILL), last_black_move(), boards(), _hash(1), all_boards(nullptr), dict_cache(){};
    const std::unordered_map<ans_info, boards_type> & legal_boards_dict()const{
        if(!(this->dict_cache)){
            this->dict_cache.emplace(white1_actions(this->last_black_move, this->boards, this->all_boards));
        };
        return *(this->dict_cache);
    };
    bool operator==(WhiteBoards1 const & other)const{
        return (this->last_black_move == other.last_black_move) && (this->ill == other.ill) && (this->boards == other.boards);
    };
};

inline std::unordered_map<ans_info, boards_type> white2_actions(const boards_type &boards, all_boards_type *all_boards){
    std::unordered_map<ans_info, boards_type> _map; 
    char pos_info, check_info;
    ans_info info;
    for(const ConstBoard *board:boards){
        for(const Move &move:board->problem_moves()){
            pos_info = -1;
            check_info = 0;
            if(IS_B(board->board[GET_MOVE_TO(move)])){
                pos_info = GET_MOVE_TO(move);
            };
            ConstBoard b = board->pushed_board(move, true);
            if(b.is_check()){
                if(b.auth_moves().size()){
                    check_info = 1;
                }else{
                    check_info = 2;
                };
            };
            ans_info info = make_wans_info(make_w_info(pos_info, check_info));
            if(!(_map.count(info))){
                _map.emplace(info, boards_type());
            };
            /* 局面表に既にあればそれを、無ければ登録したものを使う(表を引くのは1回) */
            auto result = all_boards->insert(b);
            _map[info].insert(&(*result.first));
        };
    };
    return _map;
};

class WhiteBoards2{
    public:
    const int ill;
    const boards_type boards;
    /* enumerate == false のとき(手数制限に到達したノード)は応手生成を省略する。 */
    const bool enumerated;
    const std::size_t _hash;
    all_boards_type * const all_boards;
    /* 詰んでいるか(候補局面すべてで玉方に合法手が無いか)と、玉方の応手ごとの候補局面。
       どちらも必要になった時に初めて求める(遅延生成) */
    mutable std::optional<bool> mated_cache;
    mutable std::optional<std::unordered_map<ans_info, boards_type> > dict_cache;
    WhiteBoards2(
        const boards_type boards, 
        int ill,
        all_boards_type *all_boards,
        bool enumerate
    ):
        ill(ill),
        boards(boards),
        enumerated(enumerate),
        _hash(boards_hash(boards, 2)),
        all_boards(all_boards),
        mated_cache(),
        dict_cache(){};
    WhiteBoards2():ill(DEFAULT_ILL), boards(), enumerated(false), _hash(2), all_boards(nullptr), mated_cache(), dict_cache(){};
    bool mated()const{
        if(!(this->mated_cache)){
            this->mated_cache = all_boards_mated(this->boards);
        };
        return *(this->mated_cache);
    };
    const std::unordered_map<ans_info, boards_type> & boards_dict()const{
        if(!(this->dict_cache)){
            if(this->enumerated && !(this->mated())){
                this->dict_cache.emplace(white2_actions(this->boards, this->all_boards));
            }else{
                this->dict_cache.emplace();
            };
        };
        return *(this->dict_cache);
    };
    bool operator==(WhiteBoards2 const & other)const{
        return (this->boards == other.boards) && (this->ill == other.ill);
    };
    inline bool remaining_piece()const{
        return (*(this->boards.begin()))->remaining_piece();
    };
};
//*
template <> struct std::hash<BlackBoards>{
    inline std::size_t operator()(const BlackBoards & boards)const{
        return boards._hash;
    };
};
template <> struct std::hash<WhiteBoards1>{
    inline std::size_t operator()(const WhiteBoards1 & boards)const{
        return boards._hash;
    };
};
template <> struct std::hash<WhiteBoards2>{
    inline std::size_t operator()(const WhiteBoards2 & boards)const{
        return boards._hash;
    };
};
//*/

#endif
