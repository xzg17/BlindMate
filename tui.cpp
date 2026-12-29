/* ついたて詰将棋の完全性検査 (TUI)。検査の中身は verify.hpp
   build (Linux / macOS)     : g++ -O2 -std=c++17 -o bmc_tui tui.cpp
   build (Windows, MinGW-w64): g++ -O2 -std=c++17 -static -o bmc_tui.exe tui.cpp
   Windows は Windows 10 以降の Windows Terminal / コンソール (ANSI エスケープ対応) を想定する。

   [.] を押すと次を調べる(手数 N は設定行で指定)。
     ① N 手以内で詰む ② N-2 手以内では詰まない ③ その作意に沿って、攻方の各手番で作意以外の手
       (反則になる手も含む)が手数制限なしで詰まない
     N が偶数なら玉方の手番(攻方の王手が掛かっている局面)として調べる。
     N = 0 なら最短手数を求めてから、同じように③を調べる。
   結果の全文は bmc_result.txt に書き出す。 */
#include <cctype>
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "piece.hpp"
#include "read.hpp"
#include "verify.hpp"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

/* ---------------- 端末の入出力(OS ごとの違いはここだけ) ---------------- */

enum KeyCode{KEY_NONE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_DEL, KEY_CHAR};
struct Key{
    KeyCode code;
    char ch;
};

#ifdef _WIN32
static HANDLE h_in;
static DWORD original_in_mode;
static DWORD original_out_mode;
static UINT original_out_cp;

void term_init(){
    h_in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE h_out = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleMode(h_in, &original_in_mode);
    GetConsoleMode(h_out, &original_out_mode);
    original_out_cp = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
    SetConsoleMode(h_out, original_out_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
};
void term_raw(){
    SetConsoleMode(h_in, original_in_mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
};
void term_cooked(){
    SetConsoleMode(h_in, original_in_mode);
};
void term_restore(){
    SetConsoleMode(h_in, original_in_mode);
    SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), original_out_mode);
    SetConsoleOutputCP(original_out_cp);
};
Key read_key(){
    Key k = {KEY_NONE, 0};
    INPUT_RECORD record;
    DWORD events;
    while(true){
        ReadConsoleInput(h_in, &record, 1, &events);
        if(record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown){
            continue;
        };
        WORD vk = record.Event.KeyEvent.wVirtualKeyCode;
        char c = record.Event.KeyEvent.uChar.AsciiChar;
        if(vk == VK_UP){
            k.code = KEY_UP;
        }else if(vk == VK_DOWN){
            k.code = KEY_DOWN;
        }else if(vk == VK_LEFT){
            k.code = KEY_LEFT;
        }else if(vk == VK_RIGHT){
            k.code = KEY_RIGHT;
        }else if(vk == VK_DELETE){
            k.code = KEY_DEL;
        }else if(c != 0){
            k.code = KEY_CHAR;
            k.ch = c;
        }else{
            continue;
        };
        return k;
    };
};
#else
static struct termios original_termios;
void term_init(){
    tcgetattr(STDIN_FILENO, &original_termios);
};
void term_raw(){
    struct termios raw = original_termios;
    /* 1文字ずつ読み、エコーしない。Ctrl-C は効くように ISIG は残す */
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
};
void term_cooked(){
    /* 先に打たれた文字を捨てないよう TCSANOW で切り替える */
    tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
};
void term_restore(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
};
static int read_byte(){
    unsigned char c;
    if(read(STDIN_FILENO, &c, 1) != 1){
        return -1;
    };
    return c;
};
Key read_key(){
    Key k = {KEY_NONE, 0};
    while(true){
        int c = read_byte();
        if(c < 0){
            k.code = KEY_DEL;
            return k;
        };
        if(c == 0x1b){
            /* ESC [ A/B/C/D (矢印), ESC [ 3 ~ (Delete) */
            int c1 = read_byte();
            if(c1 != '[' && c1 != 'O'){
                continue;
            };
            int c2 = read_byte();
            if(c2 == 'A'){
                k.code = KEY_UP;
            }else if(c2 == 'B'){
                k.code = KEY_DOWN;
            }else if(c2 == 'C'){
                k.code = KEY_RIGHT;
            }else if(c2 == 'D'){
                k.code = KEY_LEFT;
            }else if(c2 == '3'){
                read_byte(); /* '~' */
                k.code = KEY_DEL;
            }else{
                continue;
            };
            return k;
        };
        if(c == 0x7f || c == 0x04){
            /* Backspace / Ctrl-D も終了として扱う(Delete キーが無い端末向け) */
            k.code = KEY_DEL;
            return k;
        };
        k.code = KEY_CHAR;
        k.ch = (char)c;
        return k;
    };
};
static void on_signal(int sig){
    term_restore();
    std::cout << "\033[0m\n";
    std::_Exit(128 + sig);
};
#endif

/* ---------------- 画面 ---------------- */

/* 盤上と持駒の駒の数(玉を除く)。飛角金銀桂香歩 */
constexpr unsigned char piece_total[7] = {2, 2, 4, 4, 4, 4, 18};

char key_r = 0, key_c = 0, key_mode = 0;
int ill_count = DEFAULT_ILL;     /* 反則宣告(指し直し)の回数 0〜9。ILL_INF_SETTING なら無制限 */
bool showing_result = false;     /* 解を表示中。[.] で求解前の画面に戻る */
int target_ply = 0;              /* 手数 N。0 は最短手数を求める。偶数は玉方の手番 */
int verify_until = 0;             /* ③を調べる最後の手目。0 は詰みまで */
#define ILL_INF_SETTING 10       /* 反則の設定値 10 は無制限(画面では「無」) */
#define ILL_MAX 11
#define PLY_MAX 1000
#define TUI_LINE_WIDTH 72        /* 手順を折り返す表示幅(半角換算) */
#define TUI_LINE_MAX 8           /* 手順の折り返し表示の最大行数 */
#define TUI_COOK_MAX 6           /* 画面に並べる余詰の手番の最大数 */
#define RESULT_FILE "bmc_result.txt"

#define KEY_MODE_BOARD 0         /* 盤面編集 */
#define KEY_MODE_HAND  1         /* 攻方持駒 */
#define KEY_MODE_LIMIT 2         /* 反則・手数・余詰検査の範囲 */
#define STATUS_ROW 5
#define RESULT_ROW 23

/* 長い手順を空白で折り返す。UTF-8 の多バイト文字(全角)は幅2として数える */
int print_line_wrapped(const std::string & line, const std::string & indent){
    std::size_t i = 0;
    int line_count = 0;
    int width = 0;
    std::string buf = u8"";
    std::cout << indent;
    while(i < line.size()){
        std::size_t j = line.find(' ', i);
        std::string token = (j == std::string::npos) ? line.substr(i) : line.substr(i, j-i+1);
        int token_width = 0;
        for(std::size_t k = 0;k < token.size();k++){
            unsigned char b = (unsigned char)token[k];
            if(b < 0x80){
                token_width += 1;
            }else if(0xC0 <= b){
                token_width += 2;
            };
        };
        if(0 < width && TUI_LINE_WIDTH < width + token_width){
            std::cout << buf << "\n";
            line_count += 1;
            if(TUI_LINE_MAX <= line_count){
                std::cout << indent << u8"... 以下略 (" << RESULT_FILE << u8" を参照)\n";
                return line_count;
            };
            std::cout << indent << u8"  ";
            buf = u8"";
            width = 2;
        };
        buf += token;
        width += token_width;
        if(j == std::string::npos){
            break;
        };
        i = j + 1;
    };
    std::cout << buf << "\n";
    return line_count + 1;
};

inline int ill_value(){
    return (ill_count == ILL_INF_SETTING) ? ILL_UNLIMITED : ill_count;
};
inline std::string ill_text(){
    return (ill_count == ILL_INF_SETTING) ? std::string(u8"無") : std::to_string(ill_count);
};

/* 設定行。値の桁数で列がずれるので、カーソルを置く列は描画のたびに計算する */
int status_col_ill = 6, status_col_ply = 14, status_col_until = 22;
inline int digits(int v){
    return (v < 10) ? 1 : ((v < 100) ? 2 : 3);
};
void draw_status(){
    status_col_ill = 6;                                        /* "反則:" */
    status_col_ply = status_col_ill + ((ill_count == ILL_INF_SETTING) ? 2 : digits(ill_count)) + 2 + 5; /* ", 手数:" */
    status_col_until = status_col_ply + digits(target_ply) + 2 + 9; /* ", 余詰検査:" */
    std::cout << u8"\033[" << STATUS_ROW << ";1H\033[K";
    std::cout << u8"反則:" << ill_text() << u8", 手数:" << target_ply << u8", 余詰検査:" << verify_until;
    std::string note = (target_ply == 0) ? u8"手数0=最短手数を求める"
                     : ((target_ply % 2 == 0) ? u8"偶数=玉方の手番" : u8"奇数=攻方の手番");
    if(ill_count == ILL_INF_SETTING){
        note += u8", 反則無=無制限";
    };
    note += (verify_until == 0) ? u8", 余詰検査0=詰みまで" : (u8", 余詰検査は" + std::to_string(verify_until) + u8"手目まで");
    std::cout << u8"  (" << note << u8")";
};

inline int piece_kind(unsigned char p){
    if(p == B_ROOK || p == BP_ROOK || p == W_ROOK || p == WP_ROOK){
        return 0;
    }else if(p == B_BISHOP || p == BP_BISHOP || p == W_BISHOP || p == WP_BISHOP){
        return 1;
    }else if(p == B_GOLD || p == W_GOLD){
        return 2;
    }else if(p == B_SILVER || p == BP_SILVER || p == W_SILVER || p == WP_SILVER){
        return 3;
    }else if(p == B_KNIGHT || p == BP_KNIGHT || p == W_KNIGHT || p == WP_KNIGHT){
        return 4;
    }else if(p == B_LANCE || p == BP_LANCE || p == W_LANCE || p == WP_LANCE){
        return 5;
    }else if(p == B_PAWN || p == BP_PAWN || p == W_PAWN || p == WP_PAWN){
        return 6;
    };
    return -1;
};

inline unsigned char delete_piece(char r, char c, unsigned char *board, unsigned char *remain){
    unsigned char p = board[r*9+c];
    int k = piece_kind(p);
    if(0 <= k){
        remain[k] += 1;
    };
    board[r*9+c] = EMPTY;
    return p;
};

void draw_hand(const unsigned char *remain, const unsigned char *black_hand){
    for(int row:{6, 19}){
        const unsigned char *h = (row == 6) ? remain : black_hand;
        std::cout << u8"\033[" << row << ";1H";
        std::cout << (row == 6 ? u8"残り：" : u8"持駒：") << u8"飛0角0金0銀0桂0香0歩00";
        for(int c = 0;c < 6;c++){
            std::cout << u8"\033[" << row << ";" << 9+c*3 << "H" << (int)h[c];
        };
        std::cout << u8"\033[" << row << ";27H" << (int)(h[6]/10) << (int)(h[6]%10);
    };
};

void draw_board(const unsigned char *board, const unsigned char *remain, const unsigned char *black_hand){
    /* 画面と、溢れてスクロールした分も消してから描く */
    std::cout << u8"\033[H\033[2J\033[3J\033[1;1H";
    std::cout << u8"ついたて詰将棋 完全性検査 (df-pn)\n";
    std::cout << u8"[0]モード切替(盤面/持駒/反則・手数・余詰検査)  [.]検査  [/]sfen入力  [-]盤面リセット  [Del]終了\n";
    std::cout << u8"\033[7;1H";
    std::cout << str_board(board);
    std::cout << u8"\n";
    std::cout << u8"Q:玉 A:飛 S:角 D:金 F:銀 G:桂 H:香 J:歩 Z:龍 X:馬 C:全 V:圭 B:杏 N:と\n";
    std::cout << u8"大文字=玉方 小文字=攻方 Space=削除 / 持駒・設定は↑↓で増減、←→で移動\n";
    draw_hand(remain, black_hand);
    draw_status();
};

void place_cursor(){
    if(key_mode == KEY_MODE_BOARD){
        std::cout << u8"\033[" << 9+key_r << ";" << 3+key_c*3 << "H";
    }else if(key_mode == KEY_MODE_HAND){
        std::cout << u8"\033[19;" << ((key_c < 6) ? 9+key_c*3 : 28) << "H";
    }else{
        int col = (key_c == 0) ? status_col_ill : ((key_c == 1) ? status_col_ply : status_col_until);
        std::cout << u8"\033[" << STATUS_ROW << ";" << col << "H";
    };
    std::cout << std::flush;
};

/* キー(小文字)と駒。大文字なら玉方の駒、小文字なら攻方の駒 */
struct PieceKey{
    char key;
    unsigned char black;
    unsigned char white;
};
constexpr PieceKey piece_keys[] = {
    {'a', B_ROOK, W_ROOK}, {'s', B_BISHOP, W_BISHOP}, {'d', B_GOLD, W_GOLD}, {'f', B_SILVER, W_SILVER},
    {'g', B_KNIGHT, W_KNIGHT}, {'h', B_LANCE, W_LANCE}, {'j', B_PAWN, W_PAWN},
    {'z', BP_ROOK, WP_ROOK}, {'x', BP_BISHOP, WP_BISHOP}, {'c', BP_SILVER, WP_SILVER},
    {'v', BP_KNIGHT, WP_KNIGHT}, {'b', BP_LANCE, WP_LANCE}, {'n', BP_PAWN, WP_PAWN},
};

/* 盤面編集で駒を置く。置ける駒が残っていなければ元の駒に戻す */
void put_piece(char ch, unsigned char *board, unsigned char *remain){
    char lower = (char)std::tolower((unsigned char)ch);
    bool white = std::isupper((unsigned char)ch);
    if(lower == 'q'){
        /* Q = 玉方(後手)の玉、q = 攻方(先手)の玉(双玉)。どちらも盤上に1つだけ。
           (以前は大文字・小文字を区別せず、常に玉方の玉を置いていた) */
        const unsigned char king = white ? W_KING : B_KING;
        delete_piece(key_r, key_c, board, remain);
        for(int i = 0;i < 81;i++){
            if(board[i] == king){
                board[i] = EMPTY;
            };
        };
        board[key_r*9+key_c] = king;
        return;
    };
    for(const PieceKey & pk:piece_keys){
        if(pk.key != lower){
            continue;
        };
        unsigned char old = delete_piece(key_r, key_c, board, remain);
        int k = piece_kind(pk.black);
        if(0 < remain[k]){
            board[key_r*9+key_c] = white ? pk.white : pk.black;
            remain[k] -= 1;
        }else{
            int ok = piece_kind(old);
            if(0 <= ok){
                remain[ok] -= 1;
            };
            board[key_r*9+key_c] = old;
        };
        return;
    };
};

/* 画面の盤(81マス)・持駒を探索用の形に直す */
void to_calc(const unsigned char *board, const unsigned char *remain, const unsigned char *black_hand,
             board_type *calc_board, hand_type *all_hand){
    for(int i = 0;i < 7;i++){
        (*all_hand)[i] = black_hand[i];
        (*all_hand)[7+i] = remain[i];
    };
    board_type b = INIT_POS;
    *calc_board = b;
    transcript_board(board, calc_board);
};

/* sfen を読み込んで画面の盤・持駒にする。盤上と攻方の持駒に無い駒は玉方の持駒とする */
bool load_sfen(const std::string & text, unsigned char *board, unsigned char *remain, unsigned char *black_hand,
               std::string *error){
    std::istringstream ss(text);
    std::vector<std::string> t;
    std::string w;
    while(ss >> w){
        t.push_back(w);
    };
    if(!t.empty() && t[0] == "sfen"){
        t.erase(t.begin());
    };
    if(t.empty()){
        *error = u8"空です";
        return false;
    };
    std::string sfen_board = t[0];
    std::string sfen_hand = "-";
    if(3 <= t.size() && (t[1] == "b" || t[1] == "w")){
        sfen_hand = t[2];
    }else if(2 <= t.size()){
        sfen_hand = t[1];
    };
    board_type calc_board;
    hand_type hand;
    if(read_board(sfen_board, &calc_board) || read_hand(sfen_hand, &hand)){
        *error = u8"sfen を読めません";
        return false;
    };
    unsigned char new_board[81];
    transcript_board_inv(new_board, &calc_board);
    int count[7] = {0, 0, 0, 0, 0, 0, 0};
    for(int i = 0;i < 81;i++){
        int k = piece_kind(new_board[i]);
        if(0 <= k){
            count[k] += 1;
        };
    };
    for(int k = 0;k < 7;k++){
        if(piece_total[k] < count[k] + hand[k]){
            *error = u8"駒の数が多すぎます";
            return false;
        };
    };
    for(int i = 0;i < 81;i++){
        board[i] = new_board[i];
    };
    for(int k = 0;k < 7;k++){
        black_hand[k] = hand[k];
        remain[k] = piece_total[k] - count[k] - hand[k];
    };
    return true;
};

/* 検査を行い、画面に要点を、ファイルに全文を出す */
void run_and_show(const unsigned char *board, const unsigned char *remain, const unsigned char *black_hand){
    board_type calc_board;
    hand_type all_hand;
    to_calc(board, remain, black_hand, &calc_board, &all_hand);
    auto progress = [](const std::string & msg){
        std::cout << u8"\033[" << RESULT_ROW << ";1H\033[0J" << u8"検査中: " << msg << std::flush;
    };
    progress(u8"開始");
    VerifyReport r = run_verify(calc_board, all_hand, target_ply, ill_value(), verify_until,
                              std::vector<std::string>(), progress);
    std::ostringstream full;   /* ファイルに書く全文 */
    std::ostringstream screen; /* 画面に出す要点 */
    bool white = r.white_first;
    full << u8"局面: sfen " << to_sfen(calc_board, all_hand, !white) << "\n";
    full << u8"反則宣告 " << ((ill_count == ILL_INF_SETTING) ? std::string(u8"無制限") : (ill_text() + u8"回"))
         << u8" / 手数 " << target_ply
         << (verify_until ? (u8" / 余詰検査は" + std::to_string(verify_until) + u8"手目まで") : std::string("")) << "\n";
    std::string verdict;
    if(r.invalid){
        verdict = u8"エラー: " + r.error;
    }else if(!r.found_shortest && r.error != ""){
        verdict = u8"結果: 不完全 (" + r.error + ")";
    }else{
        if(r.found_shortest){
            screen << u8"最短 " << r.mate_ply << u8"手詰 (" << (white ? u8"玉方の手番" : u8"攻方の手番") << ")\n";
        };
        screen << u8"① " << r.mate_ply << u8"手以内: " << (r.mate_within ? u8"詰む" : u8"詰まない");
        if(r.mate_within && !r.found_shortest && 0 < r.mate_ply - 2){
            screen << u8"   ② " << (r.mate_ply - 2) << u8"手以内: " << (r.no_mate_within_n2 ? u8"詰まない" : u8"詰む");
        };
        screen << "\n";
        if(!r.mate_within){
            verdict = u8"結果: 不完全 (" + std::to_string(r.mate_ply) + u8"手以内で詰まない)";
        }else if(!r.no_mate_within_n2){
            verdict = u8"結果: 不完全 (最短 " + std::to_string(r.shorter_ply) + u8"手で詰む)";
            full << screen.str() << u8"短い詰み: " << r.shorter_line << "\n";
        }else if(!r.walked){
            verdict = u8"結果: 判定できず (残り手数どおりに進む作意が見つかりません)";
        }else{
            for(const std::string & n:r.notes){
                screen << u8"作意から外した応手: " << n << "\n";
            };
            if(r.cook_turns){
                screen << u8"③ 作意以外にも詰む手があった手番: " << r.cook_turns << u8" (* が作意)\n";
                int shown = 0;
                for(const std::string & l:r.cook_lines){
                    if(TUI_COOK_MAX <= shown){
                        screen << u8"    ... 他 " << (r.cook_lines.size() - shown) << u8"手番 (" << RESULT_FILE << u8" を参照)\n";
                        break;
                    };
                    screen << u8"  " << l << "\n";
                    shown += 1;
                };
                verdict = u8"結果: 不完全 (作意上に余詰あり)";
            }else{
                screen << u8"③ 作意上の" << (verify_until ? (std::to_string(verify_until) + u8"手目までの") : std::string(""))
                       << u8"全手番で余詰なし\n";
                verdict = u8"結果: 完全 (" + std::to_string(r.mate_ply) + u8"手詰)";
            };
        };
    };
    if(!r.no_mate_within_n2 || r.invalid || !r.mate_within){
        if(r.invalid || !r.mate_within){
            full << screen.str();
        };
    }else{
        full << screen.str();
        full << u8"③ 作意に沿った余詰の検査:\n";
        for(const std::string & l:r.lines){
            full << l << "\n";
        };
        for(const std::string & n:r.notes){
            full << u8"作意から外した応手: " << n << "\n";
        };
        full << u8"作意: " << r.main_line << "\n";
    };
    full << verdict << "\n";
    std::ofstream file(RESULT_FILE);
    file << full.str();
    file.close();

    draw_board(board, remain, black_hand);
    std::cout << u8"\033[" << RESULT_ROW << ";1H\033[0J";
    std::cout << screen.str();
    if(!r.no_mate_within_n2 && r.shorter_line != ""){
        std::cout << u8"短い詰み:\n";
        print_line_wrapped(r.shorter_line, u8"    ");
    };
    if(r.walked && r.main_line != ""){
        std::cout << u8"作意:\n";
        print_line_wrapped(r.main_line, u8"    ");
    };
    std::cout << verdict << u8"   (全文: " << RESULT_FILE << ")\n";
    std::cout << u8"[.] で求解前の画面に戻る" << std::flush;
    showing_result = true;
};

int main(){
    term_init();
    #ifndef _WIN32
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);
    #endif
    log_enabled = false;
    unsigned char board[81];
    unsigned char remain[7];
    unsigned char black_hand[7] = {0, 0, 0, 0, 0, 0, 0};
    for(int k = 0;k < 7;k++){
        remain[k] = piece_total[k];
    };
    for(int i = 0;i < 81;i++){
        board[i] = EMPTY;
    };
    term_raw();
    draw_board(board, remain, black_hand);
    place_cursor();
    while(true){
        Key k = read_key();
        if(k.code == KEY_DEL){
            break;
        };
        bool redraw = false;
        if(showing_result){
            /* 解の表示中は [.] で求解前の画面に戻る(ほかのキーは受け付けない) */
            if(k.code == KEY_CHAR && k.ch == '.'){
                showing_result = false;
                draw_board(board, remain, black_hand);
                place_cursor();
            };
            continue;
        };
        if(k.code == KEY_CHAR && k.ch == '.'){
            run_and_show(board, remain, black_hand);
            continue;
        }else if(k.code == KEY_CHAR && k.ch == '/'){
            /* sfen を1行で入力する */
            term_cooked();
            std::cout << u8"\033[" << RESULT_ROW << ";1H\033[0J" << u8"sfen を入力 (空行で取り消し):\n> " << std::flush;
            std::string text;
            std::getline(std::cin, text);
            term_raw();
            std::string error;
            redraw = true;
            if(text.find_first_not_of(" \t\r") != std::string::npos){
                if(!load_sfen(text, board, remain, black_hand, &error)){
                    draw_board(board, remain, black_hand);
                    std::cout << u8"\033[" << RESULT_ROW << ";1H\033[0J" << u8"エラー: " << error << "\n";
                    redraw = false;
                };
            };
        }else if(k.code == KEY_CHAR && k.ch == '-'){
            /* 盤面リセット: 盤と攻方の持駒を空にする(設定はそのまま) */
            for(int i = 0;i < 81;i++){
                board[i] = EMPTY;
            };
            for(int c = 0;c < 7;c++){
                remain[c] = piece_total[c];
                black_hand[c] = 0;
            };
            key_r = 0;
            key_c = 0;
            key_mode = KEY_MODE_BOARD;
            draw_board(board, remain, black_hand);
        }else if(k.code == KEY_CHAR && k.ch == '0'){
            key_r = 0;
            key_c = 0;
            key_mode = (key_mode + 1) % 3;
        }else if(key_mode == KEY_MODE_BOARD){
            if(k.code == KEY_UP){
                key_r = (key_r + 8) % 9;
            }else if(k.code == KEY_DOWN){
                key_r = (key_r + 1) % 9;
            }else if(k.code == KEY_LEFT){
                key_c = (key_c + 8) % 9;
            }else if(k.code == KEY_RIGHT){
                key_c = (key_c + 1) % 9;
            }else if(k.code == KEY_CHAR && k.ch == ' '){
                delete_piece(key_r, key_c, board, remain);
                redraw = true;
            }else if(k.code == KEY_CHAR && std::isalpha((unsigned char)k.ch)){
                put_piece(k.ch, board, remain);
                redraw = true;
            };
        }else if(key_mode == KEY_MODE_HAND){
            if(k.code == KEY_UP && 0 < remain[(int)key_c]){
                remain[(int)key_c] -= 1;
                black_hand[(int)key_c] += 1;
            }else if(k.code == KEY_DOWN && 0 < black_hand[(int)key_c]){
                remain[(int)key_c] += 1;
                black_hand[(int)key_c] -= 1;
            }else if(k.code == KEY_LEFT){
                key_c = (key_c + 6) % 7;
            }else if(k.code == KEY_RIGHT){
                key_c = (key_c + 1) % 7;
            };
        }else if(key_mode == KEY_MODE_LIMIT){
            /* key_c == 0: 反則(0〜9) / 1: 手数(0〜999) / 2: 余詰検査の手目(0〜999) */
            int delta = (k.code == KEY_UP) ? 1 : ((k.code == KEY_DOWN) ? -1 : 0);
            if(key_c == 0){
                ill_count = (ill_count + delta + ILL_MAX) % ILL_MAX;
            }else if(key_c == 1){
                target_ply = (target_ply + delta + PLY_MAX) % PLY_MAX;
            }else if(verify_until == 0 && delta < 0){
                /* 0 から下げたときは 999 でなく、設定中の手数にする */
                verify_until = target_ply;
            }else{
                verify_until = (verify_until + delta + PLY_MAX) % PLY_MAX;
            };
            if(k.code == KEY_LEFT){
                key_c = (key_c + 2) % 3;
            }else if(k.code == KEY_RIGHT){
                key_c = (key_c + 1) % 3;
            };
        };
        if(redraw){
            /* 盤面だけ描き直す(下の結果欄は残す) */
            std::cout << u8"\033[7;1H" << str_board(board);
        };
        draw_hand(remain, black_hand);
        draw_status();
        place_cursor();
    };
    term_restore();
    std::cout << u8"\033[" << 40 << ";1H\nExited.\n";
    return 0;
};
