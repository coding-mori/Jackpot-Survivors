#pragma once
#include <random>

class Random {
public:
	static float roll();
	static bool chance(float probability);
private:
	static std::mt19937& engine();
};