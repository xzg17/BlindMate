#ifndef _SOLVER_HPP_
#define _SOLVER_HPP_

#include <string>
#include <unordered_map>
#include <vector>

#include "node.hpp"

/* ------------------------------------------------------------------
   df-pn による ついたて詰将棋の探索

   2種類の探索を持つ。
     ・手数制限付き df-pn (mid)          … 手数を鍵に含む。非巡回なので千日手を考えない
     ・手数制限なし df-pn (mid_unlimited)… 手数を鍵から外す。千日手(GHI)を扱う
   置換表(all_nodes)とノード表現は共通で、鍵に入る remain_ply が
   PLY_UNLIMITED かどうかだけが違う。

   [手数制限付き df-pn]

   ・OR節点  : Bノード  (攻方がどの手を試すか)
   ・AND節点 : W1ノード (審判の応答: 反則 / 何を取ったか)
               W2ノード (玉方の応手と、そこで攻方に伝えられる情報)
   ・手数は盤上で実際に指された手だけを数える。
     反則を宣告されての指し直しは手数に数えず、反則回数 ill だけを消費する。
   ・残り手数が 0 になった Bノード / 詰んでいない残り0の W2ノードは
     「不詰」の終端として扱う(pn = INF, dn = 0)。
   ・手数制限を鍵に含めるので探索グラフは非巡回になり、
     千日手(GHI)対策の経路チェックは不要。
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

    const Node* make_root(board_type on_board, hand_type hand, int ill, int max_ply){
        unsigned char wk_pos = get_wk(&on_board);
        ConstBoard start_board(on_board, hand, wk_pos, true, true);
        const ConstBoard* start_board_p = &(*(this->all_boards.insert(start_board).first));
        boards_type boards;
        boards.insert(start_board_p);
        return this->store(Node(boards, ill, max_ply));
    };

    /* 玉方の手番(攻方の王手が掛かっている)局面を根にする。攻方はこの局面だと知っている */
    const Node* make_white_root(board_type on_board, hand_type hand, int ill, int max_ply){
        unsigned char wk_pos = get_wk(&on_board);
        ConstBoard start_board(on_board, hand, wk_pos, true, false);
        const ConstBoard* start_board_p = &(*(this->all_boards.insert(start_board).first));
        boards_type boards;
        boards.insert(start_board_p);
        return this->store(Node(boards, ill, max_ply, &(this->all_boards)));
    };

    /* df-pn の MID。閾値 (thpn, thdn) を超えるまで最良の子を深さ優先で掘る。 */
    void mid(const Node* node_p, dfpn_int thpn, dfpn_int thdn){
        if(this->aborted){
            return;
        };
        if(node_p->is_terminal()){
            node_p->set_terminal_value();
            return;
        };
        if(!(node_p->expanded)){
            node_p->expand(&(this->all_boards), &(this->all_nodes));
            this->expansions += 1;
            node_p->update();
        };
        while(node_p->pn < thpn && node_p->dn < thdn){
            this->iterations += 1;
            if(this->node_limit && this->node_limit < (unsigned long long)this->all_nodes.size()){
                this->aborted = true;
                return;
            };
            if(this->iteration_limit && this->iteration_limit < this->iterations){
                this->aborted = true;
                return;
            };
            dfpn_int child_thpn = DFPN_INF;
            dfpn_int child_thdn = DFPN_INF;
            const Node* child_p = node_p->select_child(thpn, thdn, &child_thpn, &child_thdn);
            this->mid(child_p, child_thpn, child_thdn);
            if(this->aborted){
                return;
            };
            node_p->update();
        };
    };

    /* ------------------------------------------------------------------
       手数制限なし df-pn (千日手 / GHI 対応)

       ノードの鍵から手数が消える(remain_ply が常に PLY_UNLIMITED)ので、
       同じ局面は何手目に現れても同じノードになり、探索グラフは巡回しうる。
       攻方は王手を掛け続けるので、局面が経路上で再現したら
       連続王手の千日手 = 攻方の負け (pn = INF, dn = 0) として扱う。

       この「千日手だから不詰」という値は経路に依存するので、そのまま置換表に
       残すと別の経路で誤った不詰(GHI)を引き起こす。そこで
         ・千日手を根拠に含む値には、根拠となった祖先の深さ taint_depth を付ける
         ・その祖先が経路から外れた時点で、証明済み(pn == 0)でない値は捨てる
       ことで、値が有効な間だけ再利用する。
       自分自身への千日手(taint == 自分の深さ)は、どの経路から来ても成り立つので
       依存として記録しない。
       千日手の値は pn を大きく dn を小さくする方向にしか働かないので、
       詰みの証明(pn == 0)は経路に依存しない。よって証明済みの値は書き換えない。
       ------------------------------------------------------------------ */
    std::vector<const Node*> path_stack;                 /* 現在の経路 */
    std::unordered_map<const Node*, int> path_depth;     /* 経路上のノード -> 深さ */
    std::vector<std::vector<const Node*> > taint_list;   /* 深さ -> そこに依存する値を持つノード */
    int depth_limit; /* 経路長の安全弁(0 で無制限) */

    /* 子の値。経路上のノード(千日手)は攻方の負けとして扱う。
       この値は経路に依存するのでノードには書き込まない。 */
    inline void effective_value(const Node* child_p, dfpn_int *pn, dfpn_int *dn, int *taint)const{
        std::unordered_map<const Node*, int>::const_iterator it = this->path_depth.find(child_p);
        if(it != this->path_depth.end()){
            *pn = DFPN_INF;
            *dn = 0;
            *taint = it->second;
            return;
        };
        *pn = child_p->pn;
        *dn = child_p->dn;
        *taint = child_p->taint_depth;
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
    void update_unlimited(const Node* node_p, int depth){
        if(!(node_p->expanded)){
            return;
        };
        if(node_p->pn == 0){
            /* 証明済みの値は経路に依らないので固定する */
            return;
        };
        int taint = NO_TAINT;
        dfpn_int pn_value = DFPN_INF;
        dfpn_int dn_value = 0;
        if(node_p->is_or_node()){
            /* OR節点(攻方の選択): pn = min, dn = sum */
            dfpn_int pn_min = DFPN_INF;
            dfpn_int dn_sum = 0;
            for(const Edge & e:node_p->child_edges){
                dfpn_int cpn, cdn;
                int ct;
                this->effective_value(e.node, &cpn, &cdn, &ct);
                if(cpn < pn_min){
                    pn_min = cpn;
                };
                dn_sum = dfpn_add(dn_sum, cdn);
                if(ct != depth && taint < ct){
                    taint = ct;
                };
            };
            pn_value = pn_min;
            dn_value = dn_sum;
        }else{
            /* AND節点(審判の応答 / 玉方の応手): pn = sum, dn = min */
            dfpn_int pn_sum = 0;
            dfpn_int dn_min = DFPN_INF;
            for(const Edge & e:node_p->child_edges){
                dfpn_int cpn, cdn;
                int ct;
                this->effective_value(e.node, &cpn, &cdn, &ct);
                pn_sum = dfpn_add(pn_sum, cpn);
                if(cdn < dn_min){
                    dn_min = cdn;
                };
                if(ct != depth && taint < ct){
                    taint = ct;
                };
            };
            pn_value = pn_sum;
            dn_value = dn_min;
        };
        node_p->pn = pn_value;
        node_p->dn = dn_value;
        this->raise_taint(node_p, taint);
    };

    const Node* select_child_unlimited(const Node* node_p, dfpn_int thpn, dfpn_int thdn, dfpn_int *child_thpn, dfpn_int *child_thdn)const{
        assert(node_p->child_edges.size() != 0);
        const Node* best = node_p->child_edges[0].node;
        dfpn_int cpn, cdn;
        int ct;
        if(node_p->is_or_node()){
            dfpn_int best_pn = DFPN_INF;
            dfpn_int second_pn = DFPN_INF;
            dfpn_int best_dn = 0;
            for(const Edge & e:node_p->child_edges){
                this->effective_value(e.node, &cpn, &cdn, &ct);
                if(cpn < best_pn){
                    second_pn = best_pn;
                    best_pn = cpn;
                    best_dn = cdn;
                    best = e.node;
                }else if(cpn < second_pn){
                    second_pn = cpn;
                };
            };
            *child_thpn = dfpn_min(thpn, dfpn_inc(second_pn));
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
                this->effective_value(e.node, &cpn, &cdn, &ct);
                if(cdn < best_dn){
                    second_dn = best_dn;
                    best_dn = cdn;
                    best_pn = cpn;
                    best = e.node;
                }else if(cdn < second_dn){
                    second_dn = cdn;
                };
            };
            *child_thdn = dfpn_min(thdn, dfpn_inc(second_dn));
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
       証明済み(pn == 0)の値は経路に依らないので残す。 */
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

    void mid_unlimited(const Node* node_p, dfpn_int thpn, dfpn_int thdn){
        if(this->aborted){
            return;
        };
        if(node_p->is_terminal()){
            node_p->set_terminal_value();
            return;
        };
        if(node_p->pn == 0 || node_p->dn == 0){
            /* 既に決着している(不詰の値もこの経路では有効) */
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
        this->update_unlimited(node_p, depth);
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
            const Node* child_p = this->select_child_unlimited(node_p, thpn, thdn, &child_thpn, &child_thdn);
            this->mid_unlimited(child_p, child_thpn, child_thdn);
            if(this->aborted){
                break;
            };
            this->update_unlimited(node_p, depth);
        };
        this->path_leave(node_p, depth);
    };

    /* ---------------- 証明木からの手順復元 ---------------- */
    std::unordered_map<const Node*, int> mate_ply_memo;

    int proof_mate_ply(const Node* node_p){
        auto it = this->mate_ply_memo.find(node_p);
        if(it != this->mate_ply_memo.end()){
            return it->second;
        };
        int value = 0;
        if(node_p->node_type == IS_W2_NODE){
            if(node_p->is_black_win()){
                value = 0;
            }else{
                /* 玉方の応手はすべて詰んでいなければならない(最長を取る) */
                for(const Edge & e:node_p->child_edges){
                    int v = this->proof_mate_ply(e.node) + 1;
                    if(value < v){
                        value = v;
                    };
                };
            };
        }else if(node_p->node_type == IS_W1_NODE){
            for(const Edge & e:node_p->child_edges){
                /* 攻方の手が成立した枝だけ1手として数える(反則の指し直しは数えない) */
                int v = this->proof_mate_ply(e.node) + ((e.node->node_type == IS_W2_NODE) ? 1 : 0);
                if(value < v){
                    value = v;
                };
            };
        }else{
            /* 攻方は詰む手のうち最短のものを選ぶ */
            value = -1;
            for(const Edge & e:node_p->child_edges){
                if(e.node->pn != 0){
                    continue;
                };
                int v = this->proof_mate_ply(e.node);
                if(value < 0 || v < value){
                    value = v;
                };
            };
            if(value < 0){
                value = 0;
            };
        };
        this->mate_ply_memo[node_p] = value;
        return value;
    };

    const Node* best_proved_child(const Node* node_p){
        const Node* best = NULL;
        int best_ply = 0;
        for(const Edge & e:node_p->child_edges){
            if(e.node->pn != 0){
                continue;
            };
            int v = this->proof_mate_ply(e.node);
            if(best == NULL || v < best_ply){
                best = e.node;
                best_ply = v;
            };
        };
        return best;
    };

    /* 手数の残りが最も長くなる枝だけを辿って、変化を 1 本だけ復元する。
       (全変化を並べると長手数・多変化で画面が溢れるため) */
    std::string longest_line(const Node* node_p){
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
            return label + this->longest_line(best);
        }else if(node_p->node_type == IS_W1_NODE){
            const Node* best = NULL;
            int best_ply = 0;
            std::string label = u8"";
            for(const Edge & e:node_p->child_edges){
                /* 反則を宣告されての指し直しは手数に数えない */
                int v = this->proof_mate_ply(e.node) + ((e.node->node_type == IS_W2_NODE) ? 1 : 0);
                if(best == NULL || best_ply < v){
                    best = e.node;
                    best_ply = v;
                    label = e.info.illegal ? u8"x " : (black_info_to_capitao(e.info.bi) + u8" ");
                };
            };
            if(best == NULL){
                return u8"??";
            };
            return label + this->longest_line(best);
        }else{
            if(node_p->is_black_win()){
                return u8"詰";
            };
            const Node* best = NULL;
            int best_ply = 0;
            std::string label = u8"";
            for(const Edge & e:node_p->child_edges){
                int v = this->proof_mate_ply(e.node) + 1;
                if(best == NULL || best_ply < v){
                    best = e.node;
                    best_ply = v;
                    label = white_info_to_capitao(e.info.wi) + u8" ";
                };
            };
            if(best == NULL){
                return u8"??";
            };
            return label + this->longest_line(best);
        };
    };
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
    const Node* root_p = solver.make_root(on_board, hand, ill, max_ply);
    solver.mid(root_p, DFPN_INF, DFPN_INF);

    result.aborted = solver.aborted;
    result.root_pn = root_p->pn;
    result.root_dn = root_p->dn;
    result.node_count = solver.all_nodes.size();
    result.board_count = solver.all_boards.size();
    result.expansions = solver.expansions;
    result.iterations = solver.iterations;
    if(!(solver.aborted)){
        result.proved = (root_p->pn == 0);
        result.disproved = (root_p->dn == 0);
    };
    if(result.proved){
        result.mate_ply = solver.proof_mate_ply(root_p);
        result.line = solver.longest_line(root_p);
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
    log_txt(u8"max_ply: "+std::to_string(max_ply)+u8", ill: "+std::to_string(ill)+u8"\n");
    log_txt(u8"root pn: "+std::to_string(root_p->pn)+u8", dn: "+std::to_string(root_p->dn)+u8"\n");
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
    const Node* root_p = solver.make_white_root(on_board, hand, ill, max_ply);
    if(max_ply == PLY_UNLIMITED){
        solver.mid_unlimited(root_p, DFPN_INF, DFPN_INF);
    }else{
        solver.mid(root_p, DFPN_INF, DFPN_INF);
    };
    result.aborted = solver.aborted;
    result.root_pn = root_p->pn;
    result.root_dn = root_p->dn;
    result.node_count = solver.all_nodes.size();
    result.board_count = solver.all_boards.size();
    result.expansions = solver.expansions;
    result.iterations = solver.iterations;
    if(!(solver.aborted)){
        result.proved = (root_p->pn == 0);
        result.disproved = (root_p->dn == 0);
    };
    if(result.proved){
        result.mate_ply = solver.proof_mate_ply(root_p);
        result.line = solver.longest_line(root_p);
    };
    return result;
};

/* 玉方の手番の局面で、2手, 4手, ... と手数制限を伸ばして最短の詰みを求める */
SolveResult solve_white_iterative(board_type on_board, hand_type hand, int max_ply = DEFAULT_MAX_PLY, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult last;
    for(int ply = 2;ply <= max_ply;ply += 2){
        last = solve_white(on_board, hand, ply, ill, node_limit);
        if(last.proved || last.aborted || last.invalid){
            return last;
        };
    };
    return last;
};

/* 1手, 3手, 5手, ... と手数制限を伸ばして最短の詰みを求める */
SolveResult solve_iterative(board_type on_board, hand_type hand, int max_ply = DEFAULT_MAX_PLY, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult last;
    for(int ply = 1;ply <= max_ply;ply += 2){
        last = solve(on_board, hand, ply, ill, node_limit);
        if(last.proved || last.aborted || last.invalid){
            return last;
        };
    };
    return last;
};


/* 手数制限なしの df-pn で詰みを調べる(千日手は攻方の負け)。
   最短手数の詰みとは限らないので、mate_ply は見つかった証明木の手数。 */
SolveResult solve_unlimited(board_type on_board, hand_type hand, int ill = DEFAULT_ILL, unsigned long long node_limit = DEFAULT_NODE_LIMIT){
    SolveResult result;
    result.max_ply = 0;   /* 0 は手数制限なし */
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
    const Node* root_p = solver.make_root(on_board, hand, ill, PLY_UNLIMITED);
    solver.mid_unlimited(root_p, DFPN_INF, DFPN_INF);

    result.aborted = solver.aborted;
    result.root_pn = root_p->pn;
    result.root_dn = root_p->dn;
    result.node_count = solver.all_nodes.size();
    result.board_count = solver.all_boards.size();
    result.expansions = solver.expansions;
    result.iterations = solver.iterations;
    if(!(solver.aborted)){
        result.proved = (root_p->pn == 0);
        result.disproved = (root_p->dn == 0);
    };
    if(result.proved){
        result.mate_ply = solver.proof_mate_ply(root_p);
        result.line = solver.longest_line(root_p);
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
    log_txt(u8"max_ply: unlimited, ill: "+std::to_string(ill)+u8"\n");
    log_txt(u8"root pn: "+std::to_string(root_p->pn)+u8", dn: "+std::to_string(root_p->dn)+u8"\n");
    log_txt(u8"nodes: "+std::to_string(result.node_count)+u8", boards: "+std::to_string(result.board_count)+u8"\n");
    log_txt(u8"expansions: "+std::to_string(result.expansions)+u8", iterations: "+std::to_string(result.iterations)+u8"\n");
    if(result.proved){
        log_txt(u8"mate in "+std::to_string(result.mate_ply)+u8"\n");
        log_txt(u8"    "+result.line+u8"\n");
    }else if(result.disproved){
        log_txt(u8"no mate\n");
    }else{
        log_txt(u8"aborted\n");
    };
    log_txt(u8"\n");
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
    for(int ply = 1;ply <= upper;ply += 2){
        DfpnSolver solver;
        solver.node_limit = node_limit;
        const Node* root_p = solver.make_root(on_board, hand, ill, ply);
        root_p->expand(&(solver.all_boards), &(solver.all_nodes));
        const Node* child_p = NULL;
        for(const Edge & e:root_p->child_edges){
            if(e.move == move){
                child_p = e.node;
                break;
            };
        };
        if(child_p == NULL){
            break;
        };
        solver.mid(child_p, DFPN_INF, DFPN_INF);
        if(solver.aborted){
            break;
        };
        if(child_p->pn == 0){
            return solver.proof_mate_ply(child_p);
        };
    };
    return upper;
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
    const Node* root_p = solver.make_root(on_board, hand, ill, PLY_UNLIMITED);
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
        solver.mid_unlimited(child_p, DFPN_INF, DFPN_INF);
        if(solver.aborted){
            result.aborted = true;
            break;
        };
        if(child_p->pn == 0){
            FirstMoveCheck cook;
            cook.label = black_move_to_capitao(e.move, e.piece);
            cook.mate_ply = solver.proof_mate_ply(child_p);
            cooked_moves.push_back(e.move);
            result.cooks.push_back(cook);
            if(stop_at_first_cook){
                break;
            };
        }else if(child_p->dn == 0){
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
