#ifndef _READ_HPP_
#define _READ_HPP_
#include <string>
#include <iostream>
#include "piece.hpp"

/* SFEN の盤面表記を board_type に読み込む。
   1段目が BOARD_START(=21) から始まり、1段ごとに10ずつ進む内部表現に合わせる。 */
inline int read_board(std::string sfen_board, board_type *board){
    board_type init = INIT_POS;
    *board = init;
    int i = BOARD_START;
    int rank = 0;
    int file = 0;
    bool promote = false;
    unsigned char piece;
    for(std::size_t j = 0;j < sfen_board.size();j++){
        char c = sfen_board[j];
        if(c == '/'){
            if(file != 9){
                std::cout<<"error while reading board (rank "<<(rank+1)<<")"<<std::endl;
                return -1;
            };
            rank += 1;
            file = 0;
            i = BOARD_START + rank*10;
            continue;
        };
        if('1' <= c && c <= '9'){
            int n = c - '0';
            file += n;
            i += n;
            continue;
        };
        if(c == '+'){
            promote = true;
            continue;
        };
        switch(c){
            case 'P': piece = B_PAWN;   break;
            case 'L': piece = B_LANCE;  break;
            case 'N': piece = B_KNIGHT; break;
            case 'S': piece = B_SILVER; break;
            case 'B': piece = B_BISHOP; break;
            case 'R': piece = B_ROOK;   break;
            case 'G': piece = B_GOLD;   break;
            case 'K': piece = B_KING;   break;
            case 'p': piece = W_PAWN;   break;
            case 'l': piece = W_LANCE;  break;
            case 'n': piece = W_KNIGHT; break;
            case 's': piece = W_SILVER; break;
            case 'b': piece = W_BISHOP; break;
            case 'r': piece = W_ROOK;   break;
            case 'g': piece = W_GOLD;   break;
            case 'k': piece = W_KING;   break;
            default:
                std::cout<<"error while reading board (unknown char '"<<c<<"')"<<std::endl;
                return -1;
        };
        if(promote){
            piece += PROMOTE_DIF;
            promote = false;
        };
        if(9 <= file || 9 <= rank){
            std::cout<<"error while reading board (too many squares)"<<std::endl;
            return -1;
        };
        (*board)[i] = piece;
        i += 1;
        file += 1;
    };
    if(rank != 8 || file != 9){
        std::cout<<"error while reading board (incomplete)"<<std::endl;
        return -1;
    };
    return 0;
};

/* SFEN の持駒表記を hand_type に読み込む。
   0-6: 攻方(飛角金銀桂香歩) / 7-13: 玉方(飛角金銀桂香歩) */
inline int read_hand(std::string sfen_hand, hand_type *hand){
    for(int i = 0;i < 14;i++){
        (*hand)[i] = 0;
    };
    if(sfen_hand == "-"){
        return 0;
    };
    int num = 0;
    for(std::size_t j = 0;j < sfen_hand.size();j++){
        char c = sfen_hand[j];
        if('0' <= c && c <= '9'){
            num *= 10;
            num += c - '0';
            continue;
        };
        int index = -1;
        switch(c){
            case 'R': index =  0; break;
            case 'B': index =  1; break;
            case 'G': index =  2; break;
            case 'S': index =  3; break;
            case 'N': index =  4; break;
            case 'L': index =  5; break;
            case 'P': index =  6; break;
            case 'r': index =  7; break;
            case 'b': index =  8; break;
            case 'g': index =  9; break;
            case 's': index = 10; break;
            case 'n': index = 11; break;
            case 'l': index = 12; break;
            case 'p': index = 13; break;
            default:
                std::cout<<"error while reading hand (unknown char '"<<c<<"')"<<std::endl;
                return -1;
        };
        (*hand)[index] += (num ? num : 1);
        num = 0;
    };
    return 0;
};

/* 駒の種類 -> 持駒配列の添字(玉と空きは -1) */
inline int piece_to_hand_index(unsigned char piece){
    switch(safe_piece_to_piece_type(piece)){
        case B_ROOK:   return 0;
        case B_BISHOP: return 1;
        case B_GOLD:   return 2;
        case B_SILVER: return 3;
        case B_KNIGHT: return 4;
        case B_LANCE:  return 5;
        case B_PAWN:   return 6;
    };
    return -1;
};

/* 盤にも持駒にも現れていない駒を玉方の持駒に加える。
   (攻方から見えない駒はすべて玉方が持っている、という TUI と同じ扱い) */
inline int fill_rest_to_white(const board_type *board, hand_type *hand){
    const int total[7] = {2, 2, 4, 4, 4, 4, 18};
    int used[7] = {0, 0, 0, 0, 0, 0, 0};
    for(int i = BOARD_START;i < BOARD_END;i++){
        int index = piece_to_hand_index((*board)[i]);
        if(0 <= index){
            used[index] += 1;
        };
    };
    for(int i = 0;i < 7;i++){
        used[i] += (*hand)[i] + (*hand)[i+7];
        if(total[i] < used[i]){
            std::cout<<"error: too many pieces of type "<<i<<std::endl;
            return -1;
        };
    };
    for(int i = 0;i < 7;i++){
        (*hand)[i+7] += total[i] - used[i];
    };
    return 0;
};
#endif
