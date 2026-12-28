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
    for (int n : {4, 60, 6, 45}) {
        Level l;
        l.pages = n;
        if (n == 6 || n == 45)
            l.base = 3;
        Run q;
        q.level = &l;
        q.start.stage = l.base;
        q.rules.drain = 0;
        for (int j = 12; j < l.columns() - 4; j += 25)
            l.objects[j] = 16;
        auto g = start(q);
        auto &r = g->cpu.GetRam();
        bool late = false;
        for (int t = 0; t < n * 170 + 800 && !g->cleared && !r[0x91]; ++t) {
            g->step(Game::Right | Game::Run);
            if (r[0x3a] > 33)
                for (int j = 1; j < 16; j++)
                    if (r[0x554 + j] && r[0x564 + j] == 16)
                        late = true;
        }
        check(l.boss() ? r[0x91] != 0 : g->cleared, "variable length finish");
        check(g->camera.limit == 256 * (n - 1 + l.boss()), "camera boundary");
        check(n < 33 || late, "spawn beyond the 32nd screen");
        std::cout << n << " pantallas OK" << std::endl;
    }
    for (int st : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 15, 31}) {
        Run q;
        q.scenery = true;
        q.rules.drain = 0;
        q.rush = st % 4 == 3;
        q.start.stage = st;
        auto live = start(q), future = start(q);
        auto move = [](Game &b, int target) {
            auto &r = b.cpu.GetRam();
            for (int i = 0; i < 220; ++i) {
                b.scrollSpeed = std::clamp(target - (r[0x3a] * 256 + r[6] - 256), 0, 3);
                if (b.active)
                    r[5] &= ~16;
                b.step(0);
                if (i > 54 && b.camera.x == target && b.active)
                    return;
            }
            check(false, "scroll target");
        };
        std::vector<uint32_t> wide(342 * 240), reference(256 * 240);
        int x = q.rush ? 8064 : 0;
        move(*live, x);
        move(*future, x + 112);
        live->panorama(wide.data(), *future, 0);
        future->render(reference.data());
        int diff = 0;
        for (int y = 0; y < 240; y++)
            for (int j = 0; j < 86; j++)
                diff += wide[y * 342 + 256 + j] != reference[y * 256 + 144 + j];
        check(!diff, "the forward strip must match the actual level");
        if (q.rush) {
            auto &r = live->cpu.GetRam();
            check(r[0x149] != 9 && r[0x14a] != 23 && r[0x156] == 21, "castle palettes");
        }
    }
    {
        auto g = start(Run{});
        for (int t = 0; t < 190; t++)
            g->step(0);
        g->changeRules({0, 4, 0, 1, 2});
        auto &r = g->cpu.GetRam();
        check(r[0x76] == 3 && r[0x6d] == 1, "live settings");
        r[0x44] = 1;
        for (int t = 0; t < 360; t++)
            g->step(0);
        check(g->loaded == 2 && !g->ended && r[0x76] == 3, "unlimited lives after death");
        g->changeRules({2, 10, 2, 2, 2});
        check(r[0x3f] == 2 && r[0x76] == 9 && r[0x6d] == 2, "finite lives after settings");
    }
    std::puts("OK Deluxe");
}
