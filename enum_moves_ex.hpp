#ifndef _ENUM_MOVE_EX_HPP_
#define _ENUM_MOVE_EX_HPP_

   
#include "enum_moves.hpp"


inline std::unordered_set<Move> white_nondrop_evite(board_type *board, const LIMITED_SET to_nums, int wk_pos){
    std::unordered_set<Move> s;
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
    return s;
};
    
inline std::unordered_set<Move> white_legal_evite(board_type *board, hand_type *hand, int wk_pos){
    std::unordered_set<Move> s;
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
                std::unordered_set<Move> s2 = legal_moves(true, board, hand, wk_pos);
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
    return s;
};

inline std::unordered_set<Move> preliminary_black_checks(board_type *board, const LIMITED_SET wk_nums){
    std::unordered_set<Move> s;
    int i, n;
    n = BOARD_START;
    while(n != BOARD_END){
        int p = (*board)[n];
        if(p == B_PAWN){
            LIMITED_SET to_nums;
            direction_N(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(wk_nums.count(i) || wk_nums.count(n)){
                    if(RANK2_START <= i){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(i < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == B_LANCE){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                if(wk_nums.count(i) || wk_nums.count(n)){
                    if(RANK2_START <= i){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(i < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == B_KNIGHT){
            LIMITED_SET to_nums;
            direction_KN(n, to_nums);
            ITERATE_LIMITED_SET(i, to_nums){
                if(wk_nums.count(i) || wk_nums.count(n)){
                    if(RANK3_START <= i){
                        s.insert(make_move(n, i, NONPROMOTE));
                    };
                    if(i < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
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
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(i < RANK3_END || n < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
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
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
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
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(i < RANK3_END || n < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
                    };
                };
            };
        };
        if(p == B_BISHOP){
            LIMITED_SET to_nums;
            direction_PB(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(i < RANK3_END || n < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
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
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        if(p == B_ROOK){
            LIMITED_SET to_nums;
            direction_PN(n, to_nums, board);
            direction_PS(n, to_nums, board);
            direction_PEW(n, to_nums, board);
            ITERATE_LIMITED_SET(i, to_nums){
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                    if(i < RANK3_END || n < RANK3_END){
                        s.insert(make_move(n, i, PROMOTE));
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
                if(wk_nums.count(i) || wk_nums.count(n)){
                    s.insert(make_move(n, i, NONPROMOTE));
                };
            };
        };
        n += 1;
    };
    return s;
};

inline std::unordered_set<Move> black_legal_prechecks(board_type *board, hand_type *hand, int wk_pos){
    std::unordered_set<Move> s;
    unsigned char piece;
    int i, j, n, a;
    LIMITED_SET wk_nums;

    direction_PN(wk_pos, wk_nums, board);
    direction_PS(wk_pos, wk_nums, board);
    direction_PEW(wk_pos, wk_nums, board);
    direction_PB(wk_pos, wk_nums, board);

    direction_KS(get_wk(board), wk_nums);
    for(auto move:preliminary_black_checks(board, wk_nums)){
        if(IS_W((*board)[GET_MOVE_TO(move)]) || (*board)[GET_MOVE_TO(move)] == EMPTY){
            piece = (*board)[GET_MOVE_TO(move)];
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
        if((*board)[i] == EMPTY && wk_nums.count(i)){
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
        a = wk_pos;
        for(i = BOARD_START;i < BOARD_END;i++){
            if((*board)[i] == B_PAWN){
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
                std::unordered_set<Move> s2 = legal_moves(false, board, hand, wk_pos);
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
    return s;
};

std::unordered_set<Move> black_check_moves(board_type *board, hand_type *hand, int wk_pos){
    std::unordered_set<Move> checks;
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
    return checks;
};


#endif