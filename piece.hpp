#ifndef _PIECE_HPP_
#define _PIECE_HPP_

#include <stdlib.h>
#include "config.hpp"

#if defined(APERY_PIECE) || !(defined(BIT_PIECE))

#define EMPTY      0
#define B_PAWN     1
#define B_LANCE    2
#define B_KNIGHT   3
#define B_SILVER   4
#define B_BISHOP   5
#define B_ROOK     6
#define B_GOLD     7
#define B_KING     8 
#define BP_PAWN    9
#define BP_LANCE  10
#define BP_KNIGHT 11
#define BP_SILVER 12
#define BP_BISHOP 13
#define BP_ROOK   14


#define W_PAWN    17 
#define W_LANCE   18
#define W_KNIGHT  19
#define W_SILVER  20
#define W_BISHOP  21
#define W_ROOK    22
#define W_GOLD    23
#define W_KING    24
#define WP_PAWN   25
#define WP_LANCE  26
#define WP_KNIGHT 27
#define WP_SILVER 28
#define WP_BISHOP 29
#define WP_ROOK   30
#define IS_B(n) ((B_PAWN <= n) && (n <= BP_ROOK))
#define IS_W(n) ((W_PAWN <= n) && (n <= WP_ROOK))
#define IS_BP(n) ((BP_PAWN <= n) && (n <= BP_ROOK))
#define IS_WP(n) ((WP_PAWN <= n) && (n <= WP_ROOK))

#define PROMOTE_DIF 8
#define TURN_DIF 16


#define WALL      33
#if USE_WALL
#define IS_NC4B(n) (IS_B(n) || n == WALL)
#define IS_NC4W(n) (IS_W(n) || n == WALL)
#endif

inline unsigned char piece_to_piece_type(unsigned char piece){
    return piece%8;
};

inline unsigned char safe_piece_to_piece_type(unsigned char piece){
    if(piece == EMPTY){
        return EMPTY;
    };
    if(IS_W(piece)){
        if(IS_WP(piece)){
            return piece-24;
        }else{
            return piece-16;
        };
    }else{
        if(IS_BP(piece)){
            return piece-8;
        }else{
            return piece;
        };
    };
};

#elif defined(BIT_PIECE)


#define EMPTY     0b0000000
#define B_PAWN    0b0000001
#define B_LANCE   0b0001001
#define B_KNIGHT  0b0010001
#define B_SILVER  0b0011001
#define B_BISHOP  0b0100001
#define B_ROOK    0b0101001
#define B_GOLD    0b0110001
#define B_KING    0b0111001 
#define BP_PAWN   0b0000101
#define BP_LANCE  0b0001101
#define BP_KNIGHT 0b0010101
#define BP_SILVER 0b0011101
#define BP_BISHOP 0b0100101
#define BP_ROOK   0b0101101
#define W_PAWN    0b0000011 
#define W_LANCE   0b0001011
#define W_KNIGHT  0b0010011
#define W_SILVER  0b0011011
#define W_BISHOP  0b0100011
#define W_ROOK    0b0101011
#define W_GOLD    0b0110011
#define W_KING    0b0111011
#define WP_PAWN   0b0000111
#define WP_LANCE  0b0001111
#define WP_KNIGHT 0b0010111
#define WP_SILVER 0b0011111
#define WP_BISHOP 0b0100111
#define WP_ROOK   0b0101111

#define PROMOTE_DIF 0b0000100
#define TURN_DIF 0b0000010

#define IS_B(n) (n&0b0000011 == 0b0000001)
#define IS_W(n) (n&0b0000011 == 0b0000011)
#define IS_BP(n) (n&0b0000111 == 0b0000101)
#define IS_WP(n) (n&0b0000111 == 0b0000111)

#if USE_WALL
#define WALL      0b1000000
#define IS_NC4B(n) (IS_B(n) || n == WALL)
#define IS_NC4W(n) (IS_W(n) || n == WALL)
#endif

#endif


#if USE_WALL
unsigned char init_board[131] = {
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , 
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , 
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL ,
    WALL
};

#define INIT_POS {\
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , \
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , \
    WALL, WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , WALL , \
    WALL \
}
#else

unsigned char init_board[81] = {
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, 
};
#define INIT_POS {\
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
    EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, \
}
#endif


#if USE_WALL
#define BOARD_START 21
#define BOARD_END 110
#define RANK2_START 31
#define RANK3_START 41
#define RANK3_END 50
#define RANK7_START 81
#define RANK7_END 90
#define RANK8_END 100
#else
#define BOARD_START 0
#define BOARD_END 81
#define RANK2_START 0
#define RANK3_START 9
#define RANK3_END 18
#define RANK7_START 45
#define RANK7_END 63
#define RANK8_END 72
#endif


#endif