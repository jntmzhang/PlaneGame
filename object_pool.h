#pragma once
#include <array>
#include <utility>

// [0,used) 始终是存活对象。回收会交换位置，不要跨帧持有元素地址或下标。
template<class T,std::size_t N>
class ObjectPool {
    std::array<T,N> storage{};
    std::size_t used=0;
public:
    bool add(T value){
        if(used==N)return false;
        storage[used++]=std::move(value);
        return true;
    }
    template<class Step>
    void update(Step alive){
        for(std::size_t i=0;i<used;){
            if(alive(storage[i])){++i;continue;}
            --used;
            if(i!=used)storage[i]=std::move(storage[used]);
        }
    }
    void clear(){used=0;}
    bool empty() const {return !used;}
    std::size_t size() const {return used;}
    T& operator[](std::size_t i){return storage[i];}
    auto begin(){return storage.begin();}
    auto end(){return storage.begin()+used;}
    auto begin() const {return storage.begin();}
    auto end() const {return storage.begin()+used;}
};
