/* 指定手数の作の完全性を調べる (CUI)。検査の中身は verify.hpp
   build: g++ -O2 -std=c++17 -o bmc_verify verify.cpp
   usage: bmc_verify [-r 反則宣告回数(inf で無制限)] [-k K] <手数N> <sfen-board> [sfen-hand] ["作意"]
          bmc_verify [-r 反則宣告回数] [-k K] <手数N> sfen <board> <b|w> <hand> [n] ["作意"]
     ① N 手以内で詰む ② N-2 手以内では詰まない ③ 作意に沿って作意以外の手が詰まない
     N が偶数なら玉方の手番(攻方の王手が掛かっている局面)として調べる。N = 0 なら最短手数を求める。
     -k K: ③は K 手目までの攻方の手番だけ調べる */
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "piece.hpp"
#include "read.hpp"
#include "verify.hpp"

int main(int argc, char **argv){
    int ill = DEFAULT_ILL;
    int verify_until = 0;
    std::vector<std::string> args;
    for(int i = 1;i < argc;i++){
        std::string a = argv[i];
        if(a == "-r" && i+1 < argc){
            std::string v = argv[++i];
            ill = (v == "inf" || v == "-1") ? ILL_UNLIMITED : std::stoi(v);
        }else if(a == "-k" && i+1 < argc){
            verify_until = std::stoi(argv[++i]);
        }else{
            args.push_back(a);
        };
    };
    if(args.size() < 2){
        std::cout << "usage: " << argv[0] << " [-r ill] [-k K] <N> <sfen-board> [sfen-hand] [main-line]\n";
        std::cout << "       " << argv[0] << " [-r ill] [-k K] <N> sfen <board> <b|w> <hand> [n] [main-line]\n";
        return 1;
    };
    int mate_ply = std::stoi(args[0]);
    std::string sfen_board, sfen_hand = "-", main_line = "";
    if(args[1] == "sfen"){
        if(args.size() < 5){
            std::cout << u8"エラー: sfen <board> <b|w> <hand> [n] の形で指定してください\n";
            return 1;
        };
        sfen_board = args[2];
        sfen_hand = args[4];
        std::size_t k = 5;
        if(k < args.size() && args[k].find_first_not_of("0123456789") == std::string::npos){
            k += 1;
        };
        if(k < args.size()){
            main_line = args[k];
        };
    }else{
        sfen_board = args[1];
        if(2 < args.size()){
            sfen_hand = args[2];
        };
        if(3 < args.size()){
            main_line = args[3];
        };
    };
    board_type board;
    hand_type hand;
    if(read_board(sfen_board, &board) || read_hand(sfen_hand, &hand) || fill_rest_to_white(&board, &hand)){
        return 1;
    };
    std::vector<std::string> line;
    {
        std::istringstream ss(main_line);
        std::string t;
        while(ss >> t){
            line.push_back(t);
        };
    };
    std::cout << u8"局面: " << sfen_board << " " << sfen_hand << u8" / 想定 " << mate_ply << u8"手 / 反則宣告 " << (ill == ILL_UNLIMITED ? std::string(u8"無制限") : (std::to_string(ill) + u8"回"))
              << (verify_until ? (u8" / ③は" + std::to_string(verify_until) + u8"手目まで") : std::string("")) << std::endl;
    VerifyReport r = run_verify(board, hand, mate_ply, ill, verify_until, line, [](const std::string &){});
    if(r.invalid){
        std::cout << u8"エラー: " << r.error << "\n";
        return 1;
    };
    if(r.found_shortest){
        std::cout << u8"最短 " << r.mate_ply << u8"手詰 (" << (r.white_first ? u8"玉方の手番" : u8"攻方の手番") << ")\n";
    }else if(r.error != ""){
        std::cout << u8"結果: 不完全 (" << r.error << ")\n";
        return 2;
    };
    std::cout << u8"① " << r.mate_ply << u8"手以内: " << (r.mate_within ? u8"詰む" : u8"詰まない") << "\n";
    if(!r.mate_within){
        std::cout << u8"結果: 不完全 (" << r.mate_ply << u8"手以内で詰まない)\n";
        return 2;
    };
    if(!r.found_shortest){
        std::cout << u8"② " << (r.mate_ply - 2) << u8"手以内: " << (r.no_mate_within_n2 ? u8"詰まない" : u8"詰む") << "\n";
    };
    if(!r.no_mate_within_n2){
        std::cout << u8"結果: 不完全 (最短 " << r.shorter_ply << u8"手で詰む: " << r.shorter_line << ")\n";
        return 2;
    };
    std::cout << u8"③ 作意に沿った余詰の検査 (手数制限なし"
              << (verify_until ? (u8", " + std::to_string(verify_until) + u8"手目まで") : std::string("")) << ")\n";
    for(const std::string & l:r.lines){
        std::cout << l << "\n";
    };
    for(const std::string & n:r.notes){
        std::cout << u8"作意から外した応手: " << n << "\n";
    };
    if(!r.walked){
        std::cout << u8"結果: 判定できず (残り手数どおりに進む作意が見つかりません)\n";
        return 1;
    };
    std::cout << u8"作意以外にも詰む手があった手番: " << r.cook_turns << "\n";
    if(r.cook_turns){
        std::cout << u8"結果: 不完全 (作意上に余詰あり。* が作意)\n";
        return 2;
    };
    std::cout << u8"結果: 完全 (" << r.mate_ply << u8"手詰、作意上の"
              << (verify_until ? (std::to_string(verify_until) + u8"手目までの") : std::string("")) << u8"全手番で余詰なし)\n";
    return 0;
};
