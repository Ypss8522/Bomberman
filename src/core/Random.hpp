#pragma once
#include <random>

namespace bm {

// Singleton con generador Mersenne Twister.
class Random {
public:
    static Random& instance() {
        static Random r;
        return r;
    }
    Random(const Random&) = delete;
    Random& operator=(const Random&) = delete;

    int range(int lo, int hi) {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(gen_);
    }
    bool chance(double p) {
        std::bernoulli_distribution dist(p);
        return dist(gen_);
    }

private:
    Random() : gen_(std::random_device{}()) {}
    std::mt19937 gen_;
};

}  // namespace bm
