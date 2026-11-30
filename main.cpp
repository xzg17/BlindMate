/* df-pn による ついたて詰将棋ソルバ (CUI)
   build: g++ -O2 -std=c++17 -o bmc main.cpp                                  */
#include <cstring>
#include <iostream>
#include <string>

#include "piece.hpp"
#include "read.hpp"
#include "solver.hpp"

void usage(const char *prog){
    std::cout << "usage: " << prog << " [options] <sfen-board> [sfen-hand]\n";
    std::cout << "  -p <n>   手数制限 (既定 " << DEFAULT_MAX_PLY << ")\n";
    std::cout << "  -r <n>   反則宣告の回数 (既定 " << DEFAULT_ILL << ")\n";
    std::cout << "  -n <n>   探索ノード数の上限 (0 で無制限, 既定 " << DEFAULT_NODE_LIMIT << ")\n";
    std::cout << "  -i       1,3,5,... と手数制限を伸ばして最短手数を求める\n";
    std::cout << "  -u       手数制限なしで詰みを探す (-p / -i は無視。最短手数とは限らない)\n";
    std::cout << "  -v       解の初手以外でも詰むか(初手の余詰)を手数制限なしで検証する\n";
    std::cout << "  -R       盤・持駒に現れない駒を玉方の持駒にしない\n";
    std::cout << "example: " << prog << " -p 5 9/9/9/9/9/9/9/9/4k1K2 -\n";
};

int main(int argc, char **argv){
    int max_ply = DEFAULT_MAX_PLY;
    int ill = DEFAULT_ILL;
    unsigned long long node_limit = DEFAULT_NODE_LIMIT;
    bool verify = (DEFAULT_VERIFY != 0);
    bool iterative = false;
    bool unlimited = false;
    bool fill_rest = true;
    std::string sfen_board = "";
    std::string sfen_hand = "-";
    int positional = 0;
    for(int i = 1;i < argc;i++){
        std::string arg = argv[i];
        if(arg == "-h" || arg == "--help"){
            usage(argv[0]);
            return 0;
        }else if(arg == "-p" && i+1 < argc){
            max_ply = std::stoi(argv[++i]);
        }else if(arg == "-r" && i+1 < argc){
            ill = std::stoi(argv[++i]);
        }else if(arg == "-n" && i+1 < argc){
            node_limit = std::stoull(argv[++i]);
        }else if(arg == "-v"){
            verify = true;
        }else if(arg == "-i"){
            iterative = true;
        }else if(arg == "-u"){
            unlimited = true;
        }else if(arg == "-R"){
            fill_rest = false;
        }else if(positional == 0){
            sfen_board = arg;
            positional += 1;
        }else if(positional == 1){
            sfen_hand = arg;
            positional += 1;
        }else{
            usage(argv[0]);
            return 1;
        };
    };
    if(sfen_board == ""){
        usage(argv[0]);
        return 1;
    };
    board_type on_board;
    hand_type hand;
    if(read_board(sfen_board, &on_board)){
        return 1;
    };
    if(read_hand(sfen_hand, &hand)){
        return 1;
    };
    if(fill_rest && fill_rest_to_white(&on_board, &hand)){
        return 1;
    };
    clear_log();

    unsigned char graphic_board[81];
    transcript_board_inv(graphic_board, &on_board);
    std::cout << str_board(graphic_board);
    std::cout << u8"攻方持駒: 飛" << (int)hand[0] << u8" 角" << (int)hand[1] << u8" 金" << (int)hand[2]
              << u8" 銀" << (int)hand[3] << u8" 桂" << (int)hand[4] << u8" 香" << (int)hand[5]
              << u8" 歩" << (int)hand[6] << "\n";
    std::cout << u8"玉方持駒: 飛" << (int)hand[7] << u8" 角" << (int)hand[8] << u8" 金" << (int)hand[9]
              << u8" 銀" << (int)hand[10] << u8" 桂" << (int)hand[11] << u8" 香" << (int)hand[12]
              << u8" 歩" << (int)hand[13] << "\n";
    if(unlimited){
        std::cout << u8"手数制限: なし / 反則宣告: " << ill << u8"回\n";
    }else{
        std::cout << u8"手数制限: " << max_ply << u8"手 / 反則宣告: " << ill << u8"回"
                  << (iterative ? u8" (反復深化)" : u8"") << "\n";
    };
    std::cout << u8"探索中..." << std::endl;

    SolveResult result = unlimited ?
        solve_unlimited(on_board, hand, ill, node_limit) :
        (iterative ?
            solve_iterative(on_board, hand, max_ply, ill, node_limit) :
            solve(on_board, hand, max_ply, ill, node_limit));

    if(result.invalid){
        std::cout << u8"エラー: 詰将棋として不正な初期局面です(玉方の玉が無い、または初手の前に既に王手)\n";
        return 1;
    };
    std::cout << u8"探索ノード数: " << result.node_count << "\n";
    std::cout << u8"探索局面数: " << result.board_count << "\n";
    std::cout << u8"展開回数: " << result.expansions << "\n";
    if(result.aborted){
        std::cout << u8"打ち切り: ノード数上限に達しました\n";
        return 0;
    };
    if(result.proved){
        if(unlimited){
            /* 手数制限なしの探索は最初に見つけた詰みで止まるので最短とは限らない */
            std::cout << u8"結果: " << result.mate_ply << u8"手詰(手数制限なし / 最短とは限らない)\n";
        }else{
            std::cout << u8"結果: " << result.mate_ply << u8"手詰(制限 " << result.max_ply << u8"手以内)\n";
        };
        std::cout << u8"手順(最長の変化 1本):\n";
        std::cout << u8"    " << result.line << "\n";
        if(verify && result.has_first_move){
            std::cout << u8"初手の余詰を検証中(手数制限なし)..." << std::endl;
            CookResult cook = verify_first_moves(on_board, hand, result.first_move, ill, node_limit);
            std::cout << u8"検証ノード数: " << cook.node_count << "\n";
            if(cook.cooks.empty()){
                std::cout << u8"初手の余詰: なし (他の初手 " << cook.no_mate_count
                          << u8"通りはいずれも詰まない)\n";
            }else{
                std::cout << u8"初手の余詰: " << cook.cooks.size() << u8"通り\n";
                for(const FirstMoveCheck & c:cook.cooks){
                    std::cout << u8"    " << c.label << u8" (" << c.mate_ply << u8"手詰)\n";
                };
            };
            if(cook.aborted){
                std::cout << u8"    打ち切り: " << cook.unknown_count << u8"通りの初手は判定できませんでした\n";
            };
        };
    }else if(result.disproved){
        if(unlimited){
            std::cout << u8"結果: 詰みません(手数制限なし)\n";
        }else{
            std::cout << u8"結果: " << result.max_ply << u8"手以内では詰みません\n";
        };
    }else{
        std::cout << u8"結果: 不明\n";
    };
    return 0;
};
