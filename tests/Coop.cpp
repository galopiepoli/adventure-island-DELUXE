#include "../src/Game.hpp"
#include "../src/Data.hpp"
#include <cstdlib>
#include <memory>
#include <iostream>
using namespace deluxe;
using Nes::Core::Game;
static auto start(Run q) {
    auto g = std::make_unique<Game>(std::getenv("ROM_PATH"));
    q.coop = true;
    g->begin(q);
    return g;
}
static void check(bool condition, const char *msg) {
    if (!condition)
        throw std::runtime_error(msg);
}
int main() {
    if (!std::getenv("ROM_PATH"))
        return 2;
    for (int i = 0; i < 32; i++) {
        Run q;
        q.start.stage = i;
        q.rules.drain = 0;
        auto g = start(q);
        for (int f = 0; f < 210; f++)
            g->stepPair(0, 0);
        check(g->active && g->player(0, 0x584) != g->player(1, 0x584), "two spawns");
    }
    std::cout << "32 starts OK" << std::endl;
    for (int i = 0; i < 8; i++) {
        Run q;
        q.rush = true;
        q.start.stage = i * 4 + 3;
        q.rules = {0, 11, 0, 2, 1};
        auto g = start(q);
        for (int t = 0; t < 4500 && !g->bossDown; t++) {
            int buttons = (t % 9 < 5 ? 2 : 0) | (t % 44 < 30 ? 1 : 0);
            g->stepPair(buttons & 1, buttons);
        }
        std::cout << "J2 vs boss " << i + 1 << " " << g->bossDown << std::endl;
        check(g->bossDown, "J2 must damage the boss");
    }
    for (int n : {4, 60}) {
        Level l;
        l.pages = n;
        Run q;
        q.level = &l;
        q.rules = {3, 6, 0, 0, 2};
        auto g = start(q);
        for (int t = 0; t < 130; t++)
            g->stepPair(0, 0);
        auto &r = g->cpu.GetRam();
        int y = r[0x5c4];
        for (int t = 0; t < 12; t++)
            g->stepPair(0, 1);
        check(g->player(1, 0x5c4) < y && r[0x5c4] == y, "independent jump");
        for (int t = 0; t < 260; t++)
            g->stepPair(0, 130);
        check(g->camera.x <= 62 && r[0x584] >= 18 && g->player(1, 0x584) <= 224, "camera tether");
        for (int t = 0; t < 180 * n + 1200 && !g->cleared; t++)
            g->stepPair(130, 130);
        check(g->cleared && g->camera.x == 256 * (n - 1), "both must reach exit");
        std::cout << n << " screens OK" << std::endl;
    }
    for (int item : {16, 1}) {
        Level l;
        l.objects[10] = item;
        Run q;
        q.level = &l;
        q.rules = {3, 3, 0, 0, 2};
        auto g = start(q);
        for (int t = 0; t < 190; t++)
            g->stepPair(0, Game::Right | (item == 16 && t >= 85 && t < 94 ? Game::Jump : 0));
        auto &r = g->cpu.GetRam();
        if (item == 16)
            check(r[0x76] > 2, "fruit from J2 restores shared meter");
        else {
            check(g->player(1, 0x72) && !g->player(0, 0x72), "J2 hits hazard");
            for (int t = 0; t < 300; t++)
                g->stepPair(0, 0);
            check(g->progress().lives == 2, "J2 death costs one team life");
        }
    }
    for (bool ff : {false, true}) {
        Level l;
        Run q;
        q.level = &l;
        q.rules = {3, 6, 0, 1, 2};
        q.friendly = ff;
        auto g = start(q);
        for (int t = 0; t < 470; t++)
            g->stepPair(0, t == 120 ? 2 : 0);
        check(g->progress().lives == (ff ? 2 : 3), "friendly fire / shared lives");
    }
    std::cout << "OK coop" << std::endl;
}
