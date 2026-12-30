#ifndef _SOLVER_HPP_
#define _SOLVER_HPP_

#include <string>
#include <unordered_map>
#include <vector>

#include "node.hpp"

/* ------------------------------------------------------------------
   df-pn による ついたて詰将棋の探索

   ・OR節点  : Bノード  (攻方がどの手を試すか)
   ・AND節点 : W1ノード (審判の応答: 反則 / 何を取ったか)
               W2ノード (玉方の応手と、そこで攻方に伝えられる情報)
   ・手数は盤上で実際に指された手だけを数える。
     反則を宣告されての指し直しは手数に数えず、反則回数 ill だけを消費する。

   [残り手数による再利用]
   置換表(all_nodes)の鍵には手数を入れない。探索には「残り手数(budget)」を引数で渡し、
   手数無制限は budget = PLY_UNLIMITED として同じ探索で扱う。
   ノードは手数に依存しない事実を持つ:
     proof_k    : proof_k 手以内に詰む(budget >= proof_k なら詰みとして再利用)
     disproof_b : disproof_b 手以内には詰まない(budget <= disproof_b なら不詰として再利用。
                  手数無制限での不詰は PLY_UNLIMITED)
   途中の pn/dn は残り手数に関係なく目安として再利用する。
   残り手数 0 の Bノードと、詰んでいない残り手数 0 の W2ノードは、その残り手数では不詰。
   これで手数を伸ばしながら解く(-i)ときや、N 手と N-2 手を続けて調べるときに置換表を使い回せる。

   [千日手(GHI)]
   鍵から手数が消えるので探索グラフは巡回しうる。攻方は王手を掛け続けるので、
   局面(ノード)が経路上で再現したら連続王手の千日手 = 攻方の負けとして扱う。
   手数制限付きでも同じで、経路上で繰り返す詰め方はその部分を切り詰めれば短くなるから、
   「r 手以内に詰むか」の答えは変わらない(千日手を見ない従来の手数制限付き探索と同じ答え)。
   この「千日手だから不詰」という値は経路に依存するので、
     ・千日手を根拠に含む値には、根拠となった祖先の深さ taint_depth を付ける
     ・その祖先が経路から外れた時点で、その値を捨てる
   ことで、値が有効な間だけ再利用する(disproof_b には書かない)。
   自分自身への千日手(taint == 自分の深さ)は、どの経路から来ても成り立つので依存として記録しない。
   千日手の値は pn を大きく dn を小さくする方向にしか働かないので、詰みの証明は経路に依存しない。
   ------------------------------------------------------------------ */

struct SolveResult{
    bool invalid;     /* 詰将棋として不正な初期局面(玉が無い / 初手前に既に王手) */
    bool proved;      /* 制限手数以内の詰みを証明した */
    bool disproved;   /* 制限手数以内では詰まないことを証明した */
    bool aborted;     /* ノード数上限などで打ち切った */
    int max_ply;      /* 使用した手数制限 */
    int ill;          /* 反則宣告の回数 */
    int mate_ply;     /* 証明木の詰手数(proved のときのみ有効) */
    std::string line; /* 証明木のうち最長の変化 1本 */
    Move first_move;  /* 解の初手(余詰検証で除外するため) */
    unsigned char first_piece;
    bool has_first_move;
    std::size_t node_count;
    std::size_t board_count;
    unsigned long long expansions;
    unsigned long long iterations;
    dfpn_int root_pn;
    dfpn_int root_dn;
    SolveResult():
        invalid(false), proved(false), disproved(false), aborted(false),
        max_ply(0), ill(0), mate_ply(-1), line(),
        first_move(make_move(0, 0, UNDEFINED)), first_piece(EMPTY), has_first_move(false),
        node_count(0), board_count(0), expansions(0), iterations(0),
        root_pn(1), root_dn(1){};
};

class DfpnSolver{
    public:
    all_boards_type all_boards;
    std::unordered_set<Node, NodeHash> all_nodes;
    unsigned long long expansions;
    unsigned long long iterations;
    unsigned long long node_limit;      /* 0 で無制限 */
    unsigned long long iteration_limit; /* 0 で無制限 */
    bool aborted;

    DfpnSolver():
        all_boards(), all_nodes(), expansions(0), iterations(0),
        node_limit(DEFAULT_NODE_LIMIT), iteration_limit(0), aborted(false),
        path_stack(), path_depth(), taint_list(), depth_limit(DEFAULT_DEPTH_LIMIT){};

    inline const Node* store(Node && node){
        return &(*(this->all_nodes.insert(std::move(node)).first));
    };

    /* 根のノード。手数は鍵に入れないので max_ply は使わない(探索の budget で渡す) */
    const Node* make_root(board_type on_board, hand_type hand, int ill, int max_ply = PLY_UNLIMITED){
        (void)max_ply;
        unsigned char wk_pos = get_wk(&on_board);
        ConstBoard start_board(on_board, hand, wk_pos, true, true);
        const ConstBoard* start_board_p = &(*(this->all_boards.insert(start_board).first));
        boards_type boards;
        boards.insert(start_board_p);
        return this->store(Node(boards, ill, PLY_UNLIMITED));
    };

    /* 玉方の手番(攻方の王手が掛かっている)局面を根にする。攻方はこの局面だと知っている */
    const Node* make_white_root(board_type on_board, hand_type hand, int ill, int max_ply = PLY_UNLIMITED){
        (void)max_ply;
        unsigned char wk_pos = get_wk(&on_board);
        ConstBoard start_board(on_board, hand, wk_pos, true, false);
        const ConstBoard* start_board_p = &(*(this->all_boards.insert(start_board).first));
        boards_type boards;
        boards.insert(start_board_p);
        return this->store(Node(boards, ill, PLY_UNLIMITED, &(this->all_boards)));
    };

    /* 親から子へ進むときに使う手数(実際に盤上で指された手だけ数える) */
    static inline int edge_inc(const Node* parent, const Edge & e){
        if(parent->node_type == IS_B_NODE){
            return 0;
        };
        if(parent->node_type == IS_W1_NODE){
            return (e.node->node_type == IS_W2_NODE) ? 1 : 0;
        };
        return 1;
    };
    static inline int sub_budget(int budget, int inc){
        return (budget == PLY_UNLIMITED) ? PLY_UNLIMITED : (budget - inc);
    };

    /* 残り手数 budget でこのノードが詰むことが分かっているか / 詰まないことが分かっているか */
    bool proved(const Node* p, int budget)const{
        if(p->proof_k <= budget){
            return true;
        };
        if(p->node_type == IS_W2_NODE && budget >= 0 && p->white_boards2.mated()){
            p->proof_k = 0;
            return true;
        };
        return false;
    };
    bool disproved(const Node* p, int budget)const{
        if(this->proved(p, budget)){
            return false;
        };
        if(budget <= p->disproof_b){
            return true;
        };
        if((p->node_type == IS_B_NODE || p->node_type == IS_W2_NODE) && budget <= 0){
            return true;
        };
        /* 千日手に依存する不詰(経路が変わるまで有効) */
        return (p->dn == 0 && p->pn != 0 && budget <= p->last_budget);
    };

    /* ------------------------------------------------------------------ */
    std::vector<const Node*> path_stack;                 /* 現在の経路 */
    std::unordered_map<const Node*, int> path_depth;     /* 経路上のノード -> 深さ */
    std::vector<std::vector<const Node*> > taint_list;   /* 深さ -> そこに依存する値を持つノード */
    int depth_limit; /* 経路長の安全弁(0 で無制限) */

    /* 子を残り手数 budget で見たときの値。経路上のノード(千日手)は攻方の負け */
    inline void effective_value(const Node* c, int budget, dfpn_int *pn, dfpn_int *dn, int *taint)const{
        std::unordered_map<const Node*, int>::const_iterator it = this->path_depth.find(c);
        if(it != this->path_depth.end()){
            *pn = DFPN_INF;
            *dn = 0;
            *taint = it->second;
            return;
        };
        *taint = NO_TAINT;
        if(c->proof_k <= budget){
            *pn = 0;
            *dn = DFPN_INF;
            return;
        };
        if(budget <= c->disproof_b){
            *pn = DFPN_INF;
            *dn = 0;
            return;
        };
        if(budget <= 0){
            if(c->node_type == IS_W2_NODE){
                if(budget == 0 && c->white_boards2.mated()){
                    c->proof_k = 0;
                    *pn = 0;
                    *dn = DFPN_INF;
                    return;
                };
                *pn = DFPN_INF;
                *dn = 0;
                return;
            };
            if(c->node_type == IS_B_NODE){
                *pn = DFPN_INF;
                *dn = 0;
                return;
            };
        };
        if(c->pn == 0 || (c->dn == 0 && budget > c->last_budget)){
            /* 証明はあるが手数が足りない / より短い手数での不詰しか分かっていない */
            *pn = 1;
            *dn = 1;
            return;
        };
        *pn = c->pn;
        *dn = c->dn;
        *taint = c->taint_depth;
    };

    /* 依存する祖先が深くなったら記録し直す(浅い方へは下げない = 早めに捨てる側に倒す) */
    inline void raise_taint(const Node* node_p, int taint){
        if(taint <= node_p->taint_depth){
            return;
        };
        node_p->taint_depth = taint;
        if((int)this->taint_list.size() <= taint){
            this->taint_list.resize(taint+1);
        };
        this->taint_list[taint].push_back(node_p);
    };

    /* depth は node_p 自身の経路上の深さ */
    void update(const Node* node_p, int depth, int budget){
        if(!(node_p->expanded)){
            return;
        };
        if(node_p->proof_k <= budget){
            node_p->pn = 0;
            node_p->dn = DFPN_INF;
            return;
        };
        if(budget <= node_p->disproof_b){
            node_p->pn = DFPN_INF;
            node_p->dn = 0;
            node_p->last_budget = budget;
            return;
        };
        int taint = NO_TAINT;
        dfpn_int pn_value, dn_value;
        const bool is_or = node_p->is_or_node();
        if(is_or){
            pn_value = DFPN_INF;
            dn_value = 0;
        }else{
            pn_value = 0;
            dn_value = DFPN_INF;
        };
        for(const Edge & e:node_p->child_edges){
            dfpn_int cpn, cdn;
            int ct;
            this->effective_value(e.node, sub_budget(budget, edge_inc(node_p, e)), &cpn, &cdn, &ct);
            if(is_or){
                /* OR節点(攻方の選択): pn = min, dn = sum */
                if(cpn < pn_value){
                    pn_value = cpn;
                };
                dn_value = dfpn_add(dn_value, cdn);
            }else{
                /* AND節点(審判の応答 / 玉方の応手): pn = sum, dn = min */
                pn_value = dfpn_add(pn_value, cpn);
                if(cdn < dn_value){
                    dn_value = cdn;
                };
            };
            if(ct != depth && taint < ct){
                taint = ct;
            };
        };
        node_p->pn = pn_value;
        node_p->dn = dn_value;
        node_p->last_budget = budget;
        if(pn_value == 0){
            /* 詰みの手数: 攻方は最短、審判・玉方は最長 */
            int k = is_or ? PROOF_NONE : 0;
            for(const Edge & e:node_p->child_edges){
                const int cb = sub_budget(budget, edge_inc(node_p, e));
                if(e.node->proof_k > cb){
                    continue; /* (OR節点で)詰んでいない子 */
                };
                const int v = e.node->proof_k + edge_inc(node_p, e);
                if(is_or ? (v < k) : (k < v)){
                    k = v;
                };
            };
            if(k < node_p->proof_k){
                node_p->proof_k = k;
            };
            node_p->taint_depth = NO_TAINT;
            return;
        };
        if(dn_value == 0 && taint == NO_TAINT && node_p->disproof_b < budget){
            node_p->disproof_b = budget;
        };
        this->raise_taint(node_p, taint);
    };

    /* 子に与える閾値: 2番目の子の値 x に対して 1+ε (x + 1 + x/4)。
       x + 1 だと閾値が1ずつしか伸びず、次の2つの空回りで実質的に止まることがあった。
         ・兄弟の筋の証明数がほぼ同じとき、少し掘っては乗り換えるのを繰り返す(シーソー効果)。
           合駒の変化で証明数が百万単位に膨らむと乗り換えが膨大になる
           (sfen 6p1l/8k/9/5B3/6s1K/8L/9/9/9 b BSL2r4g2s4nl17p の13手検査の③9手目で確認)
         ・千日手で捨てた値を探し直すたびに閾値が1ずつしか伸びない
           (反則無制限で w05 を22手進めた69手の局面で確認)
       1+ε なら閾値が幾何級数的に伸びる。判定の正しさには影響しない */
    static inline dfpn_int next_threshold(const Node* node_p, dfpn_int x){
        if(x == DFPN_INF){
            return DFPN_INF;
        };
        (void)node_p;
        return dfpn_add(dfpn_inc(x), x / 4);
    };
    /* df-pn の子選択。最良の子と、その子に与える閾値・残り手数を返す */
    const Node* select_child(const Node* node_p, int budget, dfpn_int thpn, dfpn_int thdn, dfpn_int *child_thpn, dfpn_int *child_thdn, int *child_budget)const{
        assert(node_p->child_edges.size() != 0);
        const Node* best = node_p->child_edges[0].node;
        *child_budget = sub_budget(budget, edge_inc(node_p, node_p->child_edges[0]));
        dfpn_int cpn, cdn;
        int ct;
        if(node_p->is_or_node()){
            dfpn_int best_pn = DFPN_INF;
            dfpn_int second_pn = DFPN_INF;
            dfpn_int best_dn = 0;
            for(const Edge & e:node_p->child_edges){
                const int cb = sub_budget(budget, edge_inc(node_p, e));
                this->effective_value(e.node, cb, &cpn, &cdn, &ct);
                if(cpn < best_pn){
                    second_pn = best_pn;
                    best_pn = cpn;
                    best_dn = cdn;
                    best = e.node;
                    *child_budget = cb;
                }else if(cpn < second_pn){
                    second_pn = cpn;
                };
            };
            *child_thpn = dfpn_min(thpn, next_threshold(node_p, second_pn));
            if(thdn == DFPN_INF){
                *child_thdn = DFPN_INF;
            }else{
                *child_thdn = dfpn_add(thdn - node_p->dn, best_dn);
            };
        }else{
            dfpn_int best_dn = DFPN_INF;
            dfpn_int second_dn = DFPN_INF;
            dfpn_int best_pn = 0;
            for(const Edge & e:node_p->child_edges){
                const int cb = sub_budget(budget, edge_inc(node_p, e));
                this->effective_value(e.node, cb, &cpn, &cdn, &ct);
                if(cdn < best_dn){
                    second_dn = best_dn;
                    best_dn = cdn;
                    best_pn = cpn;
                    best = e.node;
                    *child_budget = cb;
                }else if(cdn < second_dn){
                    second_dn = cdn;
                };
            };
            *child_thdn = dfpn_min(thdn, next_threshold(node_p, second_dn));
            if(thpn == DFPN_INF){
                *child_thpn = DFPN_INF;
            }else{
                *child_thpn = dfpn_add(thpn - node_p->pn, best_pn);
            };
        };
        return best;
    };

    inline int path_enter(const Node* node_p){
        int depth = (int)this->path_stack.size();
        this->path_stack.push_back(node_p);
        this->path_depth[node_p] = depth;
        if((int)this->taint_list.size() <= depth){
            this->taint_list.resize(depth+1);
        };
        return depth;
    };
    /* 経路から外れたら、この深さの千日手に依存していた値を捨てる。
       証明済み(pn == 0)の値は経路に依らないので残す。proof_k / disproof_b は経路に依らない事実なので触らない。 */
    inline void path_leave(const Node* node_p, int depth){
        this->path_stack.pop_back();
        this->path_depth.erase(node_p);
        for(const Node* p:this->taint_list[depth]){
            if(p->pn != 0){
                p->pn = 1;
                p->dn = 1;
            };
            p->taint_depth = NO_TAINT;
        };
        this->taint_list[depth].clear();
    };

    /* df-pn の MID。残り手数 budget のもとで、閾値 (thpn, thdn) を超えるまで最良の子を深さ優先で掘る */
    void mid(const Node* node_p, dfpn_int thpn, dfpn_int thdn, int budget){
        if(this->aborted){
            return;
        };
        /* 手数に依らない終端 */
        if(node_p->node_type == IS_W2_NODE && node_p->white_boards2.mated()){
            node_p->proof_k = 0;
            node_p->pn = 0;
            node_p->dn = DFPN_INF;
            node_p->taint_depth = NO_TAINT;
            return;
        };
        if(node_p->node_type == IS_B_NODE && node_p->black_boards.legal_moves_set_in_problem().size() == 0){
            node_p->disproof_b = PLY_UNLIMITED;
            node_p->pn = DFPN_INF;
            node_p->dn = 0;
            node_p->taint_depth = NO_TAINT;
            return;
        };
        /* 既に決着している(千日手に依存する不詰もこの経路では有効) */
        if(this->proved(node_p, budget) || this->disproved(node_p, budget)){
            return;
        };
        if(!(node_p->expanded)){
            node_p->expand(&(this->all_boards), &(this->all_nodes));
            this->expansions += 1;
        };
        if(this->depth_limit && this->depth_limit <= (int)this->path_stack.size()){
            this->aborted = true;
            return;
        };
        int depth = this->path_enter(node_p);
        this->update(node_p, depth, budget);
        while(node_p->pn < thpn && node_p->dn < thdn){
            this->iterations += 1;
            if(this->node_limit && this->node_limit < (unsigned long long)this->all_nodes.size()){
                this->aborted = true;
                break;
            };
            if(this->iteration_limit && this->iteration_limit < this->iterations){
                this->aborted = true;
                break;
            };
            dfpn_int child_thpn = DFPN_INF;
            dfpn_int child_thdn = DFPN_INF;
            int child_budget = budget;
            const Node* child_p = this->select_child(node_p, budget, thpn, thdn, &child_thpn, &child_thdn, &child_budget);
            this->mid(child_p, child_thpn, child_thdn, child_budget);
            if(this->aborted){
                break;
            };
            this->update(node_p, depth, budget);
        };
        this->path_leave(node_p, depth);
    };

    /* 残り手数 budget で node_p を調べる(PLY_UNLIMITED で手数無制限) */
    void search(const Node* node_p, int budget){
        this->mid(node_p, DFPN_INF, DFPN_INF, budget);
    };
    /* 手数無制限の探索(従来の名前) */
    void mid_unlimited(const Node* node_p, dfpn_int thpn, dfpn_int thdn){
        this->mid(node_p, thpn, thdn, PLY_UNLIMITED);
    };

    /* ---------------- 証明木からの手順復元 ---------------- */
    /* 詰手数(証明木の手数)。攻方は最短、審判・玉方は最長を取ったもの */
    int proof_mate_ply(const Node* node_p)const{
        if(node_p->node_type == IS_W2_NODE && node_p->white_boards2.mated()){
            return 0;
        };
        return (node_p->proof_k == PROOF_NONE) ? 0 : node_p->proof_k;
    };

    /* 攻方の手のうち、詰む手で詰手数が最短のもの */
    const Node* best_proved_child(const Node* node_p)const{
        const Node* best = NULL;
        int best_ply = PROOF_NONE;
        for(const Edge & e:node_p->child_edges){
            const int k = (e.node->node_type == IS_W2_NODE && e.node->white_boards2.mated()) ? 0 : e.node->proof_k;
            if(k < best_ply){
                best = e.node;
                best_ply = k;
            };
        };
        return best;
    };

    /* 手数の残りが最も長くなる枝だけを辿って、変化を 1 本だけ復元する。
       (全変化を並べると長手数・多変化で画面が溢れるため) */
    std::string longest_line(const Node* node_p)const{
        std::unordered_set<const Node*> visited;
        return this->longest_line_rec(node_p, &visited);
    };
    std::string longest_line_rec(const Node* node_p, std::unordered_set<const Node*> *visited)const{
        if(visited->count(node_p)){
            return u8"??"; /* 手数を使わない枝の巡回(反則の指し直しで同じ局面に戻る)の安全弁 */
        };
        visited->insert(node_p);
        if(node_p->node_type == IS_B_NODE){
            /* 攻方は詰みが最短になる手を選ぶ */
            const Node* best = this->best_proved_child(node_p);
            if(best == NULL){
                return u8"??";
            };
            std::string label = u8"??";
            for(const Edge & e:node_p->child_edges){
                if(e.node == best){
                    label = black_move_to_capitao(e.move, e.piece);
                    break;
                };
            };
            return label + this->longest_line_rec(best, visited);
        }else if(node_p->node_type == IS_W1_NODE){
            const Node* best = NULL;
            int best_ply = -1;
            std::string label = u8"";
            for(const Edge & e:node_p->child_edges){
                /* 反則を宣告されての指し直しは手数に数えない */
                const int v = this->proof_mate_ply(e.node) + edge_inc(node_p, e);
                if(best == NULL || best_ply < v){
                    best = e.node;
                    best_ply = v;
                    label = e.info.illegal ? u8"x " : (black_info_to_capitao(e.info.bi) + u8" ");
                };
            };
            if(best == NULL){
                return u8"??";
            };
            return label + this->longest_line_rec(best, visited);
        }else{
            if(node_p->white_boards2.mated()){
                return u8"詰";
            };
            const Node* best = NULL;
            int best_ply = -1;
            std::string label = u8"";
            for(const Edge & e:node_p->child_edges){
                const int v = this->proof_mate_ply(e.node) + 1;
                if(best == NULL || best_ply < v){
                    best = e.node;
                    best_ply = v;
                    label = white_info_to_capitao(e.info.wi) + u8" ";
                };
            };
            if(best == NULL){
                return u8"??";
            };
            return label + this->longest_line_rec(best, visited);
        };
    };
};

/* 根 root_p を残り手数 budget で調べた結果を result に書く */
inline void fill_result(DfpnSolver & solver, const Node* root_p, int budget, SolveResult & result, bool with_first_move){
    result.aborted = solver.aborted;
    result.root_pn = root_p->pn;
    result.root_dn = root_p->dn;
    result.node_count = solver.all_nodes.size();
    result.board_count = solver.all_boards.size();
    result.expansions = solver.expansions;
    result.iterations = solver.iterations;
    result.proved = solver.proved(root_p, budget);
    result.disproved = !result.proved && solver.disproved(root_p, budget);
    if(solver.aborted && !result.proved && !result.disproved){
        result.proved = false;
        result.disproved = false;
    };
    if(result.proved){
        result.mate_ply = solver.proof_mate_ply(root_p);
        result.line = solver.longest_line(root_p);
        if(with_first_move){
            const Node* best_p = solver.best_proved_child(root_p);
            for(const Edge & e:root_p->child_edges){
                if(e.node == best_p){
                    result.first_move = e.move;
                    result.first_piece = e.piece;
                    result.has_first_move = true;
                    break;
                };
            };
        };
    };
};

inline void log_result(const SolveResult & result, const std::string & limit_label){
    log_txt(u8"max_ply: "+limit_label+u8", ill: "+std::to_string(result.ill)+u8"\n");
    log_txt(u8"root pn: "+std::to_string(result.root_pn)+u8", dn: "+std::to_string(result.root_dn)+u8"\n");
    log_txt(u8"nodes: "+std::to_string(result.node_count)+u8", boards: "+std::to_string(result.board_count)+u8"\n");
    log_txt(u8"expansions: "+std::to_string(result.expansions)+u8", iterations: "+std::to_string(result.iterations)+u8"\n");
    if(result.proved){
        log_txt(u8"mate in "+std::to_string(result.mate_ply)+u8"\n");
        log_txt(u8"    "+result.line+u8"\n");
    }else if(result.disproved){
        log_txt(u8"no mate within the limit\n");
    }else{
        log_txt(u8"aborted\n");
    };
    log_txt(u8"\n");
};

/* 不正な初期局面(玉が無い / 初手前に既に王手)か */
inline bool invalid_black_root(board_type & on_board){
    unsigned char root_wk_pos = get_wk(&on_board);
    if(BOARD_END <= root_wk_pos || on_board[root_wk_pos] != W_KING){
        return true;
    };
    return is_check_wking(&on_board, root_wk_pos) != 0;
};

/* 手数制限 max_ply 手以内の詰みを df-pn で調べる */
SolveResult solve(board_type on_board, hand_type hand, int max_ply = DEFAULT_MAX_PLY, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.max_ply = max_ply;
    result.ill = ill;
    if(max_ply <= 0){
        result.disproved = true;
        return result;
    };
    /* 玉方に既に王手がかかっている局面は詰将棋として不正。
       そのまま探索すると攻方の王手生成が「玉を取る手」を作り、
       玉の居ない盤面で get_wk() が破綻するので先に弾く。 */
    if(invalid_black_root(on_board)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_root(on_board, hand, ill);
    solver.search(root_p, max_ply);
    fill_result(solver, root_p, max_ply, result, true);
    log_result(result, std::to_string(max_ply));
    return result;
};

/* 玉方の手番(王手が掛かっている)局面から詰むかを調べる。
   max_ply は玉方の手を含めた手数(偶数)、PLY_UNLIMITED なら手数制限なし */
SolveResult solve_white(board_type on_board, hand_type hand, int max_ply, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.max_ply = (max_ply == PLY_UNLIMITED) ? 0 : max_ply;
    result.ill = ill;
    unsigned char root_wk_pos = get_wk(&on_board);
    if(BOARD_END <= root_wk_pos || on_board[root_wk_pos] != W_KING || !is_check_wking(&on_board, root_wk_pos)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_white_root(on_board, hand, ill);
    solver.search(root_p, max_ply);
    fill_result(solver, root_p, max_ply, result, false);
    return result;
};

/* 玉方の手番の局面で、2手, 4手, ... と手数制限を伸ばして最短の詰みを求める(置換表は使い回す) */
SolveResult solve_white_iterative(board_type on_board, hand_type hand, int max_ply = DEFAULT_MAX_PLY, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.ill = ill;
    unsigned char root_wk_pos = get_wk(&on_board);
    if(BOARD_END <= root_wk_pos || on_board[root_wk_pos] != W_KING || !is_check_wking(&on_board, root_wk_pos)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_white_root(on_board, hand, ill);
    for(int ply = 2;ply <= max_ply;ply += 2){
        result = SolveResult();
        result.ill = ill;
        result.max_ply = ply;
        solver.search(root_p, ply);
        fill_result(solver, root_p, ply, result, false);
        if(result.proved || result.aborted){
            return result;
        };
    };
    return result;
};

/* 1手, 3手, 5手, ... と手数制限を伸ばして最短の詰みを求める(置換表は使い回す) */
SolveResult solve_iterative(board_type on_board, hand_type hand, int max_ply = DEFAULT_MAX_PLY, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.ill = ill;
    if(invalid_black_root(on_board)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_root(on_board, hand, ill);
    for(int ply = 1;ply <= max_ply;ply += 2){
        result = SolveResult();
        result.ill = ill;
        result.max_ply = ply;
        solver.search(root_p, ply);
        fill_result(solver, root_p, ply, result, true);
        if(result.proved || result.aborted){
            break;
        };
    };
    log_result(result, std::to_string(result.max_ply));
    return result;
};


/* 手数制限なしの df-pn で詰みを調べる(千日手は攻方の負け)。
   最短手数の詰みとは限らないので、mate_ply は見つかった証明木の手数。 */
SolveResult solve_unlimited(board_type on_board, hand_type hand, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.max_ply = 0;   /* 0 は手数制限なし */
    result.ill = ill;
    if(invalid_black_root(on_board)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_root(on_board, hand, ill);
    solver.search(root_p, PLY_UNLIMITED);
    fill_result(solver, root_p, PLY_UNLIMITED, result, true);
    log_result(result, u8"unlimited");
    return result;
};

/* ------------------------------------------------------------------
   初手の余詰検証

   解が見つかったあと、「解の初手以外の手でも詰むか」を手数制限なしの
   df-pn で調べる。手数を鍵から外しているので、詰む/詰まないの判定は
   打ち切り手数なしで決着する(千日手は攻方の負けとして扱う)。
   初手以外の余詰(同一初手からの別の詰め方)は調べない。
   ------------------------------------------------------------------ */

struct FirstMoveCheck{
    std::string label; /* 攻方の初手 */
    int mate_ply;      /* その初手で見つかった詰手数 */
};

struct CookResult{
    bool checked;                       /* 検証を実行したか */
    bool invalid;                       /* 不正な初期局面 */
    int ill;
    std::size_t first_move_count;       /* 攻方の初手の総数 */
    std::vector<FirstMoveCheck> cooks;  /* 詰みになった別の初手(余詰) */
    std::size_t no_mate_count;          /* 詰まないことを証明できた初手の数 */
    std::size_t unknown_count;          /* 打ち切りで決着しなかった初手の数 */
    bool aborted;
    std::size_t node_count;
    CookResult():
        checked(false), invalid(false), ill(0), first_move_count(0), cooks(),
        no_mate_count(0), unknown_count(0), aborted(false), node_count(0){};
};

/* ある初手に限定して、手数制限付き df-pn で最短の詰手数を求める。
   手数制限なしの探索が見つける詰みは最短とは限らないので、
   余詰の手数を表示するときはこちらで測り直す(upper 手までで必ず見つかる)。 */
int shortest_mate_ply_for_move(board_type on_board, hand_type hand, Move move, int ill, int upper, unsigned long long node_limit){
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_root(on_board, hand, ill);
    root_p->expand(&(solver.all_boards), &(solver.all_nodes));
    const Node* child_p = NULL;
    for(const Edge & e:root_p->child_edges){
        if(e.move == move){
            child_p = e.node;
            break;
        };
    };
    if(child_p == NULL){
        return upper;
    };
    /* 置換表は手数をまたいで使い回す。根を経路に載せて(根に戻るのは千日手) 1, 3, 5, ... 手で調べる */
    int root_depth = solver.path_enter(root_p);
    int found = upper;
    for(int ply = 1;ply <= upper;ply += 2){
        solver.search(child_p, ply);
        if(solver.aborted){
            break;
        };
        if(solver.proved(child_p, ply)){
            found = solver.proof_mate_ply(child_p);
            break;
        };
    };
    solver.path_leave(root_p, root_depth);
    return found;
};

/* stop_at_first_cook: 余詰が1つ見つかった時点で打ち切る(余詰の有無だけ知りたい逆算用)。
   このとき余詰の手数の測り直しもしない。 */
CookResult verify_first_moves(board_type on_board, hand_type hand, Move main_move, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT, bool stop_at_first_cook = false){
    CookResult result;
    result.ill = ill;
    unsigned char root_wk_pos = get_wk(&on_board);
    if(BOARD_END <= root_wk_pos || on_board[root_wk_pos] != W_KING){
        result.invalid = true;
        return result;
    };
    if(is_check_wking(&on_board, root_wk_pos)){
        result.invalid = true;
        return result;
    };
    DfpnSolver solver;
    solver.node_limit = node_limit;
    const Node* root_p = solver.make_root(on_board, hand, ill);
    root_p->expand(&(solver.all_boards), &(solver.all_nodes));
    result.first_move_count = root_p->child_edges.size();
    /* 初手の局面から根に戻るのも千日手なので、根を経路に載せたまま各初手を調べる */
    std::vector<Move> cooked_moves;
    int root_depth = solver.path_enter(root_p);
    for(const Edge & e:root_p->child_edges){
        if(e.move == main_move){
            continue;
        };
        const Node* child_p = e.node;
        solver.search(child_p, PLY_UNLIMITED);
        if(solver.aborted){
            result.aborted = true;
            break;
        };
        if(solver.proved(child_p, PLY_UNLIMITED)){
            FirstMoveCheck cook;
            cook.label = black_move_to_capitao(e.move, e.piece);
            cook.mate_ply = solver.proof_mate_ply(child_p);
            cooked_moves.push_back(e.move);
            result.cooks.push_back(cook);
            if(stop_at_first_cook){
                break;
            };
        }else if(solver.disproved(child_p, PLY_UNLIMITED)){
            result.no_mate_count += 1;
        }else{
            result.unknown_count += 1;
        };
    };
    if(result.aborted){
        result.unknown_count = (result.first_move_count - 1) - result.cooks.size() - result.no_mate_count;
    };
    solver.path_leave(root_p, root_depth);
    result.node_count = solver.all_nodes.size();
    /* 表示用に、見つかった余詰の手数を最短のものに測り直す */
    for(std::size_t i = 0;i < cooked_moves.size() && !stop_at_first_cook;i++){
        result.cooks[i].mate_ply = shortest_mate_ply_for_move(
            on_board, hand, cooked_moves[i], ill, result.cooks[i].mate_ply, node_limit);
    };
    result.checked = true;
    log_txt(u8"verify first moves (unlimited): "
            +std::to_string(result.cooks.size())+u8" cooks / "
            +std::to_string(result.first_move_count)+u8" first moves\n");
    for(const FirstMoveCheck & cook:result.cooks){
        log_txt(u8"    "+cook.label+u8" ("+std::to_string(cook.mate_ply)+u8")\n");
    };
    if(result.aborted){
        log_txt(u8"    aborted: "+std::to_string(result.unknown_count)+u8" first moves unknown\n");
    };
    log_txt(u8"\n");
    return result;
};

#endif
