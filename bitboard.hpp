#ifndef _BITBOARD_HPP_
#define _BITBOARD_HPP_
/* ------------------------------------------------------------------
   ビットボードによる指し手生成

   盤の配列(board_type, 壁付き131マス)はそのまま局面の表現・ハッシュ・表示に使い、
   指し手生成のときだけ 81bit のビットボード(unsigned __int128)に読み替えて使う。
   生成する手の形(Move の from / to は壁付きの番号、打ちの from は B_ROOK など)と、
   成・不成、行き所、二歩、打歩詰、自玉への王手の扱いは enum_moves*.hpp の従来の生成と同じにしてある。

   ビットの番号: 段 r(0〜8, 1段目が0)、列 c(0〜8, 盤の配列と同じく9筋が0)で sq = 9*r + c。
   壁付きの番号とは w = BOARD_START + 10*r + c の関係。
   飛び駒の利きは方向ごとの半直線の表と、その上で最初に当たる駒(番号の小さい方向は最上位ビット、
   大きい方向は最下位ビット)から求める。

   参考: R. Grimbergen, "Using Bitboards for Move Generation in Shogi", ICGA Journal 30(1), 2007。
   王手生成で「その駒種で玉に利くマス」と「開き王手のマス」に行き先を絞る考え方は
   shtsume (https://github.com/hkijin/shtsume) / tsuitate-solver を参考にした(コードは独自実装)。
   ------------------------------------------------------------------ */

#include <cstdint>
#include "move.hpp"
#include "piece.hpp"

#if !USE_WALL
#error "bitboard.hpp は USE_WALL のときだけ対応"
#endif

typedef unsigned __int128 bb_t;

namespace bb{

static inline bb_t bit(int sq){ return ((bb_t)1) << sq; }
static inline int lsb(bb_t x){
    const uint64_t lo = (uint64_t)x;
    if(lo){ return __builtin_ctzll(lo); };
    return 64 + __builtin_ctzll((uint64_t)(x >> 64));
}
static inline int msb(bb_t x){
    const uint64_t hi = (uint64_t)(x >> 64);
    if(hi){ return 127 - __builtin_clzll(hi); };
    return 63 - __builtin_clzll((uint64_t)x);
}
static inline int pop_lsb(bb_t & x){ const int s = lsb(x); x &= x - 1; return s; }

static inline int w2s(int w){ const int d = w - BOARD_START; return 9 * (d / 10) + (d % 10); }
static inline int s2w(int s){ return BOARD_START + 10 * (s / 9) + (s % 9); }

/* 8方向: 0=北(段-1) 1=南 2=西(列-1) 3=東 4=北西 5=北東 6=南西 7=南東 */
static const int DR[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
static const int DC[8] = {0, 0, -1, 1, -1, 1, -1, 1};
/* 番号が増える向きの方向か(南・東・南西・南東) */
static const bool POSITIVE[8] = {false, true, false, true, false, false, true, true};

struct Tables{
    bb_t ray[8][81];
    bb_t step[31][81];   /* 駒の値(1〜30) -> 飛び以外の利き(飛び駒の1マス分も含む) */
    bb_t rank_le3, rank_ge7, rank_ge2, rank_ge3, rank_le8, rank_le7, all;
    bb_t file[9];
    Tables(){
        all = 0;
        for(int s = 0;s < 81;s++){ all |= bit(s); };
        for(int s = 0;s < 81;s++){
            const int r = s / 9, c = s % 9;
            for(int d = 0;d < 8;d++){
                bb_t x = 0;
                int rr = r + DR[d], cc = c + DC[d];
                while(0 <= rr && rr < 9 && 0 <= cc && cc < 9){
                    x |= bit(9 * rr + cc);
                    rr += DR[d];
                    cc += DC[d];
                };
                ray[d][s] = x;
            };
        };
        for(int p = 0;p < 31;p++){
            for(int s = 0;s < 81;s++){
                step[p][s] = 0;
            };
        };
        /* 先手(攻方)基準の相対方向 (dr, dc) の一覧。後手は dr を反転する */
        struct Rel{ int n; int dr[8]; int dc[8]; };
        const Rel pawn   = {1, {-1}, {0}};
        const Rel knight = {2, {-2, -2}, {-1, 1}};
        const Rel silver = {5, {-1, -1, -1, 1, 1}, {-1, 0, 1, -1, 1}};
        const Rel gold   = {6, {-1, -1, -1, 0, 0, 1}, {-1, 0, 1, -1, 1, 0}};
        const Rel king   = {8, {-1, -1, -1, 0, 0, 1, 1, 1}, {-1, 0, 1, -1, 1, -1, 0, 1}};
        const Rel orth   = {4, {-1, 1, 0, 0}, {0, 0, -1, 1}};
        const Rel diag   = {4, {-1, -1, 1, 1}, {-1, 1, -1, 1}};
        auto fill = [&](int piece, const Rel & rel, bool white){
            for(int s = 0;s < 81;s++){
                const int r = s / 9, c = s % 9;
                for(int k = 0;k < rel.n;k++){
                    const int rr = r + (white ? -rel.dr[k] : rel.dr[k]);
                    const int cc = c + rel.dc[k];
                    if(0 <= rr && rr < 9 && 0 <= cc && cc < 9){
                        step[piece][s] |= bit(9 * rr + cc);
                    };
                };
            };
        };
        for(int w = 0;w < 2;w++){
            const int off = w ? TURN_DIF : 0;
            fill(B_PAWN + off, pawn, w);
            fill(B_KNIGHT + off, knight, w);
            fill(B_SILVER + off, silver, w);
            fill(B_GOLD + off, gold, w);
            fill(B_KING + off, king, w);
            fill(BP_PAWN + off, gold, w);
            fill(BP_LANCE + off, gold, w);
            fill(BP_KNIGHT + off, gold, w);
            fill(BP_SILVER + off, gold, w);
            fill(BP_BISHOP + off, orth, w); /* 馬の1マス分(縦横) */
            fill(BP_ROOK + off, diag, w);   /* 龍の1マス分(斜め) */
        };
        rank_le3 = rank_ge7 = rank_ge2 = rank_ge3 = rank_le8 = rank_le7 = 0;
        for(int s = 0;s < 81;s++){
            const int r = s / 9;
            if(r <= 2){ rank_le3 |= bit(s); };
            if(r >= 6){ rank_ge7 |= bit(s); };
            if(r >= 1){ rank_ge2 |= bit(s); };
            if(r >= 2){ rank_ge3 |= bit(s); };
            if(r <= 7){ rank_le8 |= bit(s); };
            if(r <= 6){ rank_le7 |= bit(s); };
        };
        for(int c = 0;c < 9;c++){
            file[c] = 0;
            for(int r = 0;r < 9;r++){ file[c] |= bit(9 * r + c); };
        };
    };
};
static const Tables T;

static inline bb_t ray_attack(int d, int s, bb_t occ){
    const bb_t r = T.ray[d][s];
    const bb_t b = r & occ;
    if(!b){ return r; };
    const int f = POSITIVE[d] ? lsb(b) : msb(b);
    return r ^ T.ray[d][f];
}
static inline bb_t rook_attack(int s, bb_t occ){
    return ray_attack(0, s, occ) | ray_attack(1, s, occ) | ray_attack(2, s, occ) | ray_attack(3, s, occ);
}
static inline bb_t bishop_attack(int s, bb_t occ){
    return ray_attack(4, s, occ) | ray_attack(5, s, occ) | ray_attack(6, s, occ) | ray_attack(7, s, occ);
}
/* 駒の値 piece(1〜30)がマス s から利くマス */
static inline bb_t attack(int piece, int s, bb_t occ){
    switch(piece){
        case B_LANCE: return ray_attack(0, s, occ);
        case W_LANCE: return ray_attack(1, s, occ);
        case B_BISHOP: case W_BISHOP: return bishop_attack(s, occ);
        case B_ROOK: case W_ROOK: return rook_attack(s, occ);
        case BP_BISHOP: case WP_BISHOP: return bishop_attack(s, occ) | T.step[piece][s];
        case BP_ROOK: case WP_ROOK: return rook_attack(s, occ) | T.step[piece][s];
        default: return T.step[piece][s];
    };
}

/* 局面のビットボード表現 */
struct Pos{
    bb_t occ[2];        /* 0=先手(攻方) 1=後手(玉方) */
    bb_t pc[31];        /* 駒の値 -> その駒のいるマス */
    unsigned char sq[81];
    hand_type hand;
    int bk, wk;         /* 玉の位置(無ければ -1) */
    explicit Pos(const board_type & board, const hand_type & h){
        occ[0] = occ[1] = 0;
        for(int i = 0;i < 31;i++){ pc[i] = 0; };
        bk = wk = -1;
        hand = h;
        for(int s = 0;s < 81;s++){
            const unsigned char p = board[s2w(s)];
            sq[s] = p;
            if(p == EMPTY){ continue; };
            pc[p] |= bit(s);
            occ[IS_W(p) ? 1 : 0] |= bit(s);
            if(p == B_KING){ bk = s; };
            if(p == W_KING){ wk = s; };
        };
    };
    inline bb_t all()const{ return occ[0] | occ[1]; };
    /* マス s に color(0=先手,1=後手)の駒が利いているか */
    bool attacked(int s, int color)const{
        const bb_t o = all();
        const int off = color ? TURN_DIF : 0;
        const int opp = color ? 0 : TURN_DIF; /* 逆向きの利きを引くための相手側の駒の値 */
        if(T.step[B_PAWN + opp][s] & pc[B_PAWN + off]){ return true; };
        if(T.step[B_KNIGHT + opp][s] & pc[B_KNIGHT + off]){ return true; };
        if(T.step[B_SILVER + opp][s] & pc[B_SILVER + off]){ return true; };
        if(T.step[B_GOLD + opp][s] & (pc[B_GOLD + off] | pc[BP_PAWN + off] | pc[BP_LANCE + off] | pc[BP_KNIGHT + off] | pc[BP_SILVER + off])){ return true; };
        if(T.step[B_KING][s] & (pc[B_KING + off] | pc[BP_BISHOP + off] | pc[BP_ROOK + off])){ return true; };
        const bb_t rq = pc[B_ROOK + off] | pc[BP_ROOK + off];
        if(rq && (rook_attack(s, o) & rq)){ return true; };
        const bb_t bq = pc[B_BISHOP + off] | pc[BP_BISHOP + off];
        if(bq && (bishop_attack(s, o) & bq)){ return true; };
        if(pc[B_LANCE + off] && (ray_attack(color ? 0 : 1, s, o) & pc[B_LANCE + off])){ return true; };
        return false;
    };
    /* 着手(盤上の手)。戻すための取った駒を返す */
    inline unsigned char do_move(int from, int to, bool promote){
        const unsigned char p = sq[from];
        const unsigned char cap = sq[to];
        const int c = IS_W(p) ? 1 : 0;
        if(cap != EMPTY){
            pc[cap] &= ~bit(to);
            occ[1 - c] &= ~bit(to);
        };
        const unsigned char np = promote ? p + PROMOTE_DIF : p;
        pc[p] &= ~bit(from);
        pc[np] |= bit(to);
        occ[c] = (occ[c] & ~bit(from)) | bit(to);
        sq[from] = EMPTY;
        sq[to] = np;
        if(p == B_KING){ bk = to; };
        if(p == W_KING){ wk = to; };
        return cap;
    };
    inline void undo_move(int from, int to, bool promote, unsigned char cap){
        const unsigned char np = sq[to];
        const unsigned char p = promote ? np - PROMOTE_DIF : np;
        const int c = IS_W(p) ? 1 : 0;
        pc[np] &= ~bit(to);
        pc[p] |= bit(from);
        occ[c] = (occ[c] & ~bit(to)) | bit(from);
        sq[from] = p;
        sq[to] = cap;
        if(cap != EMPTY){
            pc[cap] |= bit(to);
            occ[1 - c] |= bit(to);
        };
        if(p == B_KING){ bk = from; };
        if(p == W_KING){ wk = from; };
    };
    /* 打ち(盤に置くだけ。持駒の数は変えない: 従来の生成と同じ) */
    inline void put(int s, unsigned char p){
        pc[p] |= bit(s);
        occ[IS_W(p) ? 1 : 0] |= bit(s);
        sq[s] = p;
    };
    inline void remove(int s){
        const unsigned char p = sq[s];
        pc[p] &= ~bit(s);
        occ[IS_W(p) ? 1 : 0] &= ~bit(s);
        sq[s] = EMPTY;
    };
};

/* 持駒の添字(先手 0〜6 / 後手 7〜13)と打つ駒の値 */
static const int DROP_PIECES[7] = {B_ROOK, B_BISHOP, B_GOLD, B_SILVER, B_KNIGHT, B_LANCE, B_PAWN};

/* 盤上の駒 p(color c)が from から to へ動くときに作る手(成/不成)。従来の black_move / white_move と同じ規則 */
static inline void add_board_moves(MoveList & out, unsigned char p, int from, bb_t dests, bool white){
    const int base = white ? p - TURN_DIF : p;
    while(dests){
        const int to = pop_lsb(dests);
        const int fw = s2w(from), tw = s2w(to);
        const int tr = to / 9, fr = from / 9;
        /* 先手から見た段(後手は反転) */
        const int t = white ? 8 - tr : tr;
        const int f = white ? 8 - fr : fr;
        switch(base){
            case B_PAWN: case B_LANCE:
                if(t >= 1){ out.insert(make_move(fw, tw, NONPROMOTE)); };
                if(t <= 2){ out.insert(make_move(fw, tw, PROMOTE)); };
                break;
            case B_KNIGHT:
                if(t >= 2){ out.insert(make_move(fw, tw, NONPROMOTE)); };
                if(t <= 2){ out.insert(make_move(fw, tw, PROMOTE)); };
                break;
            case B_SILVER: case B_BISHOP: case B_ROOK:
                out.insert(make_move(fw, tw, NONPROMOTE));
                if(t <= 2 || f <= 2){ out.insert(make_move(fw, tw, PROMOTE)); };
                break;
            default:
                out.insert(make_move(fw, tw, NONPROMOTE));
                break;
        };
    };
}

/* 先手が指せる打ちのマス(行き所・二歩まで。打歩詰と自玉は呼び出し側) */
static inline bb_t drop_squares(const Pos & P, int piece, bool white){
    bb_t e = T.all & ~P.all();
    if(!white){
        if(piece == B_KNIGHT){ e &= T.rank_ge3; };
        if(piece == B_LANCE || piece == B_PAWN){ e &= T.rank_ge2; };
        if(piece == B_PAWN){
            bb_t pw = P.pc[B_PAWN];
            while(pw){ const int s = pop_lsb(pw); e &= ~T.file[s % 9]; };
        };
    }else{
        if(piece == B_KNIGHT){ e &= T.rank_le7; };
        if(piece == B_LANCE || piece == B_PAWN){ e &= T.rank_le8; };
        if(piece == B_PAWN){
            bb_t pw = P.pc[W_PAWN];
            while(pw){ const int s = pop_lsb(pw); e &= ~T.file[s % 9]; };
        };
    };
    return e;
}

static bool any_legal(Pos & P, bool white);

/* 先手の歩打ち to が打歩詰か(玉の真下に打って、後手に合法手が無い) */
static inline bool black_uchifuzume(Pos & P, int to){
    if(P.wk < 0 || to != P.wk + 9){ return false; };
    P.put(to, B_PAWN);
    const bool mated = !any_legal(P, true);
    P.remove(to);
    return mated;
}
/* 後手の歩打ち to が打歩詰か(先手玉の真上に打って、先手に合法手が無い) */
static inline bool white_uchifuzume(Pos & P, int to){
    if(P.bk < 0 || to != P.bk - 9){ return false; };
    P.put(to, W_PAWN);
    const bool mated = !any_legal(P, false);
    P.remove(to);
    return mated;
}

/* color 側の全合法手(従来の legal_moves と同じ集合)。stop_at_first なら1手見つけた時点で返す */
static bool gen_legal(Pos & P, bool white, MoveList * out, bool stop_at_first){
    const int c = white ? 1 : 0;
    const int off = white ? TURN_DIF : 0;
    const int own_king = white ? P.wk : P.bk;
    const bb_t own = P.occ[c];
    const bb_t o = P.all();
    MoveList tmp;
    /* 盤上の駒 */
    bb_t pieces = own;
    while(pieces){
        const int from = pop_lsb(pieces);
        const unsigned char p = P.sq[from];
        const bb_t dests = attack(p, from, o) & ~own;
        if(!dests){ continue; };
        tmp.v.clear();
        add_board_moves(tmp, p, from, dests, white);
        for(const Move & m:tmp.v){
            const int to = w2s(GET_MOVE_TO(m));
            const bool pr = (GET_MOVE_TYPE(m) == PROMOTE);
            bool ok = true;
            if(own_king >= 0 || p == B_KING + off){
                const unsigned char cap = P.do_move(from, to, pr);
                const int k = white ? P.wk : P.bk;
                ok = (k < 0) || !P.attacked(k, 1 - c);
                P.undo_move(from, to, pr, cap);
            };
            if(ok){
                if(stop_at_first){ return true; };
                out->insert(m);
            };
        };
    };
    /* 打ち */
    for(int k = 0;k < 7;k++){
        if(P.hand[k + (white ? 7 : 0)] == 0){ continue; };
        const int piece = DROP_PIECES[k];
        bb_t sqs = drop_squares(P, piece, white);
        while(sqs){
            const int to = pop_lsb(sqs);
            if(piece == B_PAWN){
                if(white ? white_uchifuzume(P, to) : black_uchifuzume(P, to)){ continue; };
            };
            bool ok = true;
            if(own_king >= 0){
                P.put(to, piece + off);
                ok = !P.attacked(own_king, 1 - c);
                P.remove(to);
            };
            if(ok){
                if(stop_at_first){ return true; };
                out->insert(make_move(piece, s2w(to), DROP));
            };
        };
    };
    return false;
}
/* a と b の間のマス(同じ直線上に無ければ 0) */
static inline bb_t between(int a, int b){
    for(int d = 0;d < 8;d++){
        if(T.ray[d][a] & bit(b)){
            return T.ray[d][a] & ~T.ray[d][b] & ~bit(b);
        };
    };
    return 0;
}

/* マス s に利いている color 側の駒の集合 */
static inline bb_t attackers(const Pos & P, int s, int color){
    const bb_t o = P.all();
    const int off = color ? TURN_DIF : 0;
    const int opp = color ? 0 : TURN_DIF;
    bb_t r = 0;
    r |= T.step[B_PAWN + opp][s] & P.pc[B_PAWN + off];
    r |= T.step[B_KNIGHT + opp][s] & P.pc[B_KNIGHT + off];
    r |= T.step[B_SILVER + opp][s] & P.pc[B_SILVER + off];
    r |= T.step[B_GOLD + opp][s] & (P.pc[B_GOLD + off] | P.pc[BP_PAWN + off] | P.pc[BP_LANCE + off] | P.pc[BP_KNIGHT + off] | P.pc[BP_SILVER + off]);
    r |= T.step[B_KING][s] & (P.pc[B_KING + off] | P.pc[BP_BISHOP + off] | P.pc[BP_ROOK + off]);
    r |= rook_attack(s, o) & (P.pc[B_ROOK + off] | P.pc[BP_ROOK + off]);
    r |= bishop_attack(s, o) & (P.pc[B_BISHOP + off] | P.pc[BP_BISHOP + off]);
    r |= ray_attack(color ? 0 : 1, s, o) & P.pc[B_LANCE + off];
    return r;
}

/* 王手が掛かっている側の合法手(= 王手回避)。gen_legal と同じ集合を、
   玉の移動・王手している駒を取る手・合駒だけに絞って作る。両王手なら玉の移動だけ。 */
static bool gen_evasions(Pos & P, bool white, MoveList * out, bool stop_at_first){
    const int c = white ? 1 : 0;
    const int off = white ? TURN_DIF : 0;
    const int k = white ? P.wk : P.bk;
    const bb_t own = P.occ[c];
    const bb_t chk = attackers(P, k, 1 - c);
    MoveList tmp;
    /* 玉の移動 */
    {
        const bb_t dests = T.step[B_KING][k] & ~own;
        if(dests){
            tmp.v.clear();
            add_board_moves(tmp, B_KING + off, k, dests, white);
            for(const Move & m:tmp.v){
                const int to = w2s(GET_MOVE_TO(m));
                const unsigned char cap = P.do_move(k, to, false);
                const bool ok = !P.attacked(to, 1 - c);
                P.undo_move(k, to, false, cap);
                if(ok){
                    if(stop_at_first){ return true; };
                    out->insert(m);
                };
            };
        };
    };
    if(chk & (chk - 1)){
        return false; /* 両王手 */
    };
    const int cs = lsb(chk);
    const bb_t block = between(k, cs);
    const bb_t target = block | bit(cs);
    /* 盤上の駒(玉以外)で取る・合駒 */
    const bb_t o = P.all();
    bb_t pieces = own & ~bit(k);
    while(pieces){
        const int from = pop_lsb(pieces);
        const unsigned char p = P.sq[from];
        const bb_t dests = attack(p, from, o) & target;
        if(!dests){ continue; };
        tmp.v.clear();
        add_board_moves(tmp, p, from, dests, white);
        for(const Move & m:tmp.v){
            const int to = w2s(GET_MOVE_TO(m));
            const bool pr = (GET_MOVE_TYPE(m) == PROMOTE);
            const unsigned char cap = P.do_move(from, to, pr);
            const bool ok = !P.attacked(k, 1 - c);
            P.undo_move(from, to, pr, cap);
            if(ok){
                if(stop_at_first){ return true; };
                out->insert(m);
            };
        };
    };
    /* 合駒の打ち */
    if(block){
        for(int i = 0;i < 7;i++){
            if(P.hand[i + (white ? 7 : 0)] == 0){ continue; };
            const int piece = DROP_PIECES[i];
            bb_t sqs = drop_squares(P, piece, white) & block;
            while(sqs){
                const int to = pop_lsb(sqs);
                if(piece == B_PAWN){
                    if(white ? white_uchifuzume(P, to) : black_uchifuzume(P, to)){ continue; };
                };
                if(stop_at_first){ return true; };
                out->insert(make_move(piece, s2w(to), DROP));
            };
        };
    };
    return false;
}

/* 王手が掛かっていれば王手回避の生成、そうでなければ全手の生成で合法手を求める */
static bool gen_all(Pos & P, bool white, MoveList * out, bool stop_at_first){
    const int k = white ? P.wk : P.bk;
    if(k >= 0 && P.attacked(k, white ? 0 : 1)){
        return gen_evasions(P, white, out, stop_at_first);
    };
    return gen_legal(P, white, out, stop_at_first);
}
static bool any_legal(Pos & P, bool white){
    return gen_all(P, white, NULL, true);
}

/* 開き王手のマス(玉から見て最初の駒が先手の駒で、その次がその向きに利く先手の飛び駒)。
   移動先がこの線上ならば開かない。 */
struct Discover{
    int n;
    int sq[8];
    bb_t line[8]; /* 玉とそのマスを通る直線(両方向) */
};
static inline void find_discover(const Pos & P, Discover & D){
    D.n = 0;
    const int k = P.wk;
    const bb_t o = P.all();
    for(int d = 0;d < 8;d++){
        const bb_t r = T.ray[d][k] & o;
        if(!r){ continue; };
        const int f = POSITIVE[d] ? lsb(r) : msb(r);
        if(!(P.occ[0] & bit(f))){ continue; };
        const bb_t r2 = T.ray[d][f] & o;
        if(!r2){ continue; };
        const int s2 = POSITIVE[d] ? lsb(r2) : msb(r2);
        const unsigned char q = P.sq[s2];
        bool slider;
        if(d <= 3){
            slider = (q == B_ROOK || q == BP_ROOK || (d == 1 && q == B_LANCE));
        }else{
            slider = (q == B_BISHOP || q == BP_BISHOP);
        };
        if(slider){
            D.sq[D.n] = f;
            static const int OPP[8] = {1, 0, 3, 2, 7, 6, 5, 4};
            const int opp = OPP[d];
            D.line[D.n] = T.ray[d][k] | T.ray[opp][k];
            D.n += 1;
        };
    };
}

/* 先手(攻方)の王手になる合法手(従来の black_check_moves と同じ集合) */
static MoveList black_checks(Pos & P){
    MoveList out;
    if(P.wk < 0){ out.finalize(); return out; };
    const int k = P.wk;
    const bb_t o = P.all();
    const bb_t own = P.occ[0];
    /* 駒の値 -> その駒が来れば王手になるマス(後手の同じ駒の利きを玉から引く) */
    bb_t target[16];
    for(int p = 1;p < 15;p++){
        target[p] = (p == B_KING) ? (bb_t)0 : attack(p + TURN_DIF, k, o);
    };
    Discover D;
    find_discover(P, D);
    MoveList tmp;
    bb_t pieces = own;
    while(pieces){
        const int from = pop_lsb(pieces);
        const unsigned char p = P.sq[from];
        const bb_t dests_all = attack(p, from, o) & ~own & ~bit(k);
        if(!dests_all){ continue; };
        bb_t disc_line = 0;
        bool is_disc = false;
        for(int i = 0;i < D.n;i++){
            if(D.sq[i] == from){ is_disc = true; disc_line = D.line[i]; };
        };
        /* 候補: 成った後/成らない駒で玉に利くマス、または開き王手で線から外れるマス */
        const bool promotable = (B_PAWN <= p && p <= B_ROOK);
        bb_t cand = dests_all & (target[p] | (promotable ? target[p + PROMOTE_DIF] : (bb_t)0));
        if(p == B_KING){ cand = 0; };
        if(is_disc){ cand |= dests_all & ~disc_line; };
        if(!cand){ continue; };
        tmp.v.clear();
        add_board_moves(tmp, p, from, cand, false);
        for(const Move & m:tmp.v){
            const int to = w2s(GET_MOVE_TO(m));
            const bool pr = (GET_MOVE_TYPE(m) == PROMOTE);
            /* 攻方に玉が無ければ、行き先が着手後の駒種の利き筋にあるか、開き王手で線から外れるなら
               必ず王手なので試し指しは要らない(shtsume と同じ考え方) */
            if(P.bk < 0){
                const unsigned char np = pr ? p + PROMOTE_DIF : p;
                if((target[np] & bit(to)) || (is_disc && !(disc_line & bit(to)))){ out.insert(m); };
                continue;
            };
            const unsigned char cap = P.do_move(from, to, pr);
            bool ok = P.attacked(P.wk, 0);
            if(ok && P.bk >= 0){ ok = !P.attacked(P.bk, 1); };
            P.undo_move(from, to, pr, cap);
            if(ok){ out.insert(m); };
        };
    };
    /* 打ち: その駒種で玉に利く空きマス */
    for(int i = 0;i < 7;i++){
        if(P.hand[i] == 0){ continue; };
        const int piece = DROP_PIECES[i];
        bb_t sqs = drop_squares(P, piece, false) & target[piece];
        while(sqs){
            const int to = pop_lsb(sqs);
            if(piece == B_PAWN && black_uchifuzume(P, to)){ continue; };
            if(P.bk >= 0){
                P.put(to, piece);
                const bool self = P.attacked(P.bk, 1);
                P.remove(to);
                if(self){ continue; };
            };
            out.insert(make_move(piece, s2w(to), DROP));
        };
    };
    out.finalize();
    return out;
}

/* ---- 従来の関数と同じ形の入口 ---- */
inline MoveList black_check_moves_bb(const board_type *board, const hand_type *hand){
    Pos P(*board, *hand);
    return black_checks(P);
}
/* 後手の全合法手(王手が掛かっている局面では従来の white_legal_evite と同じ集合) */
inline MoveList white_legal_bb(const board_type *board, const hand_type *hand){
    Pos P(*board, *hand);
    MoveList out;
    gen_all(P, true, &out, false);
    out.finalize();
    return out;
}
inline MoveList legal_moves_bb(bool turn, const board_type *board, const hand_type *hand){
    Pos P(*board, *hand);
    MoveList out;
    gen_all(P, !turn, &out, false);
    out.finalize();
    return out;
}
/* 後手(turn == false)に合法手が1つでもあるか */
inline bool has_legal_bb(bool turn, const board_type *board, const hand_type *hand){
    Pos P(*board, *hand);
    return any_legal(P, !turn);
}
/* 先手の手 move が合法か(1手だけ判定) */
inline bool black_move_legal_bb(const board_type *board, const hand_type *hand, const Move & move){
    const int tw = GET_MOVE_TO(move);
    if(tw < BOARD_START || BOARD_END <= tw || (*board)[tw] == WALL){ return false; };
    Pos P(*board, *hand);
    const int to = w2s(tw);
    if(GET_MOVE_TYPE(move) == DROP){
        const int piece = GET_MOVE_FROM(move);
        int idx = -1;
        for(int i = 0;i < 7;i++){ if(DROP_PIECES[i] == piece){ idx = i; }; };
        if(idx < 0 || P.hand[idx] == 0){ return false; };
        if(!(drop_squares(P, piece, false) & bit(to))){ return false; };
        if(piece == B_PAWN && black_uchifuzume(P, to)){ return false; };
        if(P.bk >= 0){
            P.put(to, piece);
            const bool self = P.attacked(P.bk, 1);
            P.remove(to);
            if(self){ return false; };
        };
        return true;
    };
    if(GET_MOVE_TYPE(move) != NONPROMOTE && GET_MOVE_TYPE(move) != PROMOTE){ return false; };
    const int fw = GET_MOVE_FROM(move);
    if(fw < BOARD_START || BOARD_END <= fw || (*board)[fw] == WALL){ return false; };
    const int from = w2s(fw);
    const unsigned char p = P.sq[from];
    if(!IS_B(p)){ return false; };
    const bb_t dests = attack(p, from, P.all()) & ~P.occ[0];
    if(!(dests & bit(to))){ return false; };
    MoveList tmp;
    add_board_moves(tmp, p, from, bit(to), false);
    bool found = false;
    for(const Move & m:tmp.v){ if(m == move){ found = true; }; };
    if(!found){ return false; };
    if(P.bk >= 0){
        const bool pr = (GET_MOVE_TYPE(move) == PROMOTE);
        const unsigned char cap = P.do_move(from, to, pr);
        const bool self = P.attacked(P.bk, 1);
        P.undo_move(from, to, pr, cap);
        if(self){ return false; };
    };
    return true;
}

} /* namespace bb */

#endif
