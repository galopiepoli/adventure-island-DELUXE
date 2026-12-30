#pragma once
#include "Deluxe.hpp"
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <numeric>
namespace deluxe {
namespace fs = std::filesystem;
using std::string;
using std::to_string;
using Pack = std::vector<Level>;
inline int readInt(std::istream &in, int lo, int hi) {
    int n;
    if (!(in >> n) || n < lo || n > hi)
        throw std::runtime_error("Valor fuera de rango");
    return n;
}
inline void require(bool ok) {
    if (!ok)
        throw std::runtime_error("Archivo incompleto o incompatible");
}
inline void header(std::istream &in, string tag) {
    string magic;
    require(bool(in >> magic) && magic == tag);
}
inline void finish(std::istream &in) {
    in >> std::ws;
    require(in.eof());
}
#ifdef AID_PS2
// Memory cards and HostFS do not necessarily implement rename. Stage the
// full payload first and keep the staged copy if the final write fails.
inline bool saveConsoleFile(const fs::path &path, const string &data) {
    auto write = [&](const char *name) {
        auto *file = std::fopen(name, "wb");
        if (!file)
            return false;
        bool ok = std::fwrite(data.data(), 1, data.size(), file) == data.size();
        return std::fclose(file) == 0 && ok;
    };
    const string tmp = path.string() + ".tmp";
    if (!write(tmp.c_str()) || !write(path.c_str()))
        return false;
    std::remove(tmp.c_str());
    return true;
}
#endif
inline void saveFile(fs::path path, const string &data) {
#ifdef AID_PS2
    require(saveConsoleFile(path, data));
#else
    fs::path temp = path;
    temp += ".tmp";
    std::ofstream file(temp, std::ios::binary | std::ios::trunc);
    file << data;
    file.close();
    if (!file)
        throw std::runtime_error("Error al escribir " + path.u8string());
    fs::rename(temp, path);
#endif
}
inline string serialize(const Progress &p) {
    std::ostringstream out;
    out << "AID-SAVE-1 " << p.stage << ' ' << p.lives << ' ' << p.weapon << ' ' << p.bonus << ' ' << p.skate
        << ' ' << p.cap;
    for (int i : p.score)
        out << ' ' << i;
#ifndef __ANDROID__
    if (p.partnerWeapon >= 0)
        out << " P2 " << p.partnerWeapon << ' ' << p.partnerSkate;
#endif
    return out.str() + "\n";
}
inline Progress progressFile(const fs::path &path) {
    std::ifstream in(path);
    header(in, "AID-SAVE-1");
    Progress p;
    p.stage = readInt(in, 1, 32);
    p.lives = readInt(in, 0, 99);
    p.weapon = readInt(in, 0, 2);
    p.bonus = readInt(in, 0, 255);
    p.skate = readInt(in, 0, 1);
    p.cap = readInt(in, 12, 15);
    for (int &n : p.score)
        n = readInt(in, 0, 255);
#ifndef __ANDROID__
    in >> std::ws;
    if (!in.eof()) {
        header(in, "P2");
        p.partnerWeapon = readInt(in, 0, 2);
        p.partnerSkate = readInt(in, 0, 1);
    }
#endif
    finish(in);
    return p;
}
inline string packText(const Pack &levels) {
    std::ostringstream out;
    out << "AID-PACK-2 " << levels.size() << '\n';
    for (auto &l : levels) {
        out << std::quoted(l.name) << ' ' << l.base << ' ' << l.pages << '\n';
        for (int b = 0; b < l.chunks(); ++b)
            out << l.terrain[b] << ' ';
        out << '\n';
        for (int i = 8; i < l.columns() - 4; i++)
            if (l.objects[i])
                out << i << ' ' << l.objects[i] << ' ' << l.lift[i] << '\n';
        out << "-1\n";
    }
    return out.str();
}
inline Pack readPack(const fs::path &path) {
    require(fs::is_regular_file(path) && fs::file_size(path) < 524288);
    std::ifstream in(path);
    string version;
    in >> version;
    require(version == "AID-PACK-1" || version == "AID-PACK-2");
    Pack levels(readInt(in, 1, 32));
    for (auto &l : levels) {
        require(bool(in >> std::quoted(l.name)) && l.name.size() <= 48);
        for (unsigned char c : l.name)
            require(c >= 32);
        l.base = readInt(in, 0, 31);
        if (version == "AID-PACK-2")
            l.pages = readInt(in, 4, Level::maxPages);
        for (int b = 0; b < l.chunks(); ++b)
            l.terrain[b] = readInt(in, 0, 63);
        int last = 7;
        while (true) {
            int i = readInt(in, -1, l.columns() - 5);
            if (i == -1)
                break;
            require(i > last);
            last = i;
            int id = readInt(in, 1, 55);
            require(std::any_of(std::begin(palette), std::end(palette), [&](Piece p) { return p.id == id; }));
            l.objects[i] = id;
            l.lift[i] = readInt(in, -9, 12);
        }
    }
    finish(in);
    return levels;
}
struct Config {
    int aspect = 0, volume = 70, full = 0;
    Rules normal, rush{3, 11, 2, 1, 2};
    // SDL scancodes and raw joystick buttons, axes and hat.
    std::array<int, 9> keys{27, 29, 43, 40, 82, 81, 80, 79, 19};
#ifdef AID_PS2
    std::array<int, 9> pad{14, 15, 0, 3, 4, 6, 7, 5, 12};
#else
    std::array<int, 9> pad{0, 1, 6, 7, 514, 515, 512, 513, 4};
#endif
#ifndef __ANDROID__
    bool coop = false, friendly = false, swapPads = false;
    std::array<int, 2> skin{0, 1};
    std::array<int, 9> keys2{14, 13, 24, 12, 26, 22, 4, 7, 18};
    std::array<int, 9> pad2 = pad;
#endif
    string encode() const {
        std::ostringstream out;
        out << "AID-PREFS-1 " << aspect << ' ' << volume << ' ' << full << '\n';
        for (auto &r : {normal, rush})
            out << r.lives << ' ' << r.energy << ' ' << r.drain << ' ' << r.weapon << ' ' << r.bossHealth
                << '\n';
        for (auto a : {keys, pad})
            for (int k : a)
                out << k << ' ';
#ifndef __ANDROID__
        out << "TEAM " << coop << ' ' << friendly << ' ' << swapPads << ' ' << skin[0] << ' ' << skin[1];
        for (auto a : {keys2, pad2})
            for (int k : a)
                out << ' ' << k;
#endif
        return out.str() + "\n";
    }
    static Config load(fs::path path) {
        Config c;
        std::ifstream in(path);
        header(in, "AID-PREFS-1");
        c.aspect = readInt(in, 0, 2);
        c.volume = readInt(in, 0, 100);
        c.full = readInt(in, 0, 1);
        for (auto r : {&c.normal, &c.rush}) {
            r->lives = readInt(in, 0, 99);
            r->energy = readInt(in, 1, 13);
            r->drain = readInt(in, 0, 4);
            r->weapon = readInt(in, r == &c.rush, 2);
            r->bossHealth = readInt(in, 1, 4);
        }
        for (int &k : c.keys)
            k = readInt(in, 1, 511);
        for (int &k : c.pad)
            k = readInt(in, 0, 1023);
#ifndef __ANDROID__
        in >> std::ws;
        if (!in.eof()) {
            header(in, "TEAM");
            c.coop = readInt(in, 0, 1);
            c.friendly = readInt(in, 0, 1);
            c.swapPads = readInt(in, 0, 1);
            for (auto &i : c.skin)
                i = readInt(in, 0, std::size(skins) - 1);
            require(c.skin[0] != c.skin[1]);
            for (auto &k : c.keys2)
                k = readInt(in, 1, 511);
            for (auto &k : c.pad2)
                k = readInt(in, 0, 1023);
        }
#endif
        finish(in);
        return c;
    }
};
} // namespace deluxe
