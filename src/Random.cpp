#include "../include/Random.h"

std::mt19937& Random::engine() {
	static std::random_device rd;
	static std::mt19937 gen(rd());
	return gen;
}

float Random::roll() {
	static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
	return dist(engine());
}

bool Random::chance(float probability) {
	if (probability <= 0.0f) return false;
	if (probability >= 1.0f) return true;
	return roll() < probability;
}