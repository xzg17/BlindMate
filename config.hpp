#ifndef _CONFIG_HPP_
#define _CONFIG_HPP_

#define APERY_PIECE
//#define BIT_PIECE
#define USE_WALL 1
#define DEBUG 1
#define USE_ARRAY_BOARD 1
/* 1: 指し手生成にビットボード(bitboard.hpp)を使う / 0: 従来の配列による生成(enum_moves*.hpp) */
#ifndef USE_BITBOARD
#define USE_BITBOARD 1
#endif

#include <array>


#include <fstream>
#include <iostream>

typedef unsigned long long dfpn_int;
#define DFPN_INF 0xFFFFFFFFFFFFFFFF

#if USE_WALL
typedef std::array<unsigned char, 131> board_type;
#else
typedef std::array<unsigned char, 81> board_type;
#endif

typedef std::array<unsigned char, 14> hand_type;
#define CHECK_MAX 91

/* ---- 手数制限付き df-pn の既定値 ---- */
/* 手数は「実際に盤上で指された手」を数える(攻方の手も玉方の手も1手)。 */
/* 反則を宣告されて指し直す場合は手数に数えない(反則回数 ill のみ減る)。 */
#define DEFAULT_MAX_PLY 9
/* 攻方が使える反則宣告(指し直し)の回数 */
#define DEFAULT_ILL 9
/* 探索打ち切り用のノード数上限(0 で無制限) */
#define DEFAULT_NODE_LIMIT 0
/* 解が見つかったあとに初手の余詰を検証するか(0 で検証しない, 1 で検証する)。
   検証には手数制限なしの df-pn を使うので、打ち切り手数の指定は要らない。 */
#define DEFAULT_VERIFY 0
/* 手数制限なし df-pn の経路長(実質的な手数)の安全弁。
   ここを超えたら打ち切る(再帰が深くなりすぎてスタックを溢れさせないため)。 */
#define DEFAULT_DEPTH_LIMIT 4096

#endif
