#ifndef _INFO_HPP_
#define _INFO_HPP_

#include "move.hpp"



struct b_info{
    Move move;
    unsigned char piece;
    bool operator==(b_info const & info)const{
        return (this->move == info.move && this->piece == info.piece);
    };
};

template <> struct std::hash<b_info>{
    inline std::size_t operator()(const b_info & i)const{
        std::size_t move = std::hash<Move>()(i.move);
        std::size_t piece = std::hash<unsigned char>()(i.piece);
        return (move << 5) ^ piece;
    };
};


inline b_info make_b_info(Move move, unsigned char piece){
    b_info i;
    i.move = move;
    i.piece = piece;
    return i;
};
struct w_info{
    char position;
    char check;
    bool operator==(w_info const & info)const{
        return (position == info.position && check == info.check);
    };
};

template <> struct std::hash<w_info>{
    inline std::size_t operator()(const w_info & i)const{
        std::size_t piece = std::hash<char>()(i.position);
        std::size_t check = std::hash<char>()(i.check);
        return (piece << 2) ^ check;
    };
};


inline w_info make_w_info(char position, char check){
    w_info i;
    i.position = position;
    i.check = check;
    return i;
};


struct ans_info{
    bool illegal;
    bool is_b_info;
    b_info bi;
    w_info wi;
    bool operator==(ans_info const & info)const{
        if(illegal == info.illegal){
            if(illegal == true){
                return (this->bi.move == info.bi.move);
            };
        };
        if(is_b_info == info.is_b_info){
            if(is_b_info == true){
                return (this->bi == info.bi);
            }else{
                return (this->wi == info.wi);
            };
        }else{
            return false;
        };
    };
};

template <> struct std::hash<ans_info>{
    inline std::size_t operator()(const ans_info & i)const{
        if(i.illegal){
            return std::hash<bool>()(i.illegal);
        };
        if(i.is_b_info){
            return std::hash<b_info>()(i.bi);
        }else{
            return std::hash<w_info>()(i.wi);
        };
    };
};


template <> struct std::hash<std::vector<ans_info>>{
    inline std::size_t operator()(const std::vector<ans_info> & moves)const{
        int i, n;
        n = moves.size();
        std::size_t v = 0;
        for(i = 0;i < n;i++){
            v <<= 1;
            v ^= std::hash<ans_info>()(moves.at(i));
        };
        return v;
    };
};
inline ans_info make_bans_info(b_info bi){
    ans_info i;
    i.bi = bi;
    i.illegal = false;
    i.is_b_info = true;
    return i;
};
inline ans_info make_wans_info(w_info wi){
    ans_info i;
    i.wi = wi;
    i.illegal = false;
    i.is_b_info = false;
    return i;
};

inline ans_info make_ians_info(Move move){
    ans_info i;
    i.bi.move = move;
    i.illegal = true;
    return i;
};
#endif