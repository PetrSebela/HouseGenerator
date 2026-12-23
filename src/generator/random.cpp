#include "random.hpp"

void Random::Init(int seed) {
    generator = std::mt19937(seed);
}

int Random::GetInt(int min, int max) {
    return std::uniform_int_distribution(min, max)(generator);
}

double Random::GetReal(double min, double max) {
    return std::uniform_real_distribution(min, max)(generator);
}
