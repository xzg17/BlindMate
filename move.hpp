#ifndef _MOVE_HPP_
#define _MOVE_HPP_

#include <unordered_set>
#include <vector>
#include <algorithm>

#define GET_MOVE_FROM(move) move.from
#define GET_MOVE_TO(move) move.to
#define GET_MOVE_TYPE(move) move.type
#define SET_MOVE_FROM(move, num) move.from = num
#define SET_MOVE_TO(move, num) move.to = num
#define SET_MOVE_TYPE(move, num) move.type = num

#define NONPROMOTE 0
#define PROMOTE 1
#define DROP 2

#define LEGAL 0
#define ILLEGAL 4
#define UNDEFINED 8


struct Move{
    unsigned char from;//21~101 #if USE_WALL
    unsigned char to;//21~101 #if USE_WALL
    unsigned char type;//type:nonpromote, promote, drop, NULL
    bool operator==(Move const & move)const{
        return (from == move.from && to == move.to && (type) == (move.type));
    };
};

template <> struct std::hash<Move>{
    inline std::size_t operator()(const Move & move)const{
        /* from / to / type はそれぞれ 1 バイトに収まるので、重ならないように並べる。
           (旧実装の (!from) ^ to ^ type は from が常に非 0 のため実質 to ^ type で、
            値が 100 通り程度しかなく unordered_set のバケツが衝突していた) */
        return (std::size_t)move.from | ((std::size_t)move.to << 8) | ((std::size_t)move.type << 16);
    };
};

inline Move make_move(const int from, int to, int type){
    Move move;
    SET_MOVE_FROM(move, from);
    SET_MOVE_TO(move, to);
    move.type = type;
    return move;
};


/* 手の並び順(整列・二分探索用)。from / to / type を1つの数にまとめて比べる */
inline unsigned int move_key(const Move & m){
    return (unsigned int)m.from | ((unsigned int)m.to << 8) | ((unsigned int)m.type << 16);
};
inline bool operator<(const Move & a, const Move & b){
    return move_key(a) < move_key(b);
};

/* 手の集合。中身は整列済みの vector で、以前の std::unordered_set<Move> と同じ使い方ができる。
     insert   : 末尾に足すだけ(整列・重複除去はしない)
     finalize : 整列して重複を除く。生成関数は返す前に必ず呼ぶ
     count    : 整列済みを前提に二分探索
   要素ごとのメモリ確保もハッシュ計算もしないので、unordered_set より軽い。
   並び順が整列順に固定されるので、探索順も実行ごとに揺れない。 */
class MoveList{
    public:
    std::vector<Move> v;
    MoveList():v(){ v.reserve(32); };
    inline void insert(const Move & m){ v.push_back(m); };
    inline void finalize(){
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
    };
    inline int count(const Move & m)const{
        return std::binary_search(v.begin(), v.end(), m) ? 1 : 0;
    };
    inline std::size_t size()const{ return v.size(); };
    inline bool empty()const{ return v.empty(); };
    inline std::vector<Move>::const_iterator begin()const{ return v.begin(); };
    inline std::vector<Move>::const_iterator end()const{ return v.end(); };
};

#endif