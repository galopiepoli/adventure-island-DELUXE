#pragma once
#include "NstCpu.hpp"
#include "Deluxe.hpp"
#include "NstPpu.hpp"
#include <cstdint>
#include <string>
#include <array>
#include <vector>

namespace Nes::Core {
class Game {
    NES_DECL_PEEK(Program);
    NES_DECL_PEEK(Objects);
    void custom(const deluxe::Level &);
    std::array<byte, 4096> stream{};
    int nextObject = 8;
    struct Sprite {
        int x, y, tile, attr;
    };
#ifndef __ANDROID__
    struct Team {
        std::array<byte, 2048> other{};
        std::array<byte, 256> oam{};
        std::array<byte, 16> owner{};
        std::vector<Sprite> visible[2], pending[2];
        unsigned input = 0;
        int realX = -1, hit = 0, cursor = 0, used = 0, full = 0;
        bool rider = false, retry = false, second = false, drawing = false;
    } team;
    void selectPlayer(bool);
    void coopSite(unsigned, uint &, uint &, uint &);
    void drawTeam(std::uint32_t *);
#endif
    std::vector<Sprite> building, edges;
    int nextLives = 0, livesAt = 0, shownLives = 0;
    void castle(int area);
    void drawLives(std::uint32_t *) const;
    static std::uint32_t color(unsigned);
    void addSprite(int, int, int, int);

    bool first = true;
    int fractional = 0;
    void site(unsigned, uint &, uint &, uint &, uint &);
    NES_DECL_POKE(Bank);
    NES_DECL_PEEK(Pad);
    NES_DECL_POKE(Latch);
    NES_DECL_POKE(FrameControl);
    std::array<byte, 32768> program{}, graphics{};
    unsigned buttons = 0, shift = 0, strobe = 0;

  public:
    enum Key { Jump = 1, Run = 2, Select = 4, Start = 8, Up = 16, Down = 32, Left = 64, Right = 128 };
    static constexpr double fps = double(CLK_PAL) / CLK_PAL_DIV / PPU_RP2C07_HVSYNC;
    static constexpr unsigned rate = 48000;
    Cpu cpu;
    Ppu ppu;
    std::int16_t audio[1200]{};
    unsigned count = 0;
    explicit Game(const std::string &romPath);
    deluxe::Run run;
    bool ending = false, cleared = false, ended = false, active = false, bossDown = false;
    int loaded = 0;
    struct Camera {
        int x = 0, y = 0, origin = 0, page = 0, stage = 0, limit = 0, mask = 0, control = 0;
    } camera;
    void panorama(std::uint32_t *, Game &, int);
    int scrollSpeed = 3;
    std::vector<int> brushes(int) const;
    void changeRules(const deluxe::Rules &);
    void begin(const deluxe::Run &);
    deluxe::Progress progress() const;
    void step(unsigned input);
#ifndef __ANDROID__
    void stepPair(unsigned one, unsigned two) {
        team.input = two;
        step(one | (two & (Start | Select)));
    }
    int player(int j, int index) const {
        return (j != team.second) ? team.other.at(index) : cpu.GetRam()[index];
    }
#endif
    void render(std::uint32_t *pixels);
};
} // namespace Nes::Core
