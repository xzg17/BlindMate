#ifndef _ENUM_MOVES_HPP_
#define _ENUM_MOVES_HPP_

#include "move.hpp"
#include "directions.hpp"





inline unsigned char get_wk(const board_type *board){
    unsigned char i, n;
    n = -1;
    for(i = BOARD_START;i < BOARD_END;i++){
        if((*board)[i] == W_KING){
            n = i;
            break;
        };
    };
    return n;
};

std::unordered_set<Move> black_move(const board_type *board){
    std::unordered_set<Move> s;
    int i;
    unsigned char n;
    n = BOARD_START;
    while(n != BOARD_END){
        int p = (*board)[n];
        if(p == B_PAWN){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(RANK2_START <= i){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(i < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == B_LANCE){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                if(RANK2_START <= i){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(i < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == B_KNIGHT){
            LIMITED_SET to_nums;
            direction_KN(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(RANK3_START <= i){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(i < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == B_SILVER){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(i < RANK3_END || n < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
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
                s.insert(make_move(n, i, NONPROMOTE));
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
                s.insert(make_move(n, i, NONPROMOTE));
                if(i < RANK3_END || n < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == B_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(i < RANK3_END || n < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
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
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        if(p == B_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(i < RANK3_END || n < RANK3_END){
                    s.insert(make_move(n, i, PROMOTE));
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
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        n += 1;
    };
    return s;
};
std::unordered_set<Move> white_move(const board_type* board){
    std::unordered_set<Move> s;
    int i, n;
    n = BOARD_START;
    while(n != BOARD_END){
        int p = (*board)[n];
        if(p == W_PAWN){
            LIMITED_SET to_nums;
            direction_S(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(i < RANK8_END){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(RANK7_START <= i){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == W_LANCE){
            LIMITED_SET to_nums;
            direction_PS(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                if(i < RANK8_END){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(RANK7_START <= i){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == W_KNIGHT){
            LIMITED_SET to_nums;
            direction_KS(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(i < RANK7_END){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
                if(RANK7_START <= i){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == W_SILVER){
            LIMITED_SET to_nums;
            direction_S(n, to_nums);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(RANK7_START <= i || RANK7_START <= n){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == W_GOLD || p == WP_PAWN || p == WP_LANCE || p == WP_KNIGHT || p == WP_SILVER){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        if(p == W_KING){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        if(p == W_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(RANK7_START <= i || RANK7_START <= n){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == WP_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            direction_N(n, to_nums);
            direction_S(n, to_nums);
            direction_EW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        if(p == W_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
                if(RANK7_START <= i || RANK7_START <= n){
                    s.insert(make_move(n, i, PROMOTE));
                };
            };
        };
        if(p == WP_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            direction_NEW(n, to_nums);
            direction_SEW(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                s.insert(make_move(n, i, NONPROMOTE));
            };
        };
        n += 1;
    };
    return s;
};
int is_check_bking(const board_type *board){
    unsigned char i, n, a;
    for(i = BOARD_START;i < BOARD_END;i++){
        if((*board)[i] == B_KING){
            n = i;
            break;
        };
    };
    if(i == BOARD_END){
        return 0;
    };
    {
        LIMITED_SET to_nums;
        direction_N(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_WP(a) || a == W_PAWN || a == W_LANCE || a == W_SILVER || a == W_GOLD || a == W_ROOK || a == W_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_NEW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_WP(a) || a == W_SILVER || a == W_GOLD || a == W_BISHOP || a == W_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_S(n, to_nums);
        direction_EW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_WP(a) || a == W_GOLD || a == W_ROOK || a == W_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_SEW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == W_SILVER || a == W_BISHOP || a == WP_BISHOP || a == WP_ROOK || a == W_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_KN(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == W_KNIGHT){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PN(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == W_LANCE || a == W_ROOK || a == WP_ROOK){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PS(n, to_nums, board);
        direction_PEW(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == W_ROOK || a == WP_ROOK){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PB(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == W_BISHOP || a == WP_BISHOP){
                return 1;
            };
        };
    };
    return 0;
};
int is_check_wking(const board_type *board, unsigned char wk_pos){
    if(wk_pos == -1){
        return 0;
    };
    unsigned char i, n, a;
    n = wk_pos;
    assert(21 <= n && n <= 109);
    {
        LIMITED_SET to_nums;
        direction_S(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_BP(a) || a == B_PAWN || a == B_LANCE || a == B_SILVER || a == B_GOLD || a == B_ROOK || a == B_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_SEW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_BP(a) || a == B_SILVER || a == B_GOLD || a == B_BISHOP || a == B_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_N(n, to_nums);
        direction_EW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(IS_BP(a) || a == B_GOLD || a == B_ROOK || a == B_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        assert(21 <= n && n <= 109);
        direction_NEW(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == B_SILVER || a == B_BISHOP || a == BP_BISHOP || a == BP_ROOK || a == B_KING){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_KS(n, to_nums);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == B_KNIGHT){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PS(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == B_LANCE || a == B_ROOK || a == BP_ROOK){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PN(n, to_nums, board);
        direction_PEW(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == B_ROOK || a == BP_ROOK){
                return 1;
            };
        };
    };
    {
        LIMITED_SET to_nums;
        direction_PB(n, to_nums, board);
        ITERATE_LIMITED_SET(i, to_nums){
            a = (*board)[i];
            if(a == B_BISHOP || a == BP_BISHOP){
                return 1;
            };
        };
    };
    return 0;
};    

std::unordered_set<Move> legal_moves(bool turn, board_type *board, hand_type *hand,const int wk_pos){
    std::unordered_set<Move> s;
    unsigned char piece, i, j, n, a;
    if(turn){
        for(auto move:black_move(board)){
            piece = (*board)[GET_MOVE_TO(move)];
            if(IS_W(piece) || piece == EMPTY){
                (*board)[GET_MOVE_TO(move)] = (*board)[GET_MOVE_FROM(move)];
                (*board)[GET_MOVE_FROM(move)] = EMPTY;
                if(is_check_bking(board)){
                    (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                    (*board)[GET_MOVE_TO(move)] = piece;
                    continue;
                };
                (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                (*board)[GET_MOVE_TO(move)] = piece;
                s.insert(move);
            };
        };
        LIMITED_SET p;
        for(i = BOARD_START;i < BOARD_END;i++){
            if((*board)[i] == EMPTY){
                p.insert(i);
            };
        };
        if((*hand)[0] != 0){
            ITERATE_LIMITED_SET(i, p){
                (*board)[i] = WALL;
                if(is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_ROOK, i, DROP));
            };
        };
        if((*hand)[1] != 0){
            ITERATE_LIMITED_SET(i, p){
                (*board)[i] = WALL;
                if(is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_BISHOP, i, DROP));
            };
        };
        if((*hand)[2] != 0){
            ITERATE_LIMITED_SET(i, p){
                (*board)[i] = WALL;
                if(is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_GOLD, i, DROP));
            };
        };
        if((*hand)[3] != 0){
            ITERATE_LIMITED_SET(i, p){
                (*board)[i] = WALL;
                if(is_check_bking(board)){
                    (*board)[i] = EMPTY;
                    continue;
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_SILVER, i, DROP));
            };
        };
        if((*hand)[4] != 0){
            ITERATE_LIMITED_SET(i, p){
                if(RANK3_START <= i){
                    (*board)[i] = WALL;
                    if(is_check_bking(board)){
                        (*board)[i] = EMPTY;
                        continue;
                    };
                    (*board)[i] = EMPTY;
                    s.insert(make_move(B_KNIGHT, i, DROP));
                };
            };
        };
        if((*hand)[5] != 0){
            ITERATE_LIMITED_SET(i, p){
                if(RANK2_START <= i){
                    (*board)[i] = WALL;
                    if(is_check_bking(board)){
                        (*board)[i] = EMPTY;
                        continue;
                    };
                    (*board)[i] = EMPTY;
                    s.insert(make_move(B_LANCE, i, DROP));
                };
            };
        };
        if((*hand)[6] != 0){
            a = -1;
            for(i = BOARD_START;i < BOARD_END;i++){
                if((*board)[i] == B_PAWN){
                    #if USE_WALL
                    n = i % 10;
                    #else
                    n = i % 9;
                    #endif
                    for(j = 0;j < 10;j++){
                        #if USE_WALL
                        n += 10;
                        #else
                        n += 9;
                        #endif
                        p.erase(n);
                    };
                };
                if((*board)[i] == W_KING){
                    a = i;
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
                    std::unordered_set<Move> s2 = legal_moves(!turn, board, hand, wk_pos);
                    if(s2.size() == 0){
                        p.erase(a);
                    };
                    (*board)[a] = EMPTY;
                }; 
            };
            ITERATE_LIMITED_SET(i, p){
                if(RANK2_START <= i){
                    (*board)[i] = WALL;
                    if(is_check_bking(board)){
                        (*board)[i] = EMPTY;
                        continue;
                    };
                    (*board)[i] = EMPTY;
                    s.insert(make_move(B_PAWN, i, DROP));
                };
            };
        };
    }else{
        for(auto move:white_move(board)){//602行目
            if((IS_B((*board)[GET_MOVE_TO(move)])) || (*board)[GET_MOVE_TO(move)] == EMPTY){
                piece = (*board)[GET_MOVE_TO(move)];
                (*board)[GET_MOVE_TO(move)] = (*board)[GET_MOVE_FROM(move)];
                (*board)[GET_MOVE_FROM(move)] = EMPTY;
                if((*board)[GET_MOVE_TO(move)] == W_KING){
                    if(is_check_wking(board, GET_MOVE_TO(move))){
                        (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                        (*board)[GET_MOVE_TO(move)] = piece;
                        continue;
                    };
                }else{
                    if(is_check_wking(board, wk_pos)){
                        (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                        (*board)[GET_MOVE_TO(move)] = piece;
                        continue;
                    };
                };
                (*board)[GET_MOVE_FROM(move)] = (*board)[GET_MOVE_TO(move)];
                (*board)[GET_MOVE_TO(move)] = piece;
                s.insert(move);
            }
        };
        LIMITED_SET p;
        for(i = BOARD_START;i < BOARD_END;i++){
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
                };
                (*board)[i] = EMPTY;
                s.insert(make_move(B_ROOK, i, DROP));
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
                    for(j = 0;j < 10;j++){
                        #if USE_WALL
                        n += 10;
                        #else
                        n += 9;
                        #endif
                        p.erase(a);
                    };
                };
                if((*board)[i] == B_KING){
                    a = i;
                };
            };
            if(a != -1){
                #if USE_WALL
                a -= 10;
                #else
                a -= 9;
                #endif
                if(p.count(a)){
                    (*board)[a] = W_PAWN;
                    std::unordered_set<Move> s2 = legal_moves(!turn, board, hand, wk_pos);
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
    };
    return s;
};

#endif
