#ifndef _NODE_HPP_
#define _NODE_HPP_



#include <vector>
#include <algorithm>
#include <memory>
#include <unordered_set>





#include "iostream"
#include "print.hpp"
#include "const_boards.hpp"
#include "info.hpp"

#define IS_B_NODE 0
#define IS_W1_NODE 1
#define IS_W2_NODE 2

/* 手数制限なしの探索で使う remain_ply の番兵。
   このノードでは手を指しても remain_ply が減らないので、
   置換表の鍵から実質的に手数が消える(同じ局面は手数に関係なく同一視される)。
   そのぶん探索グラフは巡回しうるので、千日手(GHI)の処理が必要になる。 */
#define PLY_UNLIMITED 1000000000
/* 反則宣告の回数の番兵。この値なら反則しても減らない(無制限) */
#define ILL_UNLIMITED 1000000
inline int next_ill(int ill){
    return (ill == ILL_UNLIMITED) ? ILL_UNLIMITED : (ill - 1);
};
inline int next_remain_ply(int remain_ply){
    return (remain_ply == PLY_UNLIMITED) ? PLY_UNLIMITED : (remain_ply - 1);
};

/* 千日手に依存した値の「有効期限」。-1 は千日手に依存していないことを表す。 */
#define NO_TAINT (-1)
/* proof_k の「未証明」 */
#define PROOF_NONE 2000000000

/* ---------------- df-pn 用の飽和演算 ---------------- */
inline dfpn_int dfpn_add(dfpn_int a, dfpn_int b){
    if(a == DFPN_INF || b == DFPN_INF){
        return DFPN_INF;
    };
    dfpn_int s = a + b;
    if(s < a || s == DFPN_INF){
        return DFPN_INF - 1;
    };
    return s;
};

inline dfpn_int dfpn_inc(dfpn_int a){
    if(a == DFPN_INF || a + 1 == DFPN_INF){
        return DFPN_INF;
    };
    return a + 1;
};

inline dfpn_int dfpn_min(dfpn_int a, dfpn_int b){
    return (a < b) ? a : b;
};

class Node;
struct NodeHash{
    inline std::size_t operator()(const Node& n)const;
};

/* 親から子への枝。手順復元のために枝のラベルを持つ。
     Bノード -> W1ノード : 攻方の着手 move / 動かした駒 piece
     W1ノード -> 子      : 審判が返す情報 info (反則 or 取った駒)
     W2ノード -> Bノード : 審判が返す情報 info (取られた位置 / 王手) */
struct Edge{
    const Node* node;
    Move move;
    unsigned char piece;
    ans_info info;
};

inline std::size_t make_node_hash(std::size_t boards_hash_value, int node_type, int ill, int remain_ply){
    std::size_t x = boards_hash_value;
    x ^= fmix64(((std::size_t)(node_type + 1)) * 0x9e3779b97f4a7c15ULL);
    x ^= fmix64(((std::size_t)(ill + 1)) * 0xc2b2ae3d27d4eb4fULL);
    x ^= fmix64(((std::size_t)(remain_ply + 1)) * 0x165667b19e3779f9ULL);
    return x;
};

class Node{
    public:
    const char node_type;
    const int ill;        /* 反則宣告(指し直し)の残り回数 */
    const int remain_ply; /* 手数制限の残り(この局面から詰ますのに使える手数) */
    const BlackBoards black_boards;
    const WhiteBoards1 white_boards1;
    const WhiteBoards2 white_boards2;
    const std::size_t hash_val;
    mutable std::vector<Edge> child_edges;
    mutable bool expanded;
    mutable dfpn_int pn;
    mutable dfpn_int dn;
    /* 手数制限なし探索用。pn/dn が千日手を根拠にしている場合、
       その千日手の相手(経路上の祖先)の深さを覚えておく。-1 なら経路に依存しない。 */
    mutable int taint_depth;
    /* 手数に依存しない事実(置換表の鍵には手数を入れず、残り手数で再利用を判定する)
         proof_k    : proof_k 手以内に詰むことが証明済み(未証明は PROOF_NONE)
         disproof_b : disproof_b 手以内には詰まないことが証明済み(未証明は -1、手数無制限で不詰は PLY_UNLIMITED)
         last_budget: pn/dn(途中の値)を最後に計算したときの残り手数 */
    mutable int proof_k;
    mutable int disproof_b;
    mutable int last_budget;

    //black
    Node(
        const boards_type & boards,
        int _ill,
        int _remain_ply
    ):
        node_type(IS_B_NODE),
        ill(_ill),
        remain_ply(_remain_ply),
        /* 残り手数が尽きたノードは必ず不詰終端なので着手生成しない */
        black_boards(BlackBoards(boards, _ill, 0 < _remain_ply)),
        white_boards1(),
        white_boards2(),
        hash_val(make_node_hash(std::hash<BlackBoards>()(this->black_boards), IS_B_NODE, _ill, _remain_ply)),
        child_edges(),
        expanded(false),
        pn(1),
        dn(1),
        taint_depth(NO_TAINT),
        proof_k(PROOF_NONE),
        disproof_b(-1),
        last_budget(0)
        {
    };
    //white1
    Node(
        const boards_type & boards,
        int _ill,
        int _remain_ply,
        all_boards_type *all_boards,
        const Move & move
    ):
        node_type(IS_W1_NODE),
        ill(_ill),
        remain_ply(_remain_ply),
        black_boards(),
        white_boards1(WhiteBoards1(boards, _ill, move, all_boards)),
        white_boards2(),
        hash_val(make_node_hash(std::hash<WhiteBoards1>()(this->white_boards1), IS_W1_NODE, _ill, _remain_ply)),
        child_edges(),
        expanded(false),
        pn(1),
        dn(1),
        taint_depth(NO_TAINT),
        proof_k(PROOF_NONE),
        disproof_b(-1),
        last_budget(0)
        {
    };
    //white2
    Node(
        const boards_type & boards,
        int _ill,
        int _remain_ply,
        all_boards_type *all_boards
    ):
        node_type(IS_W2_NODE),
        ill(_ill),
        remain_ply(_remain_ply),
        black_boards(),
        white_boards1(),
        /* 残り手数が尽きたノードは詰みかどうかだけ判ればよい */
        white_boards2(WhiteBoards2(boards, _ill, all_boards, 0 < _remain_ply)),
        hash_val(make_node_hash(std::hash<WhiteBoards2>()(this->white_boards2), IS_W2_NODE, _ill, _remain_ply)),
        child_edges(),
        expanded(false),
        pn(1),
        dn(1),
        taint_depth(NO_TAINT),
        proof_k(PROOF_NONE),
        disproof_b(-1),
        last_budget(0)
        {
    };

    /* 攻方の勝ち(詰み)。どの候補局面でも玉方に合法手が無い。 */
    bool is_black_win()const{
        if(this->node_type == IS_W2_NODE){
            return this->white_boards2.mated();
        };
        return false;
    };
    /* 玉方の勝ち(不詰)。王手が掛けられない、または手数制限を超えた。 */
    bool is_white_win()const{
        if(this->node_type == IS_B_NODE){
            if(this->remain_ply <= 0){
                return true;
            };
            return this->black_boards.legal_moves_set_in_problem().size() == 0;
        };
        if(this->node_type == IS_W2_NODE){
            /* 攻方の手で残り手数を使い切ったが詰んでいない */
            return (!(this->white_boards2.mated())) && (this->remain_ply <= 0);
        };
        return false;
    };
    bool is_terminal()const{
        return this->is_black_win() || this->is_white_win();
    };
    int set_terminal_value()const{
        this->taint_depth = NO_TAINT;
        if(this->is_black_win()){
            this->pn = 0;
            this->dn = DFPN_INF;
        }else{
            this->pn = DFPN_INF;
            this->dn = 0;
        };
        return 0;
    };
    inline bool is_or_node()const{
        return this->node_type == IS_B_NODE;
    };

    int expand(
        all_boards_type *all_boards,
        std::unordered_set<Node, NodeHash> *all_nodes
    )const{
        if(this->expanded){
            return 0;
        };
        if(this->node_type == IS_B_NODE){
            const ConstBoard* sample = *(this->black_boards.boards.begin());
            for(const Move &move:this->black_boards.legal_moves_set_in_problem()){
                /* 攻方が指す。手数はまだ消費しない(反則で指し直しになるかもしれない) */
                Node new_node(this->black_boards.boards, this->ill, this->remain_ply, all_boards, move);
                const Node* node_p = &(*(all_nodes->insert(std::move(new_node)).first));
                assert(node_p->node_type == IS_W1_NODE);
                Edge e;
                e.node = node_p;
                e.move = move;
                e.piece = (GET_MOVE_TYPE(move) == DROP) ? EMPTY : sample->board[GET_MOVE_FROM(move)];
                e.info = make_ians_info(move);
                this->child_edges.push_back(e);
            };
        }else if(this->node_type == IS_W1_NODE){
            for(const std::pair<const ans_info, boards_type> & info_boards:this->white_boards1.legal_boards_dict()){
                Edge e;
                e.move = this->white_boards1.last_black_move;
                e.piece = EMPTY;
                e.info = info_boards.first;
                if(info_boards.first.illegal){
                    /* 反則宣告。手は指されていないので手数は減らない */
                    Node new_node(info_boards.second, next_ill(this->ill), this->remain_ply);
                    e.node = &(*(all_nodes->insert(std::move(new_node)).first));
                }else{
                    /* 攻方の手が成立。1手消費して玉方の手番へ */
                    Node new_node(info_boards.second, this->ill, next_remain_ply(this->remain_ply), all_boards);
                    e.node = &(*(all_nodes->insert(std::move(new_node)).first));
                };
                this->child_edges.push_back(e);
            };
        }else if(this->node_type == IS_W2_NODE){
            for(const std::pair<const ans_info, boards_type> & info_boards:this->white_boards2.boards_dict()){
                /* 玉方が応じる。1手消費して攻方の手番へ */
                Node new_node(info_boards.second, this->ill, next_remain_ply(this->remain_ply));
                Edge e;
                e.node = &(*(all_nodes->insert(std::move(new_node)).first));
                e.move = make_move(0, 0, UNDEFINED);
                e.piece = EMPTY;
                e.info = info_boards.first;
                this->child_edges.push_back(e);
            };
        };
        this->expanded = true;
        return 0;
    };

    int update()const{
        if(!(this->expanded)){
            return 0;
        };
        if(this->is_or_node()){
            /* OR節点(攻方の選択): pn = min, dn = sum */
            dfpn_int pn_min = DFPN_INF;
            dfpn_int dn_sum = 0;
            for(const Edge & e:this->child_edges){
                if(e.node->pn < pn_min){
                    pn_min = e.node->pn;
                };
                dn_sum = dfpn_add(dn_sum, e.node->dn);
            };
            this->pn = pn_min;
            this->dn = dn_sum;
        }else{
            /* AND節点(審判の応答 / 玉方の応手): pn = sum, dn = min */
            dfpn_int pn_sum = 0;
            dfpn_int dn_min = DFPN_INF;
            for(const Edge & e:this->child_edges){
                pn_sum = dfpn_add(pn_sum, e.node->pn);
                if(e.node->dn < dn_min){
                    dn_min = e.node->dn;
                };
            };
            this->pn = pn_sum;
            this->dn = dn_min;
        };
        return 0;
    };

    /* df-pn の子選択。最良の子と、その子に与える閾値を返す。 */
    const Node* select_child(dfpn_int thpn, dfpn_int thdn, dfpn_int *child_thpn, dfpn_int *child_thdn)const{
        assert(this->child_edges.size() != 0);
        const Node* best = this->child_edges[0].node;
        if(this->is_or_node()){
            dfpn_int best_pn = DFPN_INF;
            dfpn_int second_pn = DFPN_INF;
            dfpn_int best_dn = 0;
            for(const Edge & e:this->child_edges){
                if(e.node->pn < best_pn){
                    second_pn = best_pn;
                    best_pn = e.node->pn;
                    best_dn = e.node->dn;
                    best = e.node;
                }else if(e.node->pn < second_pn){
                    second_pn = e.node->pn;
                };
            };
            *child_thpn = dfpn_min(thpn, dfpn_inc(second_pn));
            if(thdn == DFPN_INF){
                *child_thdn = DFPN_INF;
            }else{
                /* thdn - (dnの総和 - 選んだ子のdn) */
                *child_thdn = dfpn_add(thdn - this->dn, best_dn);
            };
        }else{
            dfpn_int best_dn = DFPN_INF;
            dfpn_int second_dn = DFPN_INF;
            dfpn_int best_pn = 0;
            for(const Edge & e:this->child_edges){
                if(e.node->dn < best_dn){
                    second_dn = best_dn;
                    best_dn = e.node->dn;
                    best_pn = e.node->pn;
                    best = e.node;
                }else if(e.node->dn < second_dn){
                    second_dn = e.node->dn;
                };
            };
            *child_thdn = dfpn_min(thdn, dfpn_inc(second_dn));
            if(thpn == DFPN_INF){
                *child_thpn = DFPN_INF;
            }else{
                /* thpn - (pnの総和 - 選んだ子のpn) */
                *child_thpn = dfpn_add(thpn - this->pn, best_pn);
            };
        };
        return best;
    };

    bool operator==(Node const & other)const{
        if(this->node_type != other.node_type){
            return false;
        };
        if(this->remain_ply != other.remain_ply || this->ill != other.ill){
            return false;
        };
        if(this->node_type == IS_B_NODE){
            return this->black_boards == other.black_boards;
        }else if(this->node_type == IS_W1_NODE){
            return this->white_boards1 == other.white_boards1;
        }else{
            return this->white_boards2 == other.white_boards2;
        };
    };

    const boards_type & boards()const{
        if(this->node_type == IS_B_NODE){
            return this->black_boards.boards;
        }else if(this->node_type == IS_W1_NODE){
            return this->white_boards1.boards;
        }else{
            return this->white_boards2.boards;
        };
    };
    inline int log_self_boards()const{
        std::string str = u8"";
        unsigned char graphic_board[81];
        if(this->node_type == IS_B_NODE){
            str += "BLACK_NODE\n";
        }else if(this->node_type == IS_W1_NODE){
            str += "WHITE_NODE1\n";
        }else{
            str += "WHITE_NODE2\n";
        };
        str += "remain_ply: "+((this->remain_ply == PLY_UNLIMITED) ? std::string("-") : std::to_string(this->remain_ply))
              +", ill: "+std::to_string(this->ill)+"\n";
        str += "BOARDS_START\n";
        for(const ConstBoard* b:this->boards()){
            transcript_board_inv(graphic_board, &(b->board));
            str += str_board(graphic_board);
            str += u8"\n";
        };
        str += "BOARDS_END\n";
        log_txt(str);
        return 0;
    };
};

inline std::size_t NodeHash::operator()(const Node& node) const{
    return node.hash_val;
}

#endif
