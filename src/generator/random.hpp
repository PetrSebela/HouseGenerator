#pragma once
#include <random>

class Random {
    inline static std::mt19937 generator;
public:
    static void Init(int seed);
    static int GetInt(int min, int max);
    static double GetReal(double min, double max);
    static std::mt19937& GetGenerator() {return generator;}
};
