#pragma once

#include <vector>

class Hasard {
public:
    explicit Hasard(unsigned graine);
    int tirer(int max);               
    void melanger(std::vector<int>& objets);
private:
    unsigned graine_;
    int tirages_ = 0;
};
