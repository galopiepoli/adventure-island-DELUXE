#include "../src/Game.hpp"
#include "../src/Data.hpp"
#include <cstdlib>
#include <memory>
#include <iostream>
using namespace deluxe;
using Nes::Core::Game;
static auto start(Run q) {
    auto g = std::make_unique<Game>(std::getenv("ROM_PATH"));
    g->begin(q);
    return g;
}
static void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
int main() {
    if (!std::getenv("ROM_PATH"))
        return 2;
    for (int i = 0; i < 8; ++i) {
        Run q;
        q.rush = true;
        q.rules = {0, 11, 0, 2, 1};
        q.start.stage = i * 4 + 3;
        auto g = start(q);
        auto &r = g->cpu.GetRam();
        int t = 0;
        while (!g->bossDown && t < 2300) {
            g->step((t % 9 < 5 ? Game::Run : 0) | (t % 44 < 30 ? Game::Jump : 0));
            if (t == 155)
                check(r[0x91] && r[0x537] == 4 + i && r[0x51] == q.start.stage, "boss setup");
            ++t;
        }
        check(g->bossDown, "boss victory");
        std::cout << "Boss " << i + 1 << " OK, " << t << " frames" << std::endl;
    }
    for (int i = 0; i < 32; ++i) {
        Run q;
        q.start.stage = i;
        q.rules = {33, 13, 0, 2, 2};
        auto g = start(q);
        for (int t = 0; t < 210; t++)
            g->step(0);
        auto &r = g->cpu.GetRam();
        check(g->active && r[0x51] == i && r[0x3f] == 33 && r[0x76] == 12 && r[0x6d] == 2, "stage setup");
        // Signal the exit in RAM to exercise the original score and transition routines.
        r[0x45] = 1;
        r[0x46] = i == 31;
        for (int t = 0; t < 1200 && !g->cleared; t++)
            g->step(0);
        auto p = g->progress();
        check(g->cleared && p.stage == i + 1 && p.lives >= 33, "completion");
        if (i < 31) {
            q.resume = true;
            q.start = p;
            auto h = start(q);
            for (int t = 0; t < 200; t++)
                h->step(0);
            auto &ram = h->cpu.GetRam();
            check(ram[0x51] == i + 1 && ram[0x3f] == p.lives && h->progress().score == p.score, "resume");
        }
        std::cout << "Fase " << i + 1 << " OK" << std::endl;
    }
    for (int drain = 0; drain <= 4; drain++) {
        Run q;
        q.rules = {1, 6, drain, 0, 2};
        auto g = start(q);
        for (int f = 0; f < 300; f++)
            g->step(0);
        auto &r = g->cpu.GetRam();
        int energy = 256 * r[0x76] + r[0x77];
        static int last = 9999;
        check(energy < last && (!drain ? energy == 1535 : true), "energy loss");
        last = energy;
        r[0x44] = 1;
        for (int f = 0; f < 300 && !g->ended; f++)
            g->step(0);
        check(g->ended && !g->cleared, "death");
    }
    Level l;
    Run q;
    q.level = &l;
    q.rules.drain = 0;
    auto g = start(q);
    for (int t = 0; t < 5000 && !g->cleared; t++)
        g->step(Game::Right | Game::Run);
    check(g->cleared && g->progress().stage == 1, "custom level finish");
    std::puts("OK Deluxe");
}
