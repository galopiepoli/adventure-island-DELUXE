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

static std::vector<byte> readCartridge(const std::string &romPath) {
    std::ifstream input(std::filesystem::u8path(romPath), std::ios::binary);
    if (!input)
        throw std::runtime_error("No se pudo abrir la ROM: " + romPath);
    std::vector<byte> rom(65553);
    input.read(reinterpret_cast<char *>(rom.data()), rom.size());
    rom.resize(input.gcount());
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
    return rom;
}

Game::Game(const std::string &romPath) : ppu(cpu) {
#ifdef AID_PS2
    // Only cache after validation. A failed initialization can be retried.
    static const auto rom = readCartridge(romPath);
#else
    const auto rom = readCartridge(romPath);
#endif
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

// PS2 gsKit textures use RGBA byte order. Convert once in the constant palette.
constexpr std::uint32_t textureColor(std::uint32_t c) {
#ifdef AID_PS2
    return (c & 0xff00ff00) | ((c & 255) << 16) | ((c >> 16) & 255);
#else
    return c;
#endif
}
static constexpr unsigned char rgbTable[64][3] = {
#include "palette.inc"
};
constexpr std::uint32_t pixelColor(unsigned c) {
    const auto *p = rgbTable[c & 63];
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
    return 0xff000000u | (r << 16) | (g << 8) | b;
}
static constexpr auto paletteLut = [] {
    std::array<std::uint32_t, 512> table{};
    for (unsigned i = 0; i < table.size(); ++i)
        table[i] = textureColor(pixelColor(i));
    return table;
}();
std::uint32_t Game::color(unsigned c) {
    return paletteLut[c & 511];
}
void Game::render(std::uint32_t *pixels) {
    auto &src = ppu.GetScreen();
    for (unsigned i = 0; i < 256 * 240; ++i)
        pixels[i] = color(src.pixels[i]);
#ifndef __ANDROID__
    if (run.coop)
        drawTeam(pixels);
#endif
    if (livesAt && (camera.mask & 16))
        drawLives(pixels);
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
    for (int i = 8; i < level.columns() - 4; ++i)
        if (level.objects[i] && (!level.boss() || i < level.columns() - 48)) {
            put(i == 512 ? 1 : (2 * i) & 1023, 10);
            put(level.objects[i], 6);
            put(1, 1);
        }
    bool any = bit != 0;
    put(0, 10);
    std::fill_n(&program.at(directory), 6, 0);
    if (any)
        program.at(directory + 1) = 0x60;
    cpu.Map(0x6000, 0x6fff).Set(this, &Game::Peek_Objects, &Game::Poke_Latch);
}

std::vector<int> Game::brushes(int stage) const {
    auto map = program.at(0x5954 + stage);
    int table = program.at(0x59a5 + map * 2) + 256 * program.at(0x59a6 + map * 2) - 0x8000;
    std::vector<int> out;
    for (int i = 0; i < 64; i++) {
        auto p = program.begin() + table + i * 3;
        if (std::none_of(out.begin(), out.end(),
                         [&](int k) { return std::equal(p, p + 3, program.begin() + table + k * 3); }))
            out.push_back(i);
    }
    return out;
}
void Game::changeRules(const deluxe::Rules &rules) {
    auto &r = cpu.GetRam();
    auto &old = run.rules;
    if (old.lives != rules.lives) {
        r[0x3f] = rules.lives ? rules.lives : 9;
        shownLives = rules.lives;
    }
    if (old.energy != rules.energy) {
        r[0x76] = rules.energy - 1;
        r[0x77] = 255;
    }
    if (old.drain != rules.drain)
        fractional = 0;
#ifndef __ANDROID__
    if (run.coop && old.weapon != rules.weapon)
        team.other[0x6d] = rules.weapon;
#endif
    if (old.weapon != rules.weapon)
        r[0x6d] = rules.weapon;
    if (run.rush && old.bossHealth != rules.bossHealth && !bossDown)
        r[0x537] = (4 + r[0x37]) * rules.bossHealth;
    old = rules;
}
void Game::begin(const deluxe::Run &settings) {
    run = settings;
#ifndef __ANDROID__
    if (run.scenery)
        run.coop = false;
    if (run.coop && (run.skins[0] == run.skins[1] || unsigned(run.skins[0]) >= std::size(deluxe::skins) ||
                     unsigned(run.skins[1]) >= std::size(deluxe::skins)))
        throw std::runtime_error("Elegí dos paletas distintas");
#endif
    ppu.EnableSpriteLimit(false);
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
#ifndef __ANDROID__
    if (run.coop) {
        p.partnerWeapon = player(1, 0x6d);
        p.partnerSkate = player(1, 0x6e);
    }
#endif
    p.bonus = r[0x529];
    p.skate = r[0x6e];
    p.cap = r[0x528];
    std::copy_n(r + 0x69b, 8, p.score.begin());
    return p;
}

#ifndef __ANDROID__
#include "Coop.inc"
#endif
void Game::site(unsigned addr, uint &a, uint &x, uint &y, uint &pc) {
    auto &r = cpu.GetRam();
    const auto &rule = run.rules;
#ifndef __ANDROID__
    if (run.coop)
        coopSite(addr, x, y, pc);
#endif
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
    case 0x80bb:
        if (run.scenery && run.bonusArea)
            r[0x49] = run.bonusArea;
        break;
    case 0x80a4:
        if (run.rush || run.level || run.scenery)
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
        camera.origin = int(r[0x3a]) * 256 + r[6] - 256;
        if (run.rush)
            r[0xab] = 12;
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
    case 0x8940:
        nextLives |= 1;
        pc = 0xc372;
        break;
    case 0xaf13:
        if (x == 2) {
            nextLives |= 2;
            pc = 0xc372;
        }
        break;
    case 0xb71e:
        livesAt = nextLives;
        nextLives = 0;
        shownLives = rule.lives ? r[0x3f] : 0;
        edges.swap(building);
        building.clear();
        break;
    case 0xb739:
        camera.x = int(r[0x3a]) * 256 + r[6] - 256;
        camera.y = r[7];
        camera.page = r[4] & 1;
        camera.control = r[4];
        camera.mask = r[5];
        camera.limit = r[0x2f] * 128 - 256;
        camera.stage = r[0x51];
        break;
    case 0x80da:
        if (run.scenery) {
            r[0x584] = 96 + scrollSpeed;
            r[0x5c4] = 120;
            r[0x44] = 0;
            pc = 0x80dd;
        }
        break;
    case 0xc373:
        if ((r[0x59] || r[0x5a] > 248) && r[0x58] < 32) {
            unsigned i = r[0x58] * 2;
            addSprite(r[0x5a] + int(int8_t(r[0x59])) * 256, r[0x5d], program[0x1f93 + i],
                      program[0x1f94 + i]);
        }
        break;
    case 0xc48b:
    case 0xc4a9:
        if (r[0x5b] || r[0x5c] > 248) {
            auto address = (r[0] + 256 * r[1] + y) & 65535;
            if (address < 0x8000)
                break;
            int tile = program[address - 0x8000], attr = r[3];
            if (tile == 255)
                break;
            if (addr == 0xc48b) {
                attr ^= tile & 192;
                tile = ((tile & 63) + r[2]) & 255;
            }
            addSprite(r[0x5c] + int(int8_t(r[0x5b])) * 256, r[0x60], tile, attr);
        }
        break;
    case 0xbcab:
        nextObject = 8;
        if (run.scenery || run.rush)
            std::fill_n(r + 0x7c, 6, 0);
        if (run.rush || (r[0x52a] && r[0x3b] >= r[0x2f] - 7 && r[0x3b] < r[0x2f]))
            castle(r[0x37]);
        break;
    case 0xbbb6:
        if (run.level && !r[0x49])
            r[0x2f] = run.level->chunks() + (run.level->boss() ? 2 : 0);
        break;
    case 0xbd75:
        if (run.level && !r[0x49]) {
            const auto &l = *run.level;
            // Index the original map directly, even past the 8-bit byte offset limit.
            if (l.boss() && int(a) >= l.chunks() - 6)
                a = std::clamp(64 + int(a) - l.chunks(), 62, 65);
            else if (int(a) < l.chunks())
                a = l.terrain[a];
        }
        break;
    case 0x8d65:
    case 0x8d10:
        if (run.level && !x && !r[0x49]) {
            // The cartridge stores a ten-bit column. Restore the high bits for extended courses.
            auto &l = *run.level;
            while (nextObject < l.columns() - 4 && !l.objects[nextObject])
                ++nextObject;
            if (nextObject < l.columns() - 4) {
                a = (nextObject * 16) & 255;
                r[1] = nextObject >> 4;
                ++nextObject;
            }
        }
        break;
    case 0x809c:
        if (run.level && r[0x39] < 8)
            pc = 0x80a2;
        break;
    case 0xbb6c:
        if (run.level)
            y = std::min(y, 3u);
        break;
    case 0xbf51:
        if (run.level && !r[0x49] && a != 255) {
            int last = run.level->chunks() - 1;
            if (int(a) >= last)
                a = 63 + (int(a) - last);
            else if (a >= 63)
                a &= 15;
        }
        break;
    case 0xba65:
    case 0xba6e:
    case 0xba8f:
    case 0x99e4:
    case 0xa8fa:
        if (run.level && !r[0x49])
            a = std::clamp(64 + int(a) - run.level->chunks(), 0, 255);
        break;
    case 0xbd0d:
        if (run.level)
            a = std::clamp(32 + int(a) - run.level->pages, 0, 255);
        break;
    case 0x89ea:
        if (!rule.lives || r[0x3f] >= 99)
            pc = 0x89ec;
        break;
    case 0xc0bf:
        fractional += rule.drain * (((r[0x75]
#ifndef __ANDROID__
                                      | (run.coop ? team.other[0x75] : 0)
#endif
                                          ) &
                                     128)
                                        ? 5
                                        : 1);
        y = fractional / 2;
        fractional %= 2;
        pc = y ? 0xc0c5 : 0xc0d4;
        break;
    case 0x99de:
        if (run.scenery || (run.rush && !active))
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
            if (pos < run.level->columns())
                r[0x86] = std::clamp(int(r[0x86]) - run.level->lift[pos] * 8, 32, 240);
        }
        break;
    }
}
} // namespace Nes::Core

namespace Nes::Core {
void Game::castle(int area) {
    // A direct arena start bypasses the switches normally made at $BA33 and $BA93.
    auto &r = cpu.GetRam();
    std::copy_n(program.data() + 0x3adf, 16, r + 0x150);
    for (int i = 0; i < 3; i++) {
        int c = program[0x3a1b + 3 * area + i];
        r[0x149 + i] = program[0x3ab9 + i] | (c >> 4);
        r[0x14d + i] = program[0x3abc + i] | (c & 15);
    }
    r[0xa] = 0x83;
    r[0x13] = 1;
}
void Game::drawLives(std::uint32_t *out) const {
    static constexpr int digit[10][7] = {{14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
                                         {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
                                         {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
                                         {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
                                         {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12}};
    static constexpr int infinity[] = {0x71c, 0xda6, 0x18c3, 0x1041, 0x18c3, 0xda6, 0x71c};
    auto glyph = [&](int x, int y, int width, const int *rows) {
        for (int pass = 1; pass >= 0; --pass)
            for (int j = 0; j < 7; ++j)
                for (int i = 0; i < width; ++i)
                    if (rows[j] & (1 << (width - 1 - i)))
                        out[(y + j + pass) * 256 + x + i - pass] = textureColor(pass ? 0xff9c2222 : 0xfffffcf6);
    };
    auto print = [&](int x, int y) {
        if (!shownLives)
            glyph(x, y, 13, infinity);
        else {
            if (shownLives >= 10) {
                glyph(x, y, 5, digit[(shownLives / 10) % 10]);
                x += 7;
            }
            glyph(x, y, 5, digit[shownLives % 10]);
        }
    };
    if (livesAt & 1)
        print(36, 29);
    if (livesAt & 2)
        print(144, 152);
}
void Game::addSprite(int x, int y, int tile, int attr) {
    if (x >= -94 && x < 342 && y < 239 && building.size() < 256)
        building.push_back({x, y + 1, tile, attr});
}
void Game::panorama(std::uint32_t *out, Game &ahead, int left) {
    // The base image occupies 256 of 342 columns. Read tiles behind the camera
    // from the live PPU and future columns from a separate terrain-only renderer.
    constexpr int width = 342;
    auto &chr = ppu.GetChrMem();
    auto pal = ppu.GetPaletteRam();
    int bg = (camera.control & 16) ? 4096 : 0;
    for (int sx = -left; sx < width - left; sx++) {
        if (sx == 0)
            sx = 256;
        if (sx >= width - left)
            break;
        Game &source = sx < 0 ? *this : ahead;
        auto &v = source.camera;
        int px = (v.page * 256 + (v.x & 255) + camera.x - v.x + sx) & 511;
        int table = (px >> 8) * 1024, tx = (px & 255) >> 3;
        auto &mem = source.ppu.GetNmtMem();
        for (int y = 0; y < 240; y++) {
            int py = (y + camera.y) % 240, ty = py >> 3;
            int t = mem.Peek(table + ty * 32 + tx);
            int attr = mem.Peek(table + 960 + (ty / 4) * 8 + tx / 4);
            int p = bg + t * 16 + (py & 7), bit = 7 - (px & 7);
            int n = ((chr.Peek(p) >> bit) & 1) | (((chr.Peek(p + 8) >> bit) & 1) << 1);
            int group = (attr >> ((ty & 2) * 2 + (tx & 2))) & 3;
            out[y * width + left + sx] = color(pal[n ? 4 * group + n : 0]);
        }
    }
    for (auto i = edges.rbegin(); i != edges.rend(); ++i) {
        auto &tile = *i;
        for (int dy = 0; dy < 8; dy++) {
            int y = tile.y + dy;
            if (y < 0 || y >= 240)
                continue;
            int addr = ((camera.control & 8) ? 4096 : 0) + tile.tile * 16 + ((tile.attr & 128) ? 7 - dy : dy);
            for (int dx = 0; dx < 8; dx++) {
                int x = tile.x + dx + left;
                if (x < 0 || x >= width || (tile.x >= 0 && x < left + 256))
                    continue;
                int b = (tile.attr & 64) ? dx : 7 - dx;
                int n = ((chr.Peek(addr) >> b) & 1) | (((chr.Peek(addr + 8) >> b) & 1) << 1);
                if (n)
                    out[y * width + x] = color(pal[16 + 4 * (tile.attr & 3) + n]);
            }
        }
    }
}
} // namespace Nes::Core
