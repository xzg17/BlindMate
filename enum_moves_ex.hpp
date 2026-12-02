#ifndef _ENUM_MOVE_EX_HPP_
#define _ENUM_MOVE_EX_HPP_

   
#include "enum_moves.hpp"


inline MoveList white_nondrop_evite(board_type *board, const LIMITED_SET to_nums, int wk_pos){
    MoveList s;
    unsigned char i;
    int n, a;
    n = BOARD_START;
    while(n != BOARD_END){
        int p = (*board)[n];
        if(p == W_PAWN){
            LIMITED_SET to_nums2;
            direction_S(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    if(i < RANK8_END){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(RANK7_START <= i){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == W_LANCE){
            LIMITED_SET to_nums2;
            direction_PS(n, to_nums2, board);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    if(i < RANK8_END){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(RANK7_START <= i){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == W_KNIGHT){
            LIMITED_SET to_nums2;
            direction_KS(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    if(i < RANK7_END){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(RANK7_START <= i){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == W_SILVER){
            LIMITED_SET to_nums2;
            direction_S(n, to_nums2);
            direction_NEW(n, to_nums2);
            direction_SEW(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(RANK7_START <= i || RANK7_START <= n){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == W_GOLD || p == WP_PAWN || p == WP_LANCE || p == WP_KNIGHT || p == WP_SILVER){
            LIMITED_SET to_nums2;
            direction_N(n, to_nums2);
            direction_S(n, to_nums2);
            direction_EW(n, to_nums2);
            direction_SEW(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        if(p == W_KING){
            LIMITED_SET to_nums2;
            direction_N(n, to_nums2);
            direction_S(n, to_nums2);
            direction_EW(n, to_nums2);
            direction_NEW(n, to_nums2);
            direction_SEW(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        if(p == W_BISHOP){
            LIMITED_SET to_nums2;
            direction_PB(n, to_nums2, board);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(RANK7_START <= i || RANK7_START <= n){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == WP_BISHOP){
            LIMITED_SET to_nums2;
            direction_PB(n, to_nums2, board);
            direction_N(n, to_nums2);
            direction_S(n, to_nums2);
            direction_EW(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        if(p == W_ROOK){
            LIMITED_SET to_nums2;
            direction_PN(n, to_nums2, board);
            direction_PS(n, to_nums2, board);
            direction_PEW(n, to_nums2, board);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(RANK7_START <= i || RANK7_START <= n){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == WP_ROOK){
            LIMITED_SET to_nums2;
            direction_PN(n, to_nums2, board);
            direction_PS(n, to_nums2, board);
            direction_PEW(n, to_nums2, board);
            direction_NEW(n, to_nums2);
            direction_SEW(n, to_nums2);
            ITERATE_LIMITED_SET(i, to_nums2){
                if(to_nums.count(i)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        n += 1;
    };
    s.finalize();
    return s;
};
    
inline MoveList white_legal_evite(board_type *board, hand_type *hand, int wk_pos){
    MoveList s;
    int i, j, n, a;
    unsigned char piece;
    LIMITED_SET to_nums;
    direction_PN(wk_pos, to_nums, board);
    direction_PS(wk_pos, to_nums, board);
    direction_PEW(wk_pos, to_nums, board);
    direction_PB(wk_pos, to_nums, board);
    LIMITED_SET p;
    ITERATE_LIMITED_SET(i, to_nums){
        if((*board)[i] == EMPTY){
            p.insert(i);
        };
    };
    if((*hand)[7] != 0){
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(is_check_wking(board, wk_pos)){
                (*board)[i] = EMPTY;
                continue;
            }else{
                (*board)[i] = EMPTY;
                s.insert(make_move(B_ROOK, i, DROP));
            };
        };
    };
    if((*hand)[8] != 0){
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(is_check_wking(board, wk_pos)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_BISHOP, i, DROP));
        };
    };
    if((*hand)[9] != 0){
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(is_check_wking(board, wk_pos)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_GOLD, i, DROP));
        };
    };
    if((*hand)[10] != 0){
    ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(is_check_wking(board, wk_pos)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_SILVER, i, DROP));
        };
    };
    if((*hand)[11] != 0){
    ITERATE_LIMITED_SET(i, p){
            if(i < RANK7_END){
                (*board)[i] = WALL;
                if(is_check_wking(board, wk_pos)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_KNIGHT, i, DROP));
            };
        };
    };
    if((*hand)[12] != 0){
    ITERATE_LIMITED_SET(i, p){
            if(i < RANK8_END){
                (*board)[i] = WALL;
                if(is_check_wking(board, wk_pos)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_LANCE, i, DROP));
            };
        };
    };
    if((*hand)[13] != 0){
        a = -1;
        for(i = BOARD_START;i < BOARD_END;i++){
            if((*board)[i] == W_PAWN){
                #if USE_WALL
                n = i % 10;
                #else
                n = i % 9;
                #endif
                for(j = 0;j < 9;j++){
                    #if USE_WALL
                    n += 10;
                    #else
                    n += 9;
                    #endif
                    p.erase(n);
                };
            };
            if((*board)[i] == B_KING){
                a = i;
            };
        };
        //打ち歩詰め処理
        if(a != -1){
            #if USE_WALL
            a -= 10;
            #else
            a -= 9;
            #endif
            if(p.count(a)){
                (*board)[a] = W_PAWN;
                MoveList s2 = legal_moves(true, board, hand, wk_pos);
                if(s2.size() == 0){
                    p.erase(a);
                };
                (*board)[a] = EMPTY;
            }; 
        };
        ITERATE_LIMITED_SET(i, p){
            if(i < RANK8_END){
                (*board)[i] = WALL;
                if(is_check_wking(board, wk_pos)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_PAWN, i, DROP));
            };
        };
    };
    //nondrop
    direction_KS(wk_pos, to_nums);
    for(auto move:white_nondrop_evite(board, to_nums, wk_pos)){
        if(IS_B((*board)[GET_MOVE_TO(move)]) || (*board)[GET_MOVE_TO(move)] == EMPTY){
            piece = (*board)[GET_MOVE_TO(move)];
            (*board)[GET_MOVE_TO(move)] = (*board)[GET_MOVE_FROM(move)];
            (*board)[GET_MOVE_FROM(move)] = EMPTY;
            if(is_check_wking(board, GET_MOVE_FROM(move) == wk_pos ? GET_MOVE_TO(move) : wk_pos)){
                (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                (*board)[GET_MOVE_TO(move)] = piece;
                continue;
            };
            (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
            (*board)[GET_MOVE_TO(move)] = piece;
            s.insert(move);
        };
    };
    s.finalize();
    return s;
};

/* ------------------------------------------------------------------
   王手候補の絞り込みに使う「玉に利きうるマス」の集合 (CheckTargets)

   CHECK_TARGET_MODE
     0 : 従来どおり。玉から8方向の利き筋(最初の駒まで)と桂の2マスを1つにまとめた集合を、
         すべての駒種の行き先・移動元の判定に使う
     1 : 駒種ごとの集合(歩・香・桂・銀・金と成駒・角・飛・馬・龍・玉)。行き先は着手後の駒種で引く
     2 : 周囲8マス / 桂の2マス / 飛の十字(最初の駒まで) / 角の斜め(最初の駒まで) の4種。
         桂玉以外は8マス、桂は桂の2マス、香飛龍は十字、角馬は斜めも見る
   開き王手のため、移動元が玉からの8方向の利き筋(最初の駒まで)にある手はどのモードでも候補に残す。
   いずれも最後に black_check_moves で実際に王手かを確かめるので、ここは「漏らさない」ことだけが条件。
   ------------------------------------------------------------------ */
#ifndef CHECK_TARGET_MODE
#define CHECK_TARGET_MODE 1
#endif
/* 1: 開き王手の候補を tsuitate-solver 型に絞る / 0: 玉からの8方向の最初の駒すべて(従来) */
#ifndef DISC_PRECISE
#define DISC_PRECISE 1
#endif

struct SqBits{
    unsigned long long w[3];
    SqBits(){ w[0] = 0; w[1] = 0; w[2] = 0; };
    inline void set(int sq){ w[sq >> 6] |= (1ULL << (sq & 63)); };
    inline bool test(int sq)const{ return (w[sq >> 6] >> (sq & 63)) & 1ULL; };
    inline void merge(const SqBits & o){ w[0] |= o.w[0]; w[1] |= o.w[1]; w[2] |= o.w[2]; };
};

class CheckTargets{
    public:
    /* 開き王手用: 玉から8方向の利き筋(最初の駒まで) */
    SqBits ray;
    /* 駒の値(1〜14: 攻方の駒) -> 王手になりうる行き先 */
    SqBits target[16];
    const board_type *board;
    /* 開き王手のマス(tsuitate-solver の compute_discovery_squares と同じ考え方):
       玉から各方向に見て最初の駒が攻方の駒で、その次の駒がその方向に利く攻方の飛び駒のとき、
       最初の駒のマス。各方向に高々1つなので最大8個。 */
    int disc_n;
    int disc_sq[8];
    int disc_dr[8];
    int disc_dc[8];
    int wk_r, wk_c;

    static inline void walk(const board_type *board, int from, int step, SqBits *b){
        int sq = from;
        while(1){
            sq += step;
            b->set(sq);
            if((*board)[sq] != EMPTY){
                break;
            };
        };
    };
    CheckTargets(const board_type *_board, int wk):board(_board), disc_n(0){
#if USE_WALL
        wk_r = wk / 10;
        wk_c = wk % 10;
#if DISC_PRECISE
        {
            const int steps[8] = {-10, 10, -1, 1, -11, -9, 9, 11};
            for(int d:steps){
                int sq = wk + d;
                while((*board)[sq] == EMPTY){ sq += d; };
                const int first = (*board)[sq];
                if(!IS_B(first) && first != B_KING){
                    continue; /* 玉方の駒か壁 */
                };
                int sq2 = sq + d;
                while((*board)[sq2] == EMPTY){ sq2 += d; };
                const int second = (*board)[sq2];
                bool slider;
                if(d == 10 || d == -10 || d == 1 || d == -1){
                    /* 縦横: 飛・龍。香は玉の真下(玉から見て +10 の向き)にいるときだけ */
                    slider = (second == B_ROOK || second == BP_ROOK || (d == 10 && second == B_LANCE));
                }else{
                    slider = (second == B_BISHOP || second == BP_BISHOP);
                };
                if(slider){
                    disc_sq[disc_n] = sq;
                    disc_dr[disc_n] = (d == 10) ? 1 : (d == -10) ? -1 : (d == 9 || d == 11) ? 1 : (d == -9 || d == -11) ? -1 : 0;
                    disc_dc[disc_n] = (d == 1 || d == 11 || d == -9) ? 1 : (d == -1 || d == -11 || d == 9) ? -1 : 0;
                    disc_n += 1;
                };
            };
        }
#endif
        SqBits cross, diag, south;
        walk(board, wk, -10, &cross);
        walk(board, wk, 10, &cross);
        walk(board, wk, -1, &cross);
        walk(board, wk, 1, &cross);
        walk(board, wk, -11, &diag);
        walk(board, wk, -9, &diag);
        walk(board, wk, 9, &diag);
        walk(board, wk, 11, &diag);
        walk(board, wk, 10, &south);
        ray.merge(cross);
        ray.merge(diag);
        SqBits knight;
        knight.set(wk + 19);
        knight.set(wk + 21);
#if CHECK_TARGET_MODE == 0
        SqBits all = ray;
        all.merge(knight);
        for(int k = 0;k < 16;k++){
            target[k] = all;
        };
#elif CHECK_TARGET_MODE == 1
        /* 攻方の駒が s にいて玉 wk に利く s の集合 */
        SqBits pawn, silver, gold, king, bishop, rook, horse, dragon;
        pawn.set(wk + 10);
        const int silver_d[5] = {10, 11, 9, -9, -11};
        for(int d:silver_d){ silver.set(wk + d); };
        const int gold_d[6] = {10, -10, 1, -1, 11, 9};
        for(int d:gold_d){ gold.set(wk + d); };
        const int king_d[8] = {10, -10, 1, -1, 11, 9, -9, -11};
        for(int d:king_d){ king.set(wk + d); };
        bishop = diag;
        rook = cross;
        horse = diag;
        const int orth_d[4] = {10, -10, 1, -1};
        for(int d:orth_d){ horse.set(wk + d); };
        dragon = cross;
        const int diag_d[4] = {11, 9, -9, -11};
        for(int d:diag_d){ dragon.set(wk + d); };
        target[B_PAWN] = pawn;
        target[B_LANCE] = south;
        target[B_KNIGHT] = knight;
        target[B_SILVER] = silver;
        target[B_GOLD] = gold;
        target[BP_PAWN] = gold;
        target[BP_LANCE] = gold;
        target[BP_KNIGHT] = gold;
        target[BP_SILVER] = gold;
        target[B_BISHOP] = bishop;
        target[B_ROOK] = rook;
        target[BP_BISHOP] = horse;
        target[BP_ROOK] = dragon;
        target[B_KING] = king;
#else
        SqBits near;
        const int king_d[8] = {10, -10, 1, -1, 11, 9, -9, -11};
        for(int d:king_d){ near.set(wk + d); };
        SqBits near_cross = near;
        near_cross.merge(cross);
        SqBits near_diag = near;
        near_diag.merge(diag);
        target[B_PAWN] = near;
        target[B_SILVER] = near;
        target[B_GOLD] = near;
        target[BP_PAWN] = near;
        target[BP_LANCE] = near;
        target[BP_KNIGHT] = near;
        target[BP_SILVER] = near;
        target[B_KNIGHT] = knight;
        target[B_LANCE] = near_cross;
        target[B_ROOK] = near_cross;
        target[BP_ROOK] = near_cross;
        target[B_BISHOP] = near_diag;
        target[BP_BISHOP] = near_diag;
        /* 玉は直接王手を掛けられない(玉に近づく手は自殺手)ので開き王手だけ */
#endif
#else
#error "CheckTargets は USE_WALL のときだけ対応"
#endif
    };
#if DISC_PRECISE
    /* 開き王手: 移動元 from が開き王手のマスで、移動先 to がその線から外れるか */
    inline bool disc(int from, int to)const{
        for(int k = 0;k < disc_n;k++){
            if(disc_sq[k] == from){
                /* 玉と from を通る直線(向き disc_dr, disc_dc)の上に to があれば開かない */
                const int dr = to / 10 - wk_r;
                const int dc = to % 10 - wk_c;
                return dr * disc_dc[k] != dc * disc_dr[k];
            };
        };
        return false;
    };
#else
    inline bool disc(int from, int to)const{ (void)to; return ray.test(from); };
#endif
    inline bool direct(int piece, int to)const{ return target[piece & 15].test(to); };
    /* 持駒 piece を打って王手になりうる空きマス */
    inline void drop_squares(int piece, LIMITED_SET *p)const{
        for(int i = BOARD_START;i < BOARD_END;i++){
            if((*board)[i] == EMPTY && target[piece].test(i)){
                p->insert(i);
            };
        };
    };
};

inline MoveList preliminary_black_checks(board_type *board, const CheckTargets & ct){
    MoveList s;
    int i, n;
    n = BOARD_START;
    while(n != BOARD_END){
        int p = (*board)[n];
        if(p == B_PAWN){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(RANK2_START <= i){
                        if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    };
                    if(i < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == B_LANCE){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(RANK2_START <= i){
                        if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    };
                    if(i < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == B_KNIGHT){
            LIMITED_SET to_nums;
            direction_KN(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(RANK3_START <= i){
                        if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    };
                    if(i < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == B_SILVER){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    if(i < RANK3_END || n < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == B_GOLD || p == BP_PAWN || p == BP_LANCE || p == BP_KNIGHT || p ==BP_SILVER){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            direction_NEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                };
            };
        };
        if(p == B_KING){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    /* 玉は成れない */
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                };
            };
        };
        if(p == B_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    if(i < RANK3_END || n < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == BP_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                };
            };
        };
        if(p == B_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                    if(i < RANK3_END || n < RANK3_END){
                        if(ct.disc(n, i) || ct.direct(p + PROMOTE_DIF, i)){ s.insert(make_move(n, i, PROMOTE)); };
                    };
                };
            };
        };
        if(p == BP_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                {
                    if(ct.disc(n, i) || ct.direct(p, i)){ s.insert(make_move(n, i, NONPROMOTE)); };
                };
            };
        };
        n += 1;
    };
    s.finalize();
    return s;
};

inline MoveList black_legal_prechecks(board_type *board, hand_type *hand, int wk_pos){
    MoveList s;
    /* 攻方に玉が無ければ(普通の詰将棋)自玉への王手を調べる必要はない */
    const bool has_bk = has_bking(board);
    unsigned char piece;
    int i, j, n, a;
    const CheckTargets ct(board, wk_pos);
    for(auto move:preliminary_black_checks(board, ct)){
        if(IS_W((*board)[GET_MOVE_TO(move)]) || (*board)[GET_MOVE_TO(move)] == EMPTY){
            piece = (*board)[GET_MOVE_TO(move)];
            (*board)[GET_MOVE_TO(move)] = (*board)[GET_MOVE_FROM(move)];
            (*board)[GET_MOVE_FROM(move)] = EMPTY;
            if(has_bk && is_check_bking(board)){
                (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                (*board)[GET_MOVE_TO(move)] = piece;
                continue;
            };
            (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
            (*board)[GET_MOVE_TO(move)] = piece;
            s.insert(move);
        };
    };
    if((*hand)[0] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_ROOK, &p);
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(has_bk && is_check_bking(board)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_ROOK, i, DROP));
        };
    };
    if((*hand)[1] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_BISHOP, &p);
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(has_bk && is_check_bking(board)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_BISHOP, i, DROP));
        };
    };
    if((*hand)[2] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_GOLD, &p);
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(has_bk && is_check_bking(board)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_GOLD, i, DROP));
        };
    };
    if((*hand)[3] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_SILVER, &p);
        ITERATE_LIMITED_SET(i, p){
            (*board)[i] = WALL;
            if(has_bk && is_check_bking(board)){
                (*board)[i] = EMPTY;
                continue;
            };
            (*board)[i] = EMPTY;
            s.insert(make_move(B_SILVER, i, DROP));
        };
    };
    if((*hand)[4] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_KNIGHT, &p);
        ITERATE_LIMITED_SET(i, p){
            if(RANK3_START <= i){
                (*board)[i] = WALL;
                if(has_bk && is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_KNIGHT, i, DROP));
            };
        };
    };
    if((*hand)[5] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_LANCE, &p);
        ITERATE_LIMITED_SET(i, p){
            if(RANK2_START <= i){
                (*board)[i] = WALL;
                if(has_bk && is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_LANCE, i, DROP));
            };
        };
    };
    if((*hand)[6] != 0){
        LIMITED_SET p;
        ct.drop_squares(B_PAWN, &p);
        a = wk_pos;
        for(i = BOARD_START;i < BOARD_END;i++){
            if((*board)[i] == B_PAWN){
                #if USE_WALL
                n = i % 10;
                #else
                n = i % 9;
                #endif
                for(j = 0;j < 10;j++){ /* 9段目まで(以前は j < 9 で9段目を消し漏らしていた) */
                    #if USE_WALL
                    n += 10;
                    #else
                    n += 9;
                    #endif
                    p.erase(n);
                };
            };
        };
        //打歩詰処理
        if(a != -1){
            #if USE_WALL
            a += 10;
            #else
            a += 9;
            #endif
            if(p.count(a)){
                (*board)[a] = B_PAWN;
                MoveList s2 = legal_moves(false, board, hand, wk_pos);
                if(s2.size() == 0){
                    p.erase(a);
                };
                (*board)[a] = EMPTY;
            }; 
        };
        ITERATE_LIMITED_SET(i, p){
            if(RANK2_START <= i){
                (*board)[i] = WALL;
                if(has_bk && is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_PAWN, i, DROP));
            };
        };
    };
    s.finalize();
    return s;
};

MoveList black_check_moves(board_type *board, hand_type *hand, int wk_pos){
    MoveList checks;
    auto __ = black_legal_prechecks(board, hand, wk_pos);
    for(const Move move:__){
        unsigned char move_to = GET_MOVE_TO(move);
        unsigned char move_from = GET_MOVE_FROM(move);
        if((GET_MOVE_TYPE(move)) == DROP){
            (*board)[move_to] = move_from;
            if(is_check_wking(board, wk_pos)){
                checks.insert(move);
            };
            (*board)[move_to] = EMPTY;
        }else{
            unsigned char p = (*board)[move_to];
            (*board)[move_to] = (*board)[move_from];
            (*board)[move_from] = EMPTY;
            if((GET_MOVE_TYPE(move)) == PROMOTE){
                (*board)[move_to] += PROMOTE_DIF;
            };
            
            if(is_check_wking(board, wk_pos)){
                checks.insert(move);
            };
            if((GET_MOVE_TYPE(move)) == PROMOTE){
                (*board)[move_to] -= PROMOTE_DIF;
            };
            (*board)[move_from] =(*board)[move_to];
            (*board)[move_to] = p;
        };
    };
    checks.finalize();
    return checks;
};


#endif