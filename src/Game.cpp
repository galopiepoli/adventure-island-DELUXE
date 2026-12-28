#include <filesystem>
#include "Game.hpp"
#include "api/NstApiSound.hpp"
#include "api/NstApiUser.hpp"
#include "NstSha1.hpp"
#include <fstream>
#include <iterator>
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace Nes::Api {
User::EventCaller User::eventCallback;
}
namespace Nes::Core {
Sound::Output::Locker Sound::Output::lockCallback;
Sound::Output::Unlocker Sound::Output::unlockCallback;

Game::Game(const std::string &romPath) : ppu(cpu) {
    std::ifstream input(std::filesystem::u8path(romPath), std::ios::binary);
    if (!input)
        throw std::runtime_error("No se pudo abrir la ROM: " + romPath);
    std::vector<byte> rom((std::istreambuf_iterator<char>(input)), {});
    static const byte header[] = {0x4e, 0x45, 0x53, 0x1a, 0x02, 0x04, 0x31, 0x00,
                                  0x00, 0x00, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00};
    if (rom.size() != 65552 || !std::equal(header, header + 16, rom.begin()))
        throw std::runtime_error(
            "ROM incompatible. Se requiere Adventure Island Classic (Europe).nes sin modificar.");
    Sha1::Key hash;
    Sha1::Compute(hash, rom.data() + 16, 65536);
    const auto &digest = hash.GetDigest();
    const dword expected[] = {0x6a8747a4, 0xa6f9f0fa, 0x35e66ed1, 0x2f8ad802, 0x7911b302};
    if (!std::equal(digest, digest + 5, expected))
        throw std::runtime_error(
            "ROM incompatible. Se requiere Adventure Island Classic (Europe).nes sin modificar.");
    std::copy_n(rom.begin() + 16, 32768, program.begin());
    std::copy_n(rom.begin() + 32784, 32768, graphics.begin());
    cpu.SetModel(CPU_RP2A07);
    ppu.SetModel(PPU_RP2C07, true);
    cpu.GetApu().SetSampleRate(rate);
    cpu.Reset(true);
    cpu.Map(0x4016).Set(this, &Game::Peek_Pad, &Game::Poke_Latch);
    cpu.Map(0x4017).Set(this, &Game::Peek_Pad, &Game::Poke_FrameControl);
    cpu.Map(0x8000, 0xffff).Set(this, &Game::Peek_Program, &Game::Poke_Bank);
    ppu.GetChrMem().Source().Set(Ram::ROM, true, false, graphics.size(), graphics.data());
    ppu.Reset(true, true);
    ppu.SetMirroring(Ppu::NMT_V);
    ppu.GetChrMem().SwapBank<SIZE_8K, 0>(0);
    cpu.Boot(true);
}

NES_PEEK_A(Game, Program) {
    return program[address & 0x7fff];
}
NES_POKE_AD(Game, Bank) {
    ppu.Update();
    ppu.GetChrMem().SwapBank<SIZE_8K, 0>(data & program[address & 0x7fff] & 3);
}
NES_PEEK_A(Game, Pad) {
    cpu.Update(address);
    unsigned bit = 0;
    if (address == 0x4016) {
        bit = (strobe ? buttons : shift) & 1;
        if (!strobe)
            shift = (shift >> 1) | 128;
    }
    return (cpu.GetBusData() & 0xe0) | bit;
}
NES_POKE_D(Game, Latch) {
    cpu.Update();
    if (strobe && !(data & 1))
        shift = buttons;
    strobe = data & 1;
}
NES_POKE_D(Game, FrameControl) {
    cpu.GetApu().WriteFrameCtrl(data);
}

void Game::step(unsigned input) {
    buttons = input;
    Sound::Output sound(audio, sizeof audio / sizeof *audio);
    ppu.BeginFrame();
    cpu.ExecuteFrame(&sound);
    ppu.EndFrame();
    cpu.EndFrame();
    count = sound.length[0];
}

void Game::render(std::uint32_t *pixels) {
    static const byte rgb[64][3] = {
#include "palette.inc"
    };
    for (unsigned i = 0; i < 256 * 240; ++i) {
        const unsigned c = ppu.GetScreen().pixels[i];
        const byte *p = rgb[c & 63];
        unsigned r = p[0], g = p[1], b = p[2];
        if (c & 64) {
            r = r * 3 / 4;
            b = b * 3 / 4;
        }
        if (c & 128) {
            g = g * 3 / 4;
            b = b * 3 / 4;
        }
        if (c & 256) {
            r = r * 3 / 4;
            g = g * 3 / 4;
        }
        pixels[i] = 0xff000000u | (r << 16) | (g << 8) | b;
    }
}
} // namespace Nes::Core

namespace Nes::Core {
NES_PEEK_A(Game, Objects) {
    return stream[address - 0x6000];
}

void Game::custom(const deluxe::Level &level) {
    // Point the stage's first object list at a local MSB-first stream.
    // The original reader uses 10 absolute bits (units of 8 px) and a 6-bit ID.
    const int directory = program[0x3b0f] + 256 * program[0x3b11] - 0x8000 + 6 * level.base;
    int bit = 0;
    auto put = [&](int value, int width) {
        while (width--) {
            stream.at(bit / 8) |= ((value >> width) & 1) << (7 - bit % 8);
            ++bit;
        }
    };
    for (int i = 8; i < 508; ++i)
        if (level.objects[i]) {
            put(2 * i, 10);
            put(level.objects[i], 6);
            put(1, 1);
        }
    bool any = bit != 0;
    put(0, 10);
    std::fill_n(&program.at(directory), 6, 0);
    if (any)
        program.at(directory + 1) = 0x60;
    cpu.Map(0x6000, 0x67ff).Set(this, &Game::Peek_Objects, &Game::Poke_Latch);
    const int map = program[0x5954 + level.base];
    const int table = program[0x59a5 + map * 2] + 256 * program[0x59a6 + map * 2] - 0x8000;
    const auto original = program;
    for (int i = 0; i < 64; i++) {
        int src = level.terrain[i];
        std::copy_n(&original.at(table + 3 * src), 3, &program.at(table + 3 * i));
    }
}

void Game::begin(const deluxe::Run &settings) {
    run = settings;
    if (run.level)
        custom(*run.level);
    cpu.gameContext = this;
    cpu.onSite = [](void *p, unsigned addr, uint &a, uint &x, uint &y, uint &pc) {
        static_cast<Game *>(p)->site(addr, a, x, y, pc);
    };
}

deluxe::Progress Game::progress() const {
    auto &r = cpu.GetRam();
    deluxe::Progress p;
    p.stage = r[0x51] + 1;
    p.lives = run.rules.lives ? r[0x3f] : 0;
    p.weapon = r[0x6d];
    p.bonus = r[0x529];
    p.skate = r[0x6e];
    p.cap = r[0x528];
    std::copy_n(r + 0x69b, 8, p.score.begin());
    return p;
}

void Game::site(unsigned addr, uint &a, uint &x, uint &y, uint &pc) {
    auto &r = cpu.GetRam();
    const auto &rule = run.rules;
    switch (addr) {
    case 0x8071: // The Deluxe menu has already handled Start.
        if (ending)
            ended = true;
        pc = 0x8074;
        break;
    case 0x809a:
        if (first) {
            auto &p = run.start;
            r[0x37] = p.stage / 4;
            r[0x38] = p.stage % 4;
            r[0x3f] = rule.lives ? (run.resume ? p.lives : rule.lives) : 9;
            if (run.resume) {
                std::copy(p.score.begin(), p.score.end(), r + 0x69b);
                r[0x529] = p.bonus;
                r[0x6d] = p.weapon;
                r[0x6e] = p.skate;
                r[0x528] = p.cap;
            }
            first = false;
        }
        break;
    case 0x80a4:
        if (run.rush || run.level)
            pc = 0x80a7;
        break;
    case 0xbc41:
        if (run.rush)
            a = 64;
        else if (run.block)
            a = run.block;
        // BC43 branches on the zero flag left by the original shift.
        if (run.rush || run.block) {
            r[0x3b] = a - 1;
            pc = 0xbc47;
        }
        break;
    case 0x824c:
        if (rule.weapon || run.rush)
            r[0x6d] = std::max(1, rule.weapon);
        break;
    case 0x80c4:
        ++loaded;
        active = true;
        break;
    case 0x811c:
        active = false;
        if (!rule.lives)
            r[0x3f] = 10;
        break;
    case 0x8135:
        ended = true;
        break;
    case 0x8154:
    case 0x819c:
        ending = addr == 0x819c;
        cleared = true;
        active = false;
        break;
    case 0x8872:
        a = rule.energy - 1;
        break;
    case 0x893e:
        a = std::min(a, 23u);
        break;
    case 0x89ea:
        if (!rule.lives || r[0x3f] >= 99)
            pc = 0x89ec;
        break;
    case 0xc0bf:
        fractional += rule.drain * ((r[0x75] & 128) ? 5 : 1);
        y = fractional / 2;
        fractional %= 2;
        pc = y ? 0xc0c5 : 0xc0d4;
        break;
    case 0x99de:
        if (run.rush && !active)
            pc = 0x99d2;
        break;
    case 0x9a66:
        if (run.rush)
            r[0x537] = std::max(1, int(r[0x537]) * rule.bossHealth / 2);
        break;
    case 0x9bd7:
        bossDown = true;
        break;
    case 0x8cf0:
        if (run.level && x == 0) {
            int pos = (r[0x540] + 256 * r[0x541]) / 16;
            if (pos < 512)
                r[0x86] = std::max(32, int(r[0x86]) - run.level->lift[pos] * 8);
        }
        break;
    }
}
} // namespace Nes::Core
