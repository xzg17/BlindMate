/*
 * directions.hpp
 * このファイルの盤面表現と合法手生成は HiraganaSuisho の Board.py を C++ に移植したものです。
 *   https://github.com/tayayan/HiraganaSuisho
 *   Copyright (c) 2023 tayayan
 *   Released under the MIT license (本文は LICENSE を参照)
 * xzg17 による変更・追加部分: Copyright 2026 xzg17, MIT-0
 */
#ifndef _DIRECTIONS_HPP_
#define _DIRECTIONS_HPP_

#include "piece.hpp"
#include "limited_set.hpp"

//to_nums->insert(100]

#if USE_WALL

#define direction_N(board_num, to_nums) to_nums.insert(board_num - 10)
#define direction_S(board_num, to_nums) to_nums.insert(board_num + 10)
#define direction_EW(board_num, to_nums) to_nums.insert(board_num - 1);to_nums.insert(board_num + 1)
#define direction_NEW(board_num, to_nums) to_nums.insert(board_num - 11);to_nums.insert(board_num - 9)
#define direction_SEW(board_num, to_nums) to_nums.insert(board_num + 9);to_nums.insert(board_num + 11)
#define direction_KN(board_num, to_nums) to_nums.insert(board_num - 21);to_nums.insert(board_num - 19)
#define direction_KS(board_num, to_nums) to_nums.insert(board_num + 19);to_nums.insert(board_num + 21)
inline int _direction_PN(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num = board_num;
    while(1){
        num -= 10;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PS(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num = board_num;
    while(1){
        num += 10;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PEW(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num;
    num = board_num;
    while(1){
        num -= 1;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(1){
        num += 1;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PB(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num;
    num = board_num;
    while(1){
        num -= 11;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(1){
        num -= 9;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(1){
        num += 9;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(1){
        num += 11;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};

#else

inline int _direction_N(unsigned char board_num, LIMITED_SET *to_nums){
    if(9 <= board_num){
        to_nums->insert(board_num - 9);
    };
    return 0;
};
inline int _direction_S(unsigned char board_num, LIMITED_SET *to_nums){
    if(board_num <= 71){
        to_nums->insert(board_num + 9);
    };
    return 0;
};
inline int _direction_EW(unsigned char board_num, LIMITED_SET *to_nums){
    if(board_num % 9 != 0){
        to_nums->insert(board_num - 1);
    };
    if(board_num % 9 != 8){
        to_nums->insert(board_num + 1);
    };
    return 0;
};
inline int _direction_NEW(unsigned char board_num, LIMITED_SET *to_nums){
    if(9 <= board_num && board_num % 9 != 0){
        to_nums->insert(board_num - 10);
    };
    if(9 <= board_num && board_num % 9 != 8){
        to_nums->insert(board_num - 8);
    };
    return 0;
};
inline int _direction_SEW(unsigned char board_num, LIMITED_SET *to_nums){
    if(board_num <= 71 && board_num % 9 != 0){
        to_nums->insert(board_num + 8);
    };
    if(board_num <= 71 && board_num % 9 != 8){
        to_nums->insert(board_num + 10);
    };
    return 0;
};
inline int _direction_KN(unsigned char board_num, LIMITED_SET *to_nums){
    if(18 <= board_num && board_num % 9 != 0){
        to_nums->insert(board_num - 19);
    };
    if(18 <= board_num && board_num % 9 != 8){
        to_nums->insert(board_num - 17);
    };
    return 0;
};
inline int _direction_KS(unsigned char board_num, LIMITED_SET *to_nums){
    if(board_num < 80 && board_num % 9 != 0){
        to_nums->insert(board_num + 17);
    };
    if(board_num < 80 && board_num % 9 != 1){
        to_nums->insert(board_num + 19);
    };
    return 0;
};
inline int _direction_PN(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num = board_num;
    while(9 <= num){
        num -= 9;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PS(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num = board_num;
    while(num <= 71){
        num += 9;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PEW(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num;
    num = board_num;
    while(num % 9 != 0){
        num -= 1;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(num % 9 != 8){
        num += 1;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};
inline int _direction_PB(unsigned char board_num, LIMITED_SET *to_nums, const board_type *board){
    unsigned char num;
    num = board_num;
    while(9 <= num && num % 9 != 0){
        num -= 10;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(9 <= num && num % 9 != 8){
        num -= 8;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(num <= 71 && num % 9 != 0){
        num += 8;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    num = board_num;
    while(num <= 71 && num % 9 != 8){
        num += 10;
        to_nums->insert(num);
        if((*board)[num] != EMPTY){
            break;
        };
    };
    return 0;
};


#define direction_N(board_num, to_nums) _direction_N(board_num, &to_nums)
#define direction_S(board_num, to_nums) _direction_S(board_num, &to_nums)
#define direction_EW(board_num, to_nums) _direction_EW(board_num, &to_nums)
#define direction_NEW(board_num, to_nums) _direction_NEW(board_num, &to_nums)
#define direction_SEW(board_num, to_nums) _direction_SEW(board_num, &to_nums)
#define direction_KN(board_num, to_nums) _direction_KN(board_num, &to_nums)
#define direction_KS(board_num, to_nums) _direction_KS(board_num, &to_nums)
#endif
#define direction_PN(board_num, to_nums, board) _direction_PN(board_num, &to_nums, board)
#define direction_PS(board_num, to_nums, board) _direction_PS(board_num, &to_nums, board)
#define direction_PEW(board_num, to_nums, board) _direction_PEW(board_num, &to_nums, board)
#define direction_PB(board_num, to_nums, board) _direction_PB(board_num, &to_nums, board)

#endif