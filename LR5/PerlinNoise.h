#pragma once
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

using namespace std;

class PerlinNoise {
private:
    vector<int> permutation;
    unsigned seed;

    double fade(double t) const {
        return t * t * t * (t * (t * 6 - 15) + 10);
    }

    double lerp(double t, double a, double b) const {
        return a + t * (b - a);
    }

    double grad(int hash, double x, double y) const {
        int h = hash & 15;
        double u = (h < 8) ? x : y;
        double v = (h < 4) ? y : ((h == 12 || h == 14) ? x : 0.0);
        return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
    }

public:
    explicit PerlinNoise(unsigned seed = 0) : seed(seed) {
        mt19937 gen(seed);
        permutation.resize(256);
        for (int i = 0; i < 256; ++i) permutation[i] = i;
        shuffle(permutation.begin(), permutation.end(), gen);
        permutation.insert(permutation.end(), permutation.begin(), permutation.end());
    }

    double noise2D(double x, double y) const {
        int xi = static_cast<int>(floor(x)) & 255;
        int yi = static_cast<int>(floor(y)) & 255;

        double xf = x - floor(x);
        double yf = y - floor(y);

        double u = fade(xf);
        double v = fade(yf);

        int aa = permutation[permutation[xi] + yi];
        int ab = permutation[permutation[xi] + yi + 1];
        int ba = permutation[permutation[xi + 1] + yi];
        int bb = permutation[permutation[xi + 1] + yi + 1];

        double x1 = lerp(u, grad(aa, xf, yf), grad(ba, xf - 1, yf));
        double x2 = lerp(u, grad(ab, xf, yf - 1), grad(bb, xf - 1, yf - 1));

        return lerp(v, x1, x2);
    }

    double octaveNoise(double x, double y, int octaves = 4,
                       double persistence = 0.5, double scale = 1.0) const {
        double total = 0.0;
        double frequency = 1.0;
        double amplitude = 1.0;
        double maxValue = 0.0;

        for (int i = 0; i < octaves; ++i) {
            total += noise2D(x * scale * frequency, y * scale * frequency) * amplitude;
            maxValue += amplitude;
            amplitude *= persistence;
            frequency *= 2.0;
        }
        return total / maxValue;
    }
};
