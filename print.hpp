#ifndef _PRINT_HPP_
#define _PRINT_HPP_

#include <string>
#include "move.hpp"
#include "piece.hpp"
#include "info.hpp"


std::string s_num = "0987654321";
std::string s_abc = "zabcdefghi";
std::string S_piece = "ePLNSBRGK";

inline char convert_num(int i){
    return s_num[i % 10];
};
inline char convert_abc(int i){
    return s_abc[i / 10];
};
inline char convert_piece(int i){
    return S_piece[i];
};

int _clear_log(){
    std::ofstream file("log.txt");
    file << "";
    file.close();
    return 0;
};

int clear_log(){
    for(int i=0;i<100;i++){
        std::ofstream file("log"+std::to_string(i)+".txt", std::ios::binary | std::ios::ate);
        file << "";
        file.close();
    };
    return 0;
};
/* false にすると log_txt は何も書かない(逆算のように探索を大量に回すときに使う) */
bool log_enabled = true;
int log_txt(std::string str){
    if(!log_enabled){
        return 0;
    };
    for(int i=0;i<100;i++){
        std::ifstream ifile("log"+std::to_string(i)+".txt", std::ios::binary | std::ios::ate);
        std::streamsize size = ifile.tellg();
        ifile.close();
        if(1024*1024 <= size){
            continue;
        };
        std::ofstream file("log"+std::to_string(i)+".txt", std::ios::app);
        file << str;
        file.close();
        return 0;
    };
    return 0;
};
int _log_txt(std::string str){
    std::ifstream ifile("log.txt", std::ios::binary | std::ios::ate);
    std::streamsize size = ifile.tellg();
    ifile.close();
    if(1024*1024 <= size){
        return 0;
    };
    std::ofstream file("log.txt", std::ios::app);
    file << str;
    file.close();
    return 0;
};
inline std::string pos_to_coo(unsigned char pos){
    std::string coo = u8"";
    #if USE_WALL
    coo += std::to_string(10-pos%10);
    coo += std::to_string(pos/10-1);
    #else
    coo += std::to_string(9-pos%9);
    coo += std::to_string(pos/9+1);
    #endif
    return coo;
};

constexpr char short_piece_dict[31][4] = {
    u8"無",
    u8"歩", u8"香", u8"桂", u8"銀", u8"角", u8"飛", u8"金", u8"玉",
    u8"と", u8"杏", u8"圭", u8"全", u8"馬", u8"龍", u8"？", u8"？",
    u8"歩", u8"香", u8"桂", u8"銀", u8"角", u8"飛", u8"金", u8"玉", 
    u8"と", u8"杏", u8"圭", u8"全", u8"馬", u8"龍"
};

inline std::string black_move_to_capitao(Move move, unsigned char piece){
    unsigned char from = GET_MOVE_FROM(move);
    unsigned char to = GET_MOVE_TO(move);
    unsigned char type = GET_MOVE_TYPE(move);
    std::string capitao = pos_to_coo(to);
    if(type != DROP){
        capitao += short_piece_dict[piece];
    }else{
        capitao += short_piece_dict[from];
        capitao += u8"打";
    };
    if(type == PROMOTE){
        capitao += u8"成";
    };
    if(type != DROP){
        capitao += u8"<"+pos_to_coo(from);
    };
    return capitao;
};

inline std::string black_info_to_capitao(b_info info){
    if(info.piece == EMPTY){
        return u8";(ok)";
    };
    std::string capitao = u8";";
    return capitao + short_piece_dict[info.piece];
};

inline std::string white_info_to_capitao(w_info info){
    if((info.position == -1) && (info.check == 0)){
        return u8"(-)";
    };
    std::string capitao = u8"(";
    if(info.position != -1){
        capitao += pos_to_coo(info.position);
    };
    if(info.check == 1){
        capitao += u8"+";
    };
    return capitao + u8")";
};


int transcript_board(const unsigned char* graphic_board, board_type* calc_board){
    char r, c;
    for(r = 0;r < 9;r++){
        for(c = 0;c < 9;c++){
            #if USE_WALL
            (*calc_board)[r*10+c+21] = graphic_board[r*9+c];
            #else
            (*calc_board)[r*9+c] = graphic_board[r*9+c];
            #endif
        };
    };
    return 0;
};



int transcript_board_inv(unsigned char* graphic_board, const board_type* calc_board){
    char r, c;
    for(r = 0;r < 9;r++){
        for(c = 0;c < 9;c++){
            #if USE_WALL
            graphic_board[r*9+c] = (*calc_board)[r*10+c+21];
            #else
            graphic_board[r*9+c] = (*calc_board)[r*9+c];
            #endif
        };
    };
    return 0;
};

std::string str_board(const unsigned char* board){
    #ifdef APERY_PIECE
    constexpr char piece_dict[31][5] = {
        u8" ・",
        u8" 歩", u8" 香", u8" 桂", u8" 銀", u8" 角", u8" 飛", u8" 金", u8" 玉",
        u8" と", u8" 杏", u8" 圭", u8" 全", u8" 馬", u8" 龍", u8" ？", u8" ？",
        u8"v歩", u8"v香", u8"v桂", u8"v銀", u8"v角", u8"v飛", u8"v金", u8"v玉", 
        u8"vと", u8"v杏", u8"v圭", u8"v全", u8"v馬", u8"v龍"
    };
    #else
    #endif
    std::string board_str = u8"";
    board_str += u8"  ９ ８ ７ ６ ５ ４ ３ ２ １\n";
    board_str += u8"+---------------------------+\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[c]];};
    board_str += u8"|一\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[9+c]];};
    board_str += u8"|二\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[18+c]];};
    board_str += u8"|三\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[27+c]];};
    board_str += u8"|四\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[36+c]];};
    board_str += u8"|五\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[45+c]];};
    board_str += u8"|六\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[54+c]];};
    board_str += u8"|七\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[63+c]];};
    board_str += u8"|八\n";
    board_str += u8"|";
    for(char c = 0;c < 9;c++){board_str += (std::string)piece_dict[board[72+c]];};
    board_str += u8"|九\n";
    board_str += u8"+---------------------------+\n";
    return board_str;
};




inline std::string move_to_u8(Move move){
    unsigned char from = GET_MOVE_FROM(move);
    unsigned char to = GET_MOVE_TO(move);
    unsigned char type = GET_MOVE_TYPE(move);
    std::string s_move = u8"****";
    s_move[2] = convert_num((int)to);
    s_move[3] = convert_abc((int)to);
    if(type != DROP){
        s_move[0] = convert_num((int)from);
        s_move[1] = convert_abc((int)from);
    }else{
        s_move[0] = convert_piece((int)from);
    };
    if(type == PROMOTE){
        s_move += "+";
    };
    return s_move;
};


#endif