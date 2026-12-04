#include "bloom_filter.h"
#include<iostream>

int main(){ 
    CP::bloom_filter<int> filter(3);
    for(int i = 1; i <= 5; ++i) {
        filter.add(i);
    }
    std::cout << filter.contains(21) << std::endl; // not have
    std::cout << filter.contains(5) << std::endl; // true positive
    std::cout << filter.contains(22) << std::endl; // false positive

}