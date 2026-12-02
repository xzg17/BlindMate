#ifndef _VERIFY_HPP_
#define _VERIFY_HPP_

/* ------------------------------------------------------------------
   指定手数の作の完全性検査 (bmc_verify と TUI で共有)

     ① N 手以内で詰む(手数制限付き df-pn)
     ② N-2 手以内では詰まない(手数制限付き df-pn)
     ③ 作意に沿って、攻方の各手番で作意以外の手(反則になる手も含む)が詰まない(手数制限なし df-pn)

   N が奇数なら攻方の手番、偶数なら玉方の手番(攻方の王手が掛かっている)の局面として調べる。
   N = 0 なら最短手数を求めて N とする(手番は王手が掛かっているかで決める)。

   作意の文字列(「▲93桂<85 △71玉<82 …」の形式)を与えると、その範囲は作意どおりに進める。
   作意の文字列が尽きた後は、手数制限付き df-pn で最短手数を確かめながら、
   攻方は残り手数ちょうどで詰む手、玉方は残り手数を最も長くする応手(最長の抵抗)を選ぶ。
   玉方の応手が攻方に区別できず手数でも見分けられないときは、順に試して残り手数どおりに進む方を作意とする。
   実際の盤面を1つ持って進め、攻方の手が実際の盤面で反則なら反則宣告の枝へ進む。
   調べるのは作意の手順の上だけで、作意以外の変化の中の余詰は見ない。
   verify_until > 0 なら、③は verify_until 手目までの攻方の手番だけ調べる。
   ------------------------------------------------------------------ */
#include <functional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include <unordered_set>

#include "solver.hpp"

/* 局面を sfen の文字列にする */
inline std::string to_sfen(const board_type & board, const hand_type & hand, bool black_turn){
    static const char *names[31] = {
        "", "P", "L", "N", "S", "B", "R", "G", "K", "+P", "+L", "+N", "+S", "+B", "+R", "", "",
        "p", "l", "n", "s", "b", "r", "g", "k", "+p", "+l", "+n", "+s", "+b", "+r"
    };
    std::string s = "";
    for(int r = 0;r < 9;r++){
        if(r){
            s += "/";
        };
        int blank = 0;
        for(int c = 0;c < 9;c++){
            unsigned char p = board[BOARD_START + r*10 + c];
            if(p == EMPTY){
                blank += 1;
                continue;
            };
            if(blank){
                s += std::to_string(blank);
                blank = 0;
            };
            s += names[p];
        };
        if(blank){
            s += std::to_string(blank);
        };
    };
    s += black_turn ? " b " : " w ";
    const char *hand_chars = "RBGSNLPrbgsnlp";
    std::string h = "";
    for(int i = 0;i < 14;i++){
        if(hand[i] == 0){
            continue;
        };
        if(1 < hand[i]){
            h += std::to_string((int)hand[i]);
        };
        h += hand_chars[i];
    };
    s += (h == "") ? "-" : h;
    return s + " 1";
};


struct VerifyReport{
    bool invalid;                     /* 局面が不正(玉が無い、手番と王手の有無が合わない など) */
    std::string error;
    bool white_first;                 /* 玉方の手番から始まる(偶数手) */
    int mate_ply;                     /* 調べた手数 N */
    bool found_shortest;              /* N = 0 から最短手数を求めた */
    bool mate_within;                 /* ① */
    bool no_mate_within_n2;           /* ② */
    int shorter_ply;                  /* ② に反して短く詰む場合の最短手数 */
    std::string shorter_line;
    bool walked;                      /* ③ を最後まで行えた */
    int cook_turns;                   /* ③ で作意以外にも詰む手があった手番の数 */
    std::vector<std::string> lines;   /* ③ の手番ごとの表示 */
    std::vector<std::string> cook_lines; /* ③ のうち作意以外にも詰む手があった手番 */
    std::vector<std::string> notes;   /* 作意から外した玉方の応手(実際の盤面ではより短く詰むもの) */
    std::string main_line;            /* ③ でたどった作意 */
    bool complete;
    VerifyReport():
        invalid(false), error(""), white_first(false), mate_ply(0), found_shortest(false),
        mate_within(false), no_mate_within_n2(false), shorter_ply(0), shorter_line(""),
        walked(false), cook_turns(0), lines(), cook_lines(), notes(), main_line(""), complete(false){};
};

/* (board, hand) に手を指した後の局面 */
inline void verify_apply_move(const board_type & board, const hand_type & hand, bool turn, Move move,
                             board_type *out_board, hand_type *out_hand){
    board_type b = board;
    hand_type h = hand;
    ConstBoard cb(b, h, get_wk(&b), false, turn);
    ConstBoard next = cb.pushed_board(move, false);
    *out_board = next.board;
    *out_hand = next.hand;
};

inline bool verify_node_has_board(const Node* node_p, const board_type & board, const hand_type & hand){
    for(const ConstBoard* b:node_p->boards()){
        if(b->board == board && b->hand == hand){
            return true;
        };
    };
    return false;
};

/* 手の表記(攻方・玉方とも同じ形式) */
inline std::string verify_move_label(const board_type & board, Move move){
    unsigned char piece = (GET_MOVE_TYPE(move) == DROP) ? EMPTY : board[GET_MOVE_FROM(move)];
    return black_move_to_capitao(move, piece);
};

/* progress には ③ の進み具合(「k手目」など)を渡す。不要なら空の関数でよい */
VerifyReport run_verify(board_type board, hand_type hand, int mate_ply, int ill, int verify_until,
                      const std::vector<std::string> & line,
                      std::function<void(const std::string &)> progress){
    VerifyReport report;
    log_enabled = false;
    unsigned char wk = get_wk(&board);
    if(BOARD_END <= wk || board[wk] != W_KING){
        report.invalid = true;
        report.error = u8"玉方の玉がありません";
        return report;
    };
    bool in_check = is_check_wking(&board, wk);
    if(mate_ply == 0){
        report.white_first = in_check;
    }else{
        report.white_first = (mate_ply % 2 == 0);
    };
    if(report.white_first != in_check){
        report.invalid = true;
        report.error = report.white_first
            ? u8"偶数手は玉方の手番の局面(攻方の王手が掛かっている)で指定してください"
            : u8"奇数手は攻方の手番の局面(王手が掛かっていない)で指定してください";
        return report;
    };
    if(report.white_first){
        board_type b = board;
        hand_type h = hand;
        if(gen_white_evasions(&b, &h, wk).size() == 0){
            report.invalid = true;
            report.error = u8"既に詰んでいます";
            return report;
        };
    };
    auto solve_n = [&](int n)->SolveResult{
        return report.white_first ? solve_white(board, hand, n, ill, 0) : solve(board, hand, n, ill, 0);
    };

    /* N = 0: 最短手数を求めて N とする */
    if(mate_ply == 0){
        progress(u8"最短手数を探索中");
        SolveResult rs = report.white_first ? solve_white_iterative(board, hand, 998, ill, 0)
                                            : solve_iterative(board, hand, 999, ill, 0);
        if(!rs.proved){
            report.error = u8"999手以内で詰みません";
            return report;
        };
        mate_ply = rs.mate_ply;
        report.found_shortest = true;
    };
    report.mate_ply = mate_ply;

    /* ① ② */
    progress(u8"① " + std::to_string(mate_ply) + u8"手以内の詰みを探索中");
    SolveResult r1 = solve_n(mate_ply);
    report.mate_within = r1.proved;
    if(!r1.proved){
        return report;
    };
    int n2 = mate_ply - 2;
    if(report.found_shortest || n2 <= 0 || (report.white_first && n2 < 2)){
        report.no_mate_within_n2 = true;
    }else{
        progress(u8"② " + std::to_string(n2) + u8"手以内の不詰を確認中");
        SolveResult r2 = solve_n(n2);
        report.no_mate_within_n2 = !r2.proved;
        if(r2.proved){
            SolveResult rs = report.white_first ? solve_white_iterative(board, hand, n2, ill, 0)
                                                : solve_iterative(board, hand, n2, ill, 0);
            report.shorter_ply = rs.mate_ply;
            report.shorter_line = rs.line;
            return report;
        };
    };

    /* ③ 作意に沿った余詰の検査 */
    DfpnSolver solver;
    solver.node_limit = 0;
    std::vector<std::pair<const Node*, int> > entered;
    auto enter = [&](const Node* p){
        entered.push_back(std::make_pair(p, solver.path_enter(p)));
    };
    /* 1 詰む / 0 詰まない / -1 不明 */
    auto solve_child = [&](const Node* child_p)->int{
        if(solver.path_depth.count(child_p)){
            return 0;
        };
        solver.search(child_p, PLY_UNLIMITED);
        if(solver.proved(child_p, PLY_UNLIMITED)){
            return 1;
        };
        if(solver.disproved(child_p, PLY_UNLIMITED)){
            return 0;
        };
        return -1;
    };
    /* 候補局面を別のソルバの局面表に写す(ノードの局面は自分の局面表にある必要がある) */
    auto copy_boards = [](DfpnSolver *ls, const boards_type & boards)->boards_type{
        boards_type out;
        for(const ConstBoard* b:boards){
            out.insert(&(*(ls->all_boards.insert(*b).first)));
        };
        return out;
    };
    /* 手数制限付きの判定用のソルバ。置換表は手数をまたいで使い回せるので、検査を通して1つを使う
       (③の経路とは別にして、作意の経路上の局面を千日手として扱わない: 従来と同じ判定) */
    DfpnSolver lsolver;
    lsolver.node_limit = 0;
    /* 手数制限付きで、攻方の局面 boards で move を指して limit 手以内に詰むか */
    auto black_move_mates_within = [&](const boards_type & boards, int node_ill, Move move, int limit)->bool{
        DfpnSolver & ls = lsolver;
        const Node* b_p = ls.store(Node(copy_boards(&ls, boards), node_ill, PLY_UNLIMITED));
        b_p->expand(&(ls.all_boards), &(ls.all_nodes));
        for(const Edge & e:b_p->child_edges){
            if(e.move == move){
                /* 根(b_p)に戻るのは千日手。根を経路に載せて調べる */
                int d = ls.path_enter(b_p);
                ls.search(e.node, limit);
                ls.path_leave(b_p, d);
                return ls.proved(e.node, limit);
            };
        };
        return false;
    };
    /* 手数制限付きで、攻方の局面 boards が limit 手以内に詰むか */
    auto black_mates_within = [&](const boards_type & boards, int node_ill, int limit)->bool{
        if(limit <= 0){
            return false;
        };
        DfpnSolver & ls = lsolver;
        const Node* b_p = ls.store(Node(copy_boards(&ls, boards), node_ill, PLY_UNLIMITED));
        ls.search(b_p, limit);
        return ls.proved(b_p, limit);
    };

    std::vector<std::string> & out = report.lines;
    std::vector<std::string> & cook_out = report.cook_lines;
    std::vector<std::string> main_tokens;
    int cooks_found = 0;
    int short_total = 0; /* 最長の抵抗でない経路で見つかった、実際の総手数 */
    /* 作意を深さ優先でたどる。残り手数どおりに進めない枝は引き返す。
       out には成功した経路の表示だけを残す。 */
    std::function<bool(board_type, hand_type, const Node*, int, int, std::size_t, int)> walk_black;
    std::function<bool(board_type, hand_type, const Node*, int, int, std::size_t, int)> walk_white;

    walk_black = [&](board_type board, hand_type hand, const Node* node_p, int remain, int ply, std::size_t line_pos, int cooks)->bool{
        std::size_t out_mark = out.size();
        std::size_t cook_mark = cook_out.size();
        std::size_t main_mark = main_tokens.size();
        std::size_t enter_mark = entered.size();
        auto unwind = [&](){
            while(enter_mark < entered.size()){
                solver.path_leave(entered.back().first, entered.back().second);
                entered.pop_back();
            };
            out.resize(out_mark);
            cook_out.resize(cook_mark);
            main_tokens.resize(main_mark);
        };
        if(verify_until && verify_until < ply + 1){
            out.push_back(std::to_string(ply + 1) + u8"手目以降は検査しない (" + std::to_string(verify_until) + u8"手目まで)");
            cooks_found = cooks;
            return true;
        };
        progress(u8"③ " + std::to_string(ply + 1) + u8"手目 (残り" + std::to_string(remain) + u8"手) を検査中");
        /* 攻方の知っている候補局面が絞れた結果(反則で玉の位置が分かった場合など)、残り手数より短く詰むなら、
           この経路の玉方の応手は最長の抵抗ではない。実際の手数を求めて呼び出し元に知らせる */
        if(0 < ply && 3 <= remain && black_mates_within(node_p->boards(), node_p->ill, remain - 2)){
            int l = remain - 2;
            while(3 <= l && black_mates_within(node_p->boards(), node_p->ill, l - 2)){
                l -= 2;
            };
            short_total = ply + l;
            return false;
        };
        enter(node_p);
        node_p->expand(&(solver.all_boards), &(solver.all_nodes));
        std::vector<const Edge*> mates;
        int unknown = 0;
        for(const Edge & e:node_p->child_edges){
            int v = solve_child(e.node);
            if(v == 1){
                mates.push_back(&e);
            }else if(v < 0){
                unknown += 1;
            };
        };
        std::string want = "";
        if(line_pos < line.size() && line[line_pos].rfind(u8"▲", 0) == 0){
            want = line[line_pos].substr(std::string(u8"▲").size());
        };
        const Edge* chosen = NULL;
        for(const Edge* e:mates){
            if(want != "" && black_move_to_capitao(e->move, e->piece) == want){
                chosen = e;
            };
        };
        /* 作意の文字列が無ければ、残り手数ちょうどで詰む手を作意とする */
        std::vector<bool> exact(mates.size(), false);
        if(2 <= mates.size() || want == ""){
            for(std::size_t i = 0;i < mates.size();i++){
                exact[i] = black_move_mates_within(node_p->boards(), node_p->ill, mates[i]->move, remain);
                if(chosen == NULL && want == "" && exact[i]){
                    chosen = mates[i];
                };
            };
        };
        if(chosen == NULL){
            unwind();
            return false;
        };
        MoveList legal = gen_legal_moves(true, &board, &hand, get_wk(&board));
        std::ostringstream os;
        os << u8"[" << (ply + 1) << u8"手目 残り" << remain << u8"手] 候補局面 " << node_p->boards().size()
           << u8" / 攻方の手 " << node_p->child_edges.size() << u8" / 詰む手 " << mates.size();
        if(unknown){
            os << u8" / 不明 " << unknown;
        };
        os << " :";
        for(std::size_t i = 0;i < mates.size();i++){
            const Edge* e = mates[i];
            os << " " << (e == chosen ? "*" : "") << black_move_to_capitao(e->move, e->piece)
               << (legal.count(e->move) ? "" : "x");
            if(2 <= mates.size()){
                os << (exact[i] ? u8"(同手数以内)" : u8"(より長い)");
            };
        };
        out.push_back(os.str());
        if(2 <= mates.size()){
            cooks += 1;
            cook_out.push_back(os.str());
        };
        main_tokens.push_back(u8"▲" + black_move_to_capitao(chosen->move, chosen->piece)
                              + (legal.count(chosen->move) ? "" : "x"));
        const Node* w1_p = chosen->node;
        enter(w1_p);
        w1_p->expand(&(solver.all_boards), &(solver.all_nodes));
        if(!legal.count(chosen->move)){
            /* 実際の盤面では反則。反則宣告の枝へ(盤面も残り手数もそのまま) */
            for(const Edge & e:w1_p->child_edges){
                if(e.info.illegal && verify_node_has_board(e.node, board, hand)){
                    if(walk_black(board, hand, e.node, remain, ply, line_pos, cooks)){
                        return true;
                    };
                };
            };
            unwind();
            return false;
        };
        if(want != "" && black_move_to_capitao(chosen->move, chosen->piece) == want){
            line_pos += 1;
        };
        board_type nb;
        hand_type nh;
        verify_apply_move(board, hand, true, chosen->move, &nb, &nh);
        const Node* w2_p = NULL;
        for(const Edge & e:w1_p->child_edges){
            if(!(e.info.illegal) && verify_node_has_board(e.node, nb, nh)){
                w2_p = e.node;
            };
        };
        if(w2_p == NULL){
            unwind();
            return false;
        };
        if(w2_p->is_black_win()){
            /* 残り手数を使い切って詰んだときだけ作意 */
            if(remain - 1 != 0){
                unwind();
                return false;
            };
            cooks_found = cooks;
            out.push_back(std::to_string(ply + 1) + u8"手で詰み");
            return true;
        };
        if(walk_white(nb, nh, w2_p, remain - 1, ply + 1, line_pos, cooks)){
            return true;
        };
        unwind();
        return false;
    };

    /* 玉方の手番: 作意の文字列どおりの応手、無ければ最長の抵抗になる応手を順に試す */
    walk_white = [&](board_type nb, hand_type nh, const Node* w2_p, int remain, int ply, std::size_t line_pos, int cooks)->bool{
        std::size_t out_mark = out.size();
        std::size_t main_mark = main_tokens.size();
        std::size_t enter_mark = entered.size();
        enter(w2_p);
        w2_p->expand(&(solver.all_boards), &(solver.all_nodes));
        std::string wwant = "";
        if(line_pos < line.size() && line[line_pos].rfind(u8"△", 0) == 0){
            wwant = line[line_pos].substr(std::string(u8"△").size());
        };
        MoveList replies = gen_white_evasions(&nb, &nh, get_wk(&nb));
        std::unordered_map<const Node*, bool> longest_memo;
        std::vector<std::pair<Move, const Node*> > candidates;
        for(const Move & m:replies){
            board_type rb;
            hand_type rh;
            verify_apply_move(nb, nh, false, m, &rb, &rh);
            const Node* group_p = NULL;
            for(const Edge & e:w2_p->child_edges){
                if(verify_node_has_board(e.node, rb, rh)){
                    group_p = e.node;
                };
            };
            if(group_p == NULL){
                continue;
            };
            bool ok;
            if(wwant != ""){
                ok = (verify_move_label(nb, m) == wwant);
            }else{
                /* 応手の後に残り remain-1 手ちょうど掛かる組が最長の抵抗(それより短く詰めば違う) */
                if(!longest_memo.count(group_p)){
                    longest_memo[group_p] = !black_mates_within(group_p->boards(), group_p->ill, remain - 3);
                };
                ok = longest_memo[group_p];
            };
            if(ok){
                candidates.push_back(std::make_pair(m, group_p));
            };
        };
        std::size_t line_next = line_pos + ((wwant != "") ? 1 : 0);
        for(const std::pair<Move, const Node*> & c:candidates){
            std::string head = u8"    △" + verify_move_label(nb, c.first);
            if(2 <= candidates.size()){
                head += u8"  (同じ長さに見える応手 " + std::to_string(candidates.size()) + u8"通り:";
                for(const std::pair<Move, const Node*> & d:candidates){
                    head += " " + verify_move_label(nb, d.first);
                };
                head += ")";
            };
            out.push_back(head);
            main_tokens.push_back(u8"△" + verify_move_label(nb, c.first));
            board_type rb;
            hand_type rh;
            verify_apply_move(nb, nh, false, c.first, &rb, &rh);
            short_total = 0;
            if(walk_black(rb, rh, c.second, remain - 1, ply + 1, line_next, cooks)){
                return true;
            };
            if(short_total){
                report.notes.push_back(std::to_string(ply + 1) + u8"手目 △" + verify_move_label(nb, c.first)
                                       + u8": この応手の後は実際の盤面では計" + std::to_string(short_total)
                                       + u8"手で詰むので、最長の抵抗ではない");
                short_total = 0;
            };
            out.pop_back();
            main_tokens.pop_back();
        };
        while(enter_mark < entered.size()){
            solver.path_leave(entered.back().first, entered.back().second);
            entered.pop_back();
        };
        out.resize(out_mark);
        main_tokens.resize(main_mark);
        return false;
    };

    bool ok;
    if(report.white_first){
        const Node* root_p = solver.make_white_root(board, hand, ill, PLY_UNLIMITED);
        ok = walk_white(board, hand, root_p, mate_ply, 0, 0, 0);
    }else{
        const Node* root_p = solver.make_root(board, hand, ill, PLY_UNLIMITED);
        ok = walk_black(board, hand, root_p, mate_ply, 0, 0, 0);
    };
    report.walked = ok;
    report.cook_turns = cooks_found;
    for(const std::string & t:main_tokens){
        if(report.main_line != ""){
            report.main_line += " ";
        };
        report.main_line += t;
    };
    report.complete = ok && report.mate_within && report.no_mate_within_n2 && cooks_found == 0;
    return report;
};

#endif
