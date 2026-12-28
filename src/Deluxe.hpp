#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

namespace deluxe {
struct Rules {
    int lives = 3, energy = 11, drain = 2, weapon = 0, bossHealth = 2;
};
struct Progress {
    int stage = 0, lives = 3, weapon = 0, bonus = 0, skate = 0, cap = 12;
    std::array<int, 8> score{255, 255, 255, 255, 255, 255, 245, 245};
};
struct Piece {
    int id;
    const char *name;
};
inline constexpr Piece palette[] = {
    {0, "Borrar"},    {16, "Banana"}, {17, "Manzana"},    {18, "Fruta alta"}, {19, "Zanahoria"},
    {20, "Melón"},    {28, "Huevo"},  {23, "Huevo alto"}, {2, "Roca"},        {1, "Fuego"},
    {3, "Serpiente"}, {4, "Peñasco"}, {5, "Piedra"},      {15, "Escarabajo"}, {14, "Caracol"},
    {24, "Ave"},      {54, "Resorte"}};
struct Level {
    std::string name = "Mi isla";
    static constexpr int maxPages = 60;
    int base = 0, pages = 32;
    int columns() const { return pages * 16; }
    int chunks() const { return pages * 2; }
    bool boss() const { return base % 4 == 3; }
    // One native chunk per 128 pixels, one spawn cell per 16 pixels.
    std::array<int, maxPages * 2> terrain{};
    std::array<int, maxPages * 16> objects{};
    std::array<int, maxPages * 16> lift{};
};
struct Run {
    Rules rules;
    Progress start;
    bool rush = false, resume = false, scenery = false;
    int block = 0, bonusArea = 0;
    const Level *level = nullptr;
};
} // namespace deluxe
