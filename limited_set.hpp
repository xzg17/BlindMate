#ifndef _LIMITED_SET_HPP_
#define _LIMITED_SET_HPP_

#include <cassert>
#include "config.hpp"
#define ITERATE_LIMITED_SET(valuename, setname) for(auto valuename=setname.begin; valuename != -1; valuename=setname.forward_linked_list[valuename])

//typename T should be signed char, signed short, signed int, signed long, signed long long

template <typename T, T N>
class limited_set{
    private:
    T backward_linked_list[N];
    /* 要素が入っているかのビット列。探索の内側で大量に作られるので、
       作るときに 0 で埋めるのは 64bit 語 (N+63)/64 個だけにする
       (以前は bool[N] を毎回 N 個埋めていた)。連結リストの配列は要素の分しか読まないので初期化しない。 */
    static constexpr int WORDS = (N + 63) / 64;
    unsigned long long bits[WORDS];
    T _size;
    const T end;
    inline void set_bit(T value, bool on){
        const unsigned long long m = 1ULL << (value & 63);
        if(on){
            bits[value >> 6] |= m;
        }else{
            bits[value >> 6] &= ~m;
        };
    };
    public:
    T begin;
    T forward_linked_list[N];
    limited_set():_size(0), end(-1), begin(-1){
        for(int i=0;i<WORDS;i++){
            bits[i] = 0;
        };
    };
    int count(const T value)const{
        if(0 <= value && value < N && ((this->bits[value >> 6] >> (value & 63)) & 1ULL)){
            return 1;
        }else{
            return 0;
        };
    };
    int insert(T value){
        assert(0 <= value && value < N);
        if(!this->count(value)){
            if(this->_size){
                forward_linked_list[value] = this->begin;
                backward_linked_list[this->begin] = value;
            }else{
                forward_linked_list[value] = -1;
            };
            this->begin = value;
            this->set_bit(value, true);
            this->_size += 1;
        };
        return 0;
    };
    int erase(T value){
        if(this->count(value)){
            if(value == this->begin){
                this->begin = forward_linked_list[this->begin];
            }else{
                const T pre_ = backward_linked_list[value];
                const T suc_ = forward_linked_list[value];
                forward_linked_list[pre_] = suc_;
                backward_linked_list[suc_] = pre_;
            };
            this->set_bit(value, false);
            this->_size -= 1;
        };
        return 0;
    };
};


#if USE_WALL
#define LIMITED_SET limited_set<signed short, 131>
#else
#define LIMITED_SET limited_set<signed char, 81>
#endif

#endif