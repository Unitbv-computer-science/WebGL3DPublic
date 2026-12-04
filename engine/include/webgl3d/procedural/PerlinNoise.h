#pragma once

#include <array>
#include <cstdint>

namespace webgl3d {

// Zgomot Perlin "improved" (Ken Perlin, 2002). Rezultatul e in intervalul [0, 1].
class PerlinNoise {
public:
    // Permutarea de referinta a lui Ken Perlin.
    PerlinNoise();
    // Permutare aleatoare determinata de seed (acelasi seed = acelasi teren).
    explicit PerlinNoise(std::uint32_t seed);

    double Noise(double x, double y, double z = 0.0) const;

    // Fractal Brownian Motion: suma de 'octaves' straturi de zgomot.
    // Fiecare strat are frecventa inmultita cu 'lacunarity' si amplitudinea cu 'persistence'.
    double Fbm(double x, double y, int octaves, double persistence = 0.5, double lacunarity = 2.0) const;

private:
    std::array<int, 512> p{};
};

} // namespace webgl3d
