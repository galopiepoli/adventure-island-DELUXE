#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

namespace deluxe {
#ifndef __ANDROID__
struct Skin {
    const char *name;
    std::uint32_t colors[3];
};
inline constexpr Skin skins[] = {
    {"Clásica", {0xff35171a, 0xffec5634, 0xffffd388}}, {"Laguna", {0xff10163b, 0xff1976db, 0xff88f6ff}},
    {"Selva", {0xff102e30, 0xff189b62, 0xffbcff89}},   {"Coral", {0xff430f30, 0xffe63371, 0xffffb6a8}},
    {"Sol", {0xff4c210f, 0xffe5830e, 0xffffeb77}},     {"Neblina", {0xff25114c, 0xff8c49d7, 0xffedd2ff}}};
#endif
struct Rules {
    int lives = 3, energy = 11, drain = 2, weapon = 0, bossHealth = 2;
};
struct Progress {
    int stage = 0, lives = 3, weapon = 0, bonus = 0, skate = 0, cap = 12;
#ifndef __ANDROID__
    int partnerWeapon = -1, partnerSkate = 0;
#endif
    std::array<int, 8> score{255, 255, 255, 255, 255, 255, 245, 245};
};
struct Piece {
    int id;
    const char *name;
};
inline constexpr Piece palette[] = {
    {0, "Borrar"}, {16, "Banana"},     {17, "Manzana"}, {18, "Fruta alta"}, {19, "Zanahoria"}, {20, "Melón"},
    {28, "Huevo"}, {23, "Huevo alto"}, {2, "Roca"},     {1, "Fuego"},       {3, "Serpiente"},  {4, "Peñasco"},
    {5, "Piedra"}, {15, "Escarabajo"}, {14, "Caracol"}, {24, "Ave"},        {54, "Resorte"}};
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
#ifndef __ANDROID__
    bool coop = false, friendly = false;
    std::array<int, 2> skins{0, 1};
#endif
    const Level *level = nullptr;
};
} // namespace deluxe
