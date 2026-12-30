#if !defined(__ANDROID__) && !defined(__PS2__)
#define SDL_MAIN_HANDLED
#endif
#define NOMINMAX
#include <SDL.h>
#ifdef __PS2__
#include <debug.h>
#endif
#ifdef AID_PS2
#include "fonts.hpp"
#endif
#include "Game.hpp"
#include "Data.hpp"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include <iostream>
#include <cstring>
#include <memory>
#include <cmath>
#include <optional>
#ifdef __ANDROID__
#include <SDL_system.h>
#include <jni.h>
#include <unordered_map>
#endif
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif
using Nes::Core::Game;
using namespace deluxe;
namespace ui = ImGui;
using V = ImVec2;
using Color = ImU32;
constexpr Color ink = IM_COL32(10, 24, 51, 255), paper = IM_COL32(255, 248, 216, 255),
                gold = IM_COL32(255, 208, 80, 255), mint = IM_COL32(87, 236, 206, 255),
                muted = IM_COL32(161, 196, 221, 255), sea = IM_COL32(27, 57, 89, 255),
                blue = IM_COL32(36, 86, 123, 255), coral = IM_COL32(255, 121, 102, 255);
static ImFont *small, *big;
static float W, H;
#ifdef AID_PS2
constexpr auto gameFormat = SDL_PIXELFORMAT_ABGR8888;
constexpr int sampleDiv = 4;
#else
constexpr auto gameFormat = SDL_PIXELFORMAT_ARGB8888;
constexpr int sampleDiv = 1;
#endif
static string stage(int n) {
    return to_string(1 + n / 4) + "-" + to_string(1 + n % 4);
}
static void box(ImDrawList *d, float x, float y, float w, float h, Color c) {
    d->AddRectFilled({x, y}, {x + w, y + h}, c);
}
static void text(ImDrawList *d, ImFont *f, float x, float y, Color c, const string &s) {
    d->AddText(f, f->FontSize, {x, y}, c, s.c_str());
}
static void label(string s, Color c = paper, ImFont *f = nullptr) {
    if (f)
        ui::PushFont(f);
    ui::TextColored(ui::ColorConvertU32ToFloat4(c), "%s", s.c_str());
    if (f)
        ui::PopFont();
}
static void at(float x, float y) {
    ui::SetCursorPos({x, y});
}
static void gap(float h = 6) {
    ui::Dummy({0, h});
}
static void same() {
    ui::SameLine();
}
static bool button(string s, float w = 0, float h = 38, bool main = false) {
    if (main) {
        ui::PushStyleColor(ImGuiCol_Button, gold);
        ui::PushStyleColor(ImGuiCol_Text, ink);
        ui::PushStyleColor(ImGuiCol_ButtonHovered, mint);
        ui::PushStyleColor(ImGuiCol_ButtonActive, paper);
    }
    bool b = ui::Button(s.c_str(), {w ? w : ui::GetContentRegionAvail().x, h});
    if (main)
        ui::PopStyleColor(4);
    return b;
}
static void panel(const char *id, float x, float y, float w, float h) {
    ui::SetNextWindowPos({x, y});
    ui::SetNextWindowSize({w, h});
    ui::Begin(id, nullptr,
              ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                  ImGuiWindowFlags_NoBringToFrontOnFocus);
}
static void heading(const char *s) {
    label(s, gold, big);
    gap(1);
}
static void background() {
    auto d = ui::GetBackgroundDrawList();
    float left = (W - 1120) / 2, base = (H - 700) / 2;
    auto rect = [&](float x, float y, float w, float h, Color c) { box(d, left + x, base + y, w, h, c); };
    auto band = [&](float y, float h, Color c) { box(d, 0, base + y, W, h, c); };
    box(d, 0, 0, W, H, IM_COL32(43, 73, 136, 255));
    band(76, 98, 0xffa95a57);
    band(174, 86, 0xffa06999);
    band(260, 94, 0xff8077da);
    band(354, 90, 0xff628ffa);
    band(444, 70, 0xff78b7ff);
    // Stepped sunset, cloud banks and sea.
    for (int i = -16; i <= 16; i++) {
        int r = int(std::sqrt(272 - i * i)) * 6;
        rect(470 - r, 425 + 6 * i, r * 2, 6, i < 2 ? paper : gold);
    }
    auto cloud = [&](int x, int y, Color c) {
        rect(x, y, 196, 8, c);
        rect(x + 28, y - 8, 116, 8, c);
        rect(x + 52, y - 16, 56, 8, c);
        rect(x + 68, y - 24, 28, 8, c);
        rect(x + 206, y, 24, 8, c);
    };
    cloud(390, 92, 0xffba8984);
    cloud(10, 345, 0xffada0ff);
    cloud(510, 394, 0xff99acff);
    cloud(967, 295, 0xff9691ff);
    band(488, H, 0xffa29425);
    band(500, H, 0xff987924);
    band(548, H, 0xff83501d);
    band(608, H, 0xff613117);
    for (int i = 0; i < 78; i++) {
        int x = i * 391 % 1292 - 70, y = i * 19 % 118 + 490;
        rect(x, y, 12 + i % 7 * 11, 4, std::abs(x - 470) < (610 - y) ? gold : 0xffb9b45a);
    }
    auto palm = [&](int x, int y, int k) {
        auto p = [&](int a, int b, int w, int h) { rect(x + a * k, y + b * k, w * k, h * k, ink); };
        for (int i = 0; i < 15; i++)
            p(-i * i / 23, i * 3, 4, 4);
        for (int side : {-1, 1})
            for (int i = 0; i < 17; i++) {
                p(side * i, -i + i * i / 19, 4, 3);
                p(side * i, i * i / 18 - i / 3, 4, 4);
                if (i % 3)
                    p(side * i, i * i / 18 - i / 3 + 3, 2, 3);
            }
        p(0, -8, 3, 10);
        p(3, -10, 4, 4);
    };
    palm(99, 417, 5);
    palm(192, 498, 3);
    palm(1085, 399, 5);
    for (int i = 0; i < 17; i++) {
        rect(-left, 562 + i * 6, left + 120 + i * 16, 8, ink);
        rect(1118 - i * 13, 552 + i * 7, left + 100 + i * 13, 9, ink);
    }
    band(653, H, ink);
}
static string padName(int code) {
#ifdef AID_PS2
    static const char *names[] = {"SELECT","L3","R3","START","Arriba","Derecha","Abajo","Izquierda",
                                  "L2","R2","L1","R1","Triángulo","Círculo","X","Cuadrado"};
    if (code >= 0 && code < 16) return names[code];
#endif
    if (code < 256)
        return "Botón " + to_string(code + 1);
    if (code >= 512)
        return "Eje " + to_string((code - 512) / 2 + 1) + (code % 2 ? " +" : " -");
    return "Cruceta " + to_string(code - 256);
}
#ifdef __ANDROID__
static void androidCall(const char *method, const string *argument = nullptr) {
    auto *env = static_cast<JNIEnv *>(SDL_AndroidGetJNIEnv());
    jobject activity = static_cast<jobject>(SDL_AndroidGetActivity());
    jclass cls = env->GetObjectClass(activity);
    jmethodID id = env->GetMethodID(cls, method, argument ? "(Ljava/lang/String;)V" : "()V");
    if (argument) {
        jstring value = env->NewStringUTF(argument->c_str());
        env->CallVoidMethod(activity, id, value);
        env->DeleteLocalRef(value);
    } else
        env->CallVoidMethod(activity, id);
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}
#endif
enum Scene {
    Home,
    Slots,
    Confirm,
    SelectStage,
    Settings,
    Controls,
#ifndef __ANDROID__
    TeamMenu,
#endif
    Boss,
    Editor,
    Files,
    Play,
    Pause,
    Finish,
    Credits
};
enum Mode { Main, Free, Rush, Single, Campaign };
struct App {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *screen;
    SDL_AudioDeviceID audio = 0;
    SDL_Joystick *joy = nullptr;
#ifndef __ANDROID__
    SDL_Joystick *joy2 = nullptr;
    Scene teamBack = Home;
#endif
    int mapping = 0;
    string rom;
    fs::path dir;
    Config cfg;
    Scene scene = Home, settingsBack = Home;
    Mode mode = Main;
    std::unique_ptr<Game> game;
    std::array<std::uint32_t, 256 * 240> pixels{};
    std::optional<Progress> slots[3];
    bool unlocked = false, quit = false, dirty = false;
    int slot = 0, round = 0, won = 0, binding = -1;
    string result, notice;
    Uint32 until = 0;
    Pack pack{Level{}};
    int current = 0, page = 0, brush = 1, tool = 0, chunk = 0;
    std::vector<Level> undo, redo;
#ifdef __ANDROID__
    std::unordered_map<SDL_FingerID, int> touches;
    int touchAt(float x, float y) {
        auto hit = [&](float cx, float cy, float r = 52) {
            return (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r;
        };
        if (hit(W - 66, 62, 45))
            return 256;
        if (hit(85, H - 130))
            return 1 << 6;
        if (hit(215, H - 130))
            return 1 << 7;
        if (hit(150, H - 195))
            return 1 << 4;
        if (hit(150, H - 65))
            return 1 << 5;
        if (hit(W - 235, H - 87, 58))
            return 1 << 1;
        if (hit(W - 110, H - 155, 58))
            return 1 << 0;
        if (hit(W / 2 - 68, H - 50, 44))
            return 1 << 2;
        if (hit(W / 2 + 68, H - 50, 44))
            return 1 << 3;
        return 0;
    }
    void touchOverlay() {
        auto d = ui::GetForegroundDrawList();
        auto key = [&](float x, float y, float radius, const char *name, int bit) {
            bool down = false;
            for (auto &t : touches)
                down |= bool(t.second & bit);
            d->AddCircleFilled({x, y}, radius,
                               down ? IM_COL32(255, 208, 80, 190) : IM_COL32(10, 24, 51, 135));
            d->AddCircle({x, y}, radius, mint, 32, 2);
            auto size = small->CalcTextSizeA(small->FontSize, 1000, 0, name);
            text(d, small, x - size.x / 2, y - size.y / 2, paper, name);
        };
        key(85, H - 130, 43, "<", 1 << 6);
        key(215, H - 130, 43, ">", 1 << 7);
        key(150, H - 195, 43, "^", 1 << 4);
        key(150, H - 65, 43, "v", 1 << 5);
        key(W - 235, H - 87, 53, "B", 1 << 1);
        key(W - 110, H - 155, 53, "A", 1 << 0);
        key(W / 2 - 68, H - 50, 36, "SEL", 1 << 2);
        key(W / 2 + 68, H - 50, 36, "START", 1 << 3);
        key(W - 66, 62, 38, "II", 256);
    }
#endif
    bool preview = true;
    char filename[1024] = "Mi campaña";
    std::vector<fs::path> files;
#ifdef AID_PS2
#include "../ps2/Pad.inc"
#endif
    fs::path slotPath(int i) { return dir / ("partida" + to_string(i + 1) + ".sav"); }
    void toast(string s) {
        notice = s;
        until = SDL_GetTicks() + 3500;
    }
    bool save(const fs::path &path, string data, string ok = "") {
#ifdef AID_PS2
        if (!saveConsoleFile(path, data)) {
            toast("No se pudo guardar. Revisá la tarjeta o el dispositivo.");
            return false;
        }
        if (!ok.empty())
            toast(ok);
        return true;
#else
        try {
            saveFile(path, data);
            if (!ok.empty())
                toast(ok);
            return true;
        } catch (const std::exception &e) {
            toast("Error al guardar. " + string(e.what()));
            return false;
        }
#endif
    }
    void connect() {
        if (binding >= 9) {
            auto *target = deviceFor(mapping);
            if (!target || !SDL_JoystickGetAttached(target))
                binding = -1;
        }
        if (joy && !SDL_JoystickGetAttached(joy)) {
            SDL_JoystickClose(joy);
            joy = nullptr;
        }
#ifdef __ANDROID__
        for (int i = 0; !joy && i < SDL_NumJoysticks(); i++)
            joy = SDL_JoystickOpen(i);
#else
        if (joy2 && !SDL_JoystickGetAttached(joy2)) {
            SDL_JoystickClose(joy2);
            joy2 = nullptr;
        }
        for (int i = 0; (!joy || !joy2) && i < SDL_NumJoysticks(); ++i) {
            auto id = SDL_JoystickGetDeviceInstanceID(i);
            if ((joy && SDL_JoystickInstanceID(joy) == id) || (joy2 && SDL_JoystickInstanceID(joy2) == id))
                continue;
            (joy ? joy2 : joy) = SDL_JoystickOpen(i);
        }
#endif
    }
    void full() { SDL_SetWindowFullscreen(window, cfg.full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }
    bool present(const fs::path &path) {
#ifdef AID_PS2
        // host: may support open even when the stat RPC is unavailable.
        return bool(std::ifstream(path, std::ios::binary));
#else
        return fs::exists(path);
#endif
    }
    void load() {
        if (!game) game = std::make_unique<Game>(rom);
#ifndef __PS2__
        fs::create_directories(dir);
#endif
        if (present(dir / "settings.ini"))
            try {
                cfg = Config::load(dir / "settings.ini");
                savedConfig = cfg.encode();
            } catch (...) {
                toast("Ajustes inválidos. Se usan los predeterminados.");
            }
        unlocked = present(dir / "victoria.dat");
        for (int i = 0; i < 3; i++)
            if (present(slotPath(i)))
                try {
                    slots[i] = progressFile(slotPath(i));
                    unlocked |= slots[i]->stage == 32;
                } catch (...) {
                    toast("No se pudo leer la partida " + to_string(i + 1));
                }
        if (present(dir / "taller.aic"))
            try {
                pack = readPack(dir / "taller.aic");
            } catch (...) {
                toast("No se pudo recuperar el taller.");
            }
        connect();
#ifndef AID_PS2
        if (cfg.full)
            full();
#endif
    }
    string savedConfig;
    void persist() {
        const auto data = cfg.encode();
        if (data != savedConfig && save(dir / "settings.ini", data))
            savedConfig = data;
        if (dirty)
            dirty = !save(dir / "taller.aic", packText(pack));
    }
    void launch(Mode m, int n = 0, const Progress *p = nullptr, int block = 0) {
        mode = m;
        round = n;
        won = 0;
        Run q;
#ifndef __ANDROID__
        q.coop = cfg.coop;
        q.friendly = cfg.friendly;
        q.skins = cfg.skin;
#endif
        q.rush = m == Rush;
        q.rules = q.rush ? cfg.rush : cfg.normal;
        if (m == Single || m == Campaign) {
            q.level = &pack.at(n);
            q.start.stage = q.level->base;
            q.block = block;
            preview = true;
        } else
            q.start.stage = q.rush ? n * 4 + 3 : n;
        if (p) {
            q.resume = true;
            q.start = *p;
            if (m != Main) {
                q.start.skate = 0;
                q.start.cap = 12;
                q.start.stage = q.rush ? n * 4 + 3 : q.level->base;
                q.start.weapon = 0;
#ifndef __ANDROID__
                q.start.partnerWeapon = -1;
                q.start.partnerSkate = 0;
#endif
            }
            if (!p->lives && q.rules.lives)
                q.start.lives = q.rules.lives;
        }
#ifdef AID_PS2
        ahead.reset();
        iconGame.reset();
        game.reset();
#endif
        game = std::make_unique<Game>(rom);
        game->begin(q);
        pauseHeld[0] = pauseHeld[1] = false;
        ahead.reset();
        track = -1;
        scene = Play;
        if (audio)
            SDL_ClearQueuedAudio(audio);
    }
    void leave() {
        scene = (mode == Campaign || mode == Single) ? Editor : Home;
        preview = true;
    }
    void back() {
        if (binding != -1) {
            binding = -1;
            return;
        }
        switch (scene) {
        case Home:
            break;
        case Play:
            scene = Pause;
            break;
        case Pause:
            scene = Play;
            break;
#ifndef __ANDROID__
        case TeamMenu:
            if (teamBack == Settings && settingsBack == Pause) {
                game->run.friendly = cfg.friendly;
                game->run.skins = cfg.skin;
            }
            scene = teamBack;
            persist();
            break;
#endif
        case Controls:
            scene = Settings;
            persist();
            break;
        case Settings:
            if (settingsBack == Pause)
                game->changeRules(mode == Rush ? cfg.rush : cfg.normal);
            scene = settingsBack;
            persist();
            break;
        case Confirm:
            scene = Slots;
            break;
        case Files:
            scene = Editor;
            break;
        case Finish:
            leave();
            break;
        default:
            scene = Home;
            persist();
            break;
        }
    }
    auto &keysFor(int player) {
#ifndef __ANDROID__
        if (player)
            return cfg.keys2;
#endif
        return cfg.keys;
    }
    auto &padFor(int player) {
#ifndef __ANDROID__
        if (player)
            return cfg.pad2;
#endif
        return cfg.pad;
    }
    SDL_Joystick *deviceFor(int player) {
#ifndef __ANDROID__
        if (bool(player) != (cfg.coop && cfg.swapPads))
            return joy2;
#endif
        return joy;
    }
    bool held(int code, int player = 0) {
        auto joy = deviceFor(player);
        if (!joy || code < 0)
            return false;
        if (code < 256)
            return code < SDL_JoystickNumButtons(joy) && SDL_JoystickGetButton(joy, code);
        if (code < 512)
            return SDL_JoystickNumHats(joy) > 0 && (SDL_JoystickGetHat(joy, 0) & (code - 256));
        int index = (code - 512) / 2;
        return index < SDL_JoystickNumAxes(joy) &&
               SDL_JoystickGetAxis(joy, index) * (code % 2 ? 1 : -1) > 16000;
    }
    int input(int player = 0) {
        int mask = 0;
#ifndef AID_PS2
        int count = 0;
        auto keys = SDL_GetKeyboardState(&count);
#endif
        for (int i = 0; i < 8; i++) {
#ifndef AID_PS2
            int key = keysFor(player)[i];
            if (keys && key > 0 && key < count && keys[key]) {
                mask |= 1 << i;
                continue;
            }
#endif
            if (held(padFor(player)[i], player))
                mask |= 1 << i;
        }
#ifdef __ANDROID__
        for (auto &touch : touches)
            mask |= touch.second & 255;
#endif
#ifdef AID_PS2
        auto pad = deviceFor(player);
        int x = axis(pad, 0), y = axis(pad, 1);
        if (!(mask & 192)) mask |= x < -16000 ? 64 : x > 16000 ? 128 : 0;
        if (!(mask & 48)) mask |= y < -16000 ? 16 : y > 16000 ? 32 : 0;
#endif
        if ((mask & 48) == 48)
            mask &= ~48;
        if ((mask & 192) == 192)
            mask &= ~192;
        return mask;
    }
    void bind(int code) {
        if (binding < 0 || binding >= 18 || code < 0 || code >= 1024)
            return;
        auto &a = binding < 9 ? keysFor(mapping) : padFor(mapping);
#ifndef __ANDROID__
        if (binding < 9) {
            auto &other = keysFor(!mapping);
            auto duplicate = std::find(other.begin(), other.end(), code);
            if (duplicate != other.end())
                std::swap(*duplicate, a[binding]);
        }
#endif
        auto it = std::find(a.begin(), a.end(), code);
        if (it != a.end())
            std::swap(*it, a[binding % 9]);
        else
            a[binding % 9] = code;
        binding = -1;
#ifdef AID_PS2
        // Commit once on leaving Controls, outside SDL's event pump.
        waitRelease = true;
#else
        persist();
#endif
    }
    void event(SDL_Event &e) {
#ifdef __ANDROID__
        if (e.type == SDL_APP_WILLENTERBACKGROUND || e.type == SDL_APP_DIDENTERBACKGROUND) {
            if (scene == Play)
                scene = Pause;
            touches.clear();
            persist();
        }
        if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_AC_BACK) {
            if (!e.key.repeat)
                back();
            return;
        }
        if (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION || e.type == SDL_FINGERUP) {
            if (e.type == SDL_FINGERUP)
                touches.erase(e.tfinger.fingerId);
            else if (scene == Play) {
                int key = touchAt(e.tfinger.x * W, e.tfinger.y * H);
                if (key == 256) {
                    if (e.type == SDL_FINGERDOWN)
                        back();
                    touches.erase(e.tfinger.fingerId);
                } else
                    touches[e.tfinger.fingerId] = key;
            }
        }
#endif
        if (e.type == SDL_QUIT)
            quit = true;
        if (e.type == SDL_JOYDEVICEADDED || e.type == SDL_JOYDEVICEREMOVED)
            connect();
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && scene == Play)
            scene = Pause;
        if (e.type == SDL_DROPFILE) {
            fs::path file = fs::u8path(e.drop.file);
            SDL_free(e.drop.file);
            if (scene == Editor || scene == Files || scene == Home)
                importPack(file);
            return;
        }
        bool key = e.type == SDL_KEYDOWN && !e.key.repeat;
        if (key && e.key.keysym.scancode == SDL_SCANCODE_F5 && binding < 0) {
            if (scene == Editor &&
                !ui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
                persist();
                launch(Single, current, nullptr, page * 2);
                return;
            }
            if ((scene == Play || scene == Pause) && mode == Single) {
                leave();
                return;
            }
        }
        if (key && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
            if (!ui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
                back();
            return;
        }
        auto isPad = [&](int j) {
            auto dev = deviceFor(j);
            if (!dev)
                return false;
            auto id = SDL_JoystickInstanceID(dev);
            return (e.type == SDL_JOYBUTTONDOWN && e.jbutton.which == id) ||
                   (e.type == SDL_JOYAXISMOTION && e.jaxis.which == id) ||
                   (e.type == SDL_JOYHATMOTION && e.jhat.which == id);
        };
        if (binding >= 0) {
            if (binding < 9 && key && e.key.keysym.scancode && e.key.keysym.scancode != SDL_SCANCODE_F11 &&
                e.key.keysym.scancode != SDL_SCANCODE_F5)
                bind(e.key.keysym.scancode);
            else if (binding >= 9 && isPad(mapping)) {
                if (e.type == SDL_JOYBUTTONDOWN)
                    bind(e.jbutton.button);
#ifndef AID_PS2
                if (e.type == SDL_JOYAXISMOTION && std::abs(int(e.jaxis.value)) > 23500)
                    bind(512 + e.jaxis.axis * 2 + (e.jaxis.value > 0));
                if (e.type == SDL_JOYHATMOTION && !e.jhat.hat && e.jhat.value)
                    bind(256 + e.jhat.value);
#endif
            }
            return;
        }
        if (key && e.key.keysym.scancode == SDL_SCANCODE_F11) {
            cfg.full = !cfg.full;
            full();
            persist();
            return;
        }
        if (scene != Play && scene != Pause)
            return;
        int players = 1;
#ifndef __ANDROID__
        if (game->run.coop)
            players = 2;
#endif
        for (int j = 0; j < players; j++) {
            int code = padFor(j)[8];
            bool pressed = key && e.key.keysym.scancode == keysFor(j)[8];
            if (isPad(j)) {
                if (e.type == SDL_JOYBUTTONDOWN)
                    pressed = e.jbutton.button == code;
                if (e.type == SDL_JOYHATMOTION)
                    pressed = e.jhat.value + 256 == code;
                if (e.type == SDL_JOYAXISMOTION && code >= 512 && e.jaxis.axis == (code - 512) / 2) {
                    bool down = held(code, j);
                    pressed = down && !pauseHeld[j];
                    pauseHeld[j] = down;
                }
            }
            if (pressed) {
                back();
                return;
            }
        }
    }
    bool pauseHeld[2]{};
    void finishRun(string msg) {
        result = msg;
        scene = Finish;
    }
    void tick(int mask, int partner = -1) {
#ifndef __ANDROID__
        if (game->run.coop)
            game->stepPair(mask, partner < 0 ? input(1) : partner);
        else
#endif
            game->step(mask);
        if (audio && SDL_GetQueuedAudioSize(audio) < 6000) {
            for (unsigned i = 0; i < game->count; i++)
                game->audio[i] = game->audio[i] * cfg.volume / 100;
            SDL_QueueAudio(audio, game->audio, game->count * 2);
        }
        if (mode == Rush && game->bossDown) {
            if (++won == 85) {
                auto p = game->progress();
                if (round == 7)
                    finishRun("¡Los ocho jefes derrotados!");
                else
                    launch(Rush, round + 1, &p);
            }
            return;
        }
        if (game->ending && game->ended) {
            finishRun("¡Campaña completa! Selector desbloqueado");
            return;
        }
        if (game->ended) {
            finishRun("Se acabaron las vidas");
            return;
        }
        if (!game->cleared)
            return;
        game->cleared = false;
        Progress p = game->progress();
        if (mode == Main) {
            slots[slot] = p;
            save(slotPath(slot), serialize(p), "Partida " + to_string(slot + 1) + " guardada");
            if (p.stage == 32) {
                unlocked = true;
                save(dir / "victoria.dat", "DELUXE\n");
                if (!game->ending)
                    finishRun("¡Campaña completa! Selector desbloqueado");
            }
        } else if (mode == Campaign && round + 1 < int(pack.size()))
            launch(Campaign, round + 1, &p);
        else
            finishRun(mode == Campaign ? "¡Campaña completada!" : "¡Nivel superado!");
    }
    SDL_Texture *wideTexture = nullptr;
    SDL_Texture *cover = nullptr;
    SDL_Texture *editorTexture = nullptr;
    std::vector<uint32_t> landscape = std::vector<uint32_t>(342 * 240);
    std::unique_ptr<Game> ahead;
    int track = -1;
    void loadCover() {
        // Let the cartridge finish scrolling its own title into view.
        auto original = std::make_unique<Game>(rom);
        for (int i = 0; i <= 300; i++)
            original->step(0);
        original->render(pixels.data());
        cover = SDL_CreateTexture(renderer, gameFormat, SDL_TEXTUREACCESS_STATIC, 256, 240);
        wideTexture =
            SDL_CreateTexture(renderer, gameFormat, SDL_TEXTUREACCESS_STREAMING, 342, 240);
        editorTexture =
            SDL_CreateTexture(renderer, gameFormat, SDL_TEXTUREACCESS_STREAMING, 256, 240);
        if (!cover || !wideTexture || !editorTexture)
            throw std::runtime_error(SDL_GetError());
#ifdef AID_PS2
        for (auto *texture : {screen, wideTexture, cover, editorTexture})
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);
#endif
        SDL_UpdateTexture(cover, nullptr, pixels.data(), 1024);
        ocean = pixels[0];
#ifndef AID_PS2
        ocean = (ocean & 0xff00ff00) | ((ocean >> 16) & 255) | ((ocean & 255) << 16);
#endif
    }
    Color ocean = ink;
    bool landscapeFrame() {
        auto &g = *game;
        auto &c = g.camera;
        if (!g.active || c.x < 0 || c.x > c.limit || !(c.mask & 8) || g.ending)
            return false;
        if (!ahead || track != g.loaded) {
            track = g.loaded;
            Run q = g.run;
            q.start.stage = c.stage;
            q.bonusArea = g.cpu.GetRam()[0x49];
            q.resume = false;
            q.scenery = true;
            q.rules.drain = 0;
            q.block = c.origin > 0 ? (c.origin + 128) / 128 : 0;
            if (!q.bonusArea && !q.rush && c.x > c.origin + 320)
                q.block = ((c.x + 128) / 256) * 2;
            ahead = std::make_unique<Game>(rom);
            ahead->begin(q);
        }
        // Keep the forward tile buffer at least one strip beyond the live view.
        int target = std::min(c.x + 112, c.limit);
        for (int n = 0; n < 145 && (!ahead->active || ahead->camera.x < target); n++) {
            auto &r = ahead->cpu.GetRam();
            int remain = target - (int(r[0x3a]) * 256 + r[6] - 256);
            ahead->scrollSpeed = std::clamp(remain, 0, 3);
#ifdef AID_PS2
            if (ahead->active) r[5] &= ~16; // The side strips only read nametables.
#endif
            ahead->step(0);
            if (ahead->active && r[0x2e] && ahead->camera.x >= c.limit)
                break;
        }
        int left = std::max(std::clamp(c.x - c.origin, 0, 32), 86 - (c.limit - c.x));
        for (int y = 0; y < 240; y++)
            std::copy_n(pixels.data() + 256 * y, 256, landscape.data() + 342 * y + left);
        g.panorama(landscape.data(), *ahead, left);
        SDL_UpdateTexture(wideTexture, nullptr, landscape.data(), 342 * 4);
        return true;
    }
    void drawGame() {
        bool wide = false;
#ifdef AID_PS2
        // Write straight into the GS upload buffer on a tightly packed surface.
        void *dst = nullptr;
        int pitch = 0;
        bool direct = false;
        if (cfg.aspect != 1 && SDL_LockTexture(screen, nullptr, &dst, &pitch) == 0) {
            if (pitch == 256 * 4) {
                game->render(static_cast<std::uint32_t *>(dst));
                direct = true;
            }
            SDL_UnlockTexture(screen);
        }
        if (!direct)
#endif
        {
            game->render(pixels.data());
            wide = cfg.aspect == 1 && landscapeFrame();
            if (!wide)
                SDL_UpdateTexture(screen, nullptr, pixels.data(), 1024);
        }
        float ratio = wide ? 16.f / 9 : cfg.aspect == 2 ? 256.f / 240 : 4.f / 3;
#ifdef AID_PS2
        ratio *= 15.f / 14;
        float w = std::min(H * ratio, W) * .94f, h = w / ratio;
#else
        float w = std::min(H * ratio, W), h = w / ratio;
#endif
        V a{(W - w) / 2, (H - h) / 2};
        auto d = ui::GetBackgroundDrawList();
        d->AddImage((ImTextureID)(intptr_t)(wide ? wideTexture : screen), a, {a.x + w, a.y + h});
        if (mode == Rush || mode == Campaign) {
            string hud = mode == Rush ? "JEFE " + to_string(round + 1) + "/8"
                                      : to_string(round + 1) + "/" + to_string(pack.size());
            float x = a.x + w - hud.size() * 14 - 22;
            box(d, x, a.y, hud.size() * 14 + 22, 29, ink);
            text(d, small, x + 11, a.y + 8, gold, hud);
        }
    }
    void rules(Rules &r, bool rush) {
        ui::PushItemWidth(308);
        ui::SliderInt("Vidas", &r.lives, 0, 99, r.lives ? "%d" : "Infinitas", ImGuiSliderFlags_AlwaysClamp);
        ui::SliderInt("Energía inicial", &r.energy, 1, 13, "%d / 13", ImGuiSliderFlags_AlwaysClamp);
        ui::Combo("Desgaste", &r.drain, "Desactivado\0Mitad\0Normal\0x 1.5\0Doble\0");
        if (rush) {
            int v = r.weapon - 1;
            ui::Combo("Arma", &v, "Hacha\0Bola de fuego\0");
            r.weapon = v + 1;
            ui::SliderInt("Resistencia del jefe", &r.bossHealth, 1, 4,
                          r.bossHealth == 1   ? "50 %%"
                          : r.bossHealth == 2 ? "100 %%"
                          : r.bossHealth == 3 ? "150 %%"
                                              : "200 %%",
                          ImGuiSliderFlags_AlwaysClamp);
        } else
            ui::Combo("Arma inicial", &r.weapon, "Ninguna\0Hacha\0Bola de fuego\0");
        ui::PopItemWidth();
        label("Llevá el control de vidas a cero para tener vidas infinitas.", muted);
    }
    void menu() {
        auto center = [](float w, float h) { panel("##menu", (W - w) / 2, (H - h) / 2, w, h); };
        switch (scene) {
        case Home: {
            auto d = ui::GetBackgroundDrawList();
            box(d, 0, 0, W, H, ocean);
            float x = W / 2, y = (H - 700) / 2;
            d->AddImage((ImTextureID)(intptr_t)cover, {x - 384, y + 1}, {x + 384, y + 280}, {0, 9.f / 240},
                        {1, 102.f / 240});
            auto middle = [&](float h, ImFont *font, Color color, string s) {
                float w = font->CalcTextSizeA(font->FontSize, 2000, 0, s.c_str()).x;
                text(d, font, x - w / 2, y + h, color, s);
            };
            middle(282, big, IM_COL32(167, 52, 22, 255), "D E L U X E");
            middle(279, big, gold, "D E L U X E");
            d->AddImage((ImTextureID)(intptr_t)cover, {x - 256, y + 592}, {x + 256, y + 652},
                        {0, 181.f / 240}, {1, 211.f / 240});
            middle(666, small, paper, "Galo Nicolas Piepoli Thierry");
#ifdef AID_PS2
            middle(702, ui::GetFont(), ink, "Cruceta o stick  Mover     X  Elegir     Círculo  Volver");
#endif
            ui::PushStyleColor(ImGuiCol_WindowBg, ocean);
            ui::PushStyleColor(ImGuiCol_Border, ocean);
            panel("##menu", x - 304, y + 309, 608, 282);
            ui::PopStyleColor(2);
            ui::PushFont(small);
            const char *names[] = {"CAMPAÑA PRINCIPAL",
                                   "BOSS RUSH",
                                   "TALLER DE NIVELES",
                                   "SELECTOR DE NIVELES",
                                   "Deluxe Settings",
#ifndef __ANDROID__
                                   cfg.coop ? "COOPERATIVO   [2J]" : "MULTIJUGADOR",
#endif
                                   "CRÉDITOS",
                                   "SALIR"};
            Scene targets[] = {Slots,    Boss, Editor, SelectStage, Settings,
#ifndef __ANDROID__
                               TeamMenu,
#endif
                               Credits,  Home};
            for (int i = 0; i < int(std::size(targets)); i++) {
                bool locked = i == 3 && !unlocked;
                at(65, 5 + i * (272 / int(std::size(targets))));
                ui::BeginDisabled(locked);
                ui::PushID(i);
                bool choose = ui::InvisibleButton("##option", {478, 34}, ImGuiButtonFlags_EnableNav);
                if (i == 0)
                    ui::SetItemDefaultFocus();
                bool hover = ui::IsItemHovered() || ui::IsItemFocused();
                if (ui::IsItemHovered())
                    ui::SetMouseCursor(ImGuiMouseCursor_Hand);
                auto pos = ui::GetItemRectMin();
                if (hover && !locked)
                    text(ui::GetWindowDrawList(), small, pos.x + 19, pos.y + 10, gold, ">");
                string name = locked ? "SELECTOR   [BLOQUEADO]" : names[i];
                text(ui::GetWindowDrawList(), small, pos.x + 61, pos.y + 12,
                     locked ? ocean : IM_COL32(154, 41, 38, 255), name);
                text(ui::GetWindowDrawList(), small, pos.x + 63, pos.y + 10,
                     locked  ? muted
                     : hover ? gold
                             : paper,
                     name);
                if (choose) {
                    if (targets[i] == Home)
                        quit = true;
                    else {
                        scene = targets[i];
#ifndef __ANDROID__
                        teamBack = Home;
#endif
                        settingsBack = Home;
                    }
                }
                ui::PopID();
                ui::EndDisabled();
            }
            ui::PopFont();
            break;
        }
        case Slots:
            center(660, 450);
            heading("CAMPAÑA PRINCIPAL");
            label("Se guarda al terminar cada fase. Al volver empezás en la siguiente.", muted);
            gap();
            for (int i = 0; i < 3; i++) {
                ui::PushID(i);
                auto &p = slots[i];
                bool resume = p && p->stage < 32;
                string desc = "Partida " + to_string(i + 1) + "     ";
                if (!p)
                    desc += "Vacía";
                else if (!resume)
                    desc += "Completada";
                else
                    desc += "Fase " + stage(p->stage) + "    /    " +
                            (p->lives ? to_string(p->lives) : "Inf.") + " vidas";
                if (button(desc, 393, 64, resume)) {
                    slot = i;
                    if (resume)
                        launch(Main, p->stage, &*p);
                    else if (p)
                        scene = Confirm;
                    else
                        launch(Main);
                }
                same();
                if (button("Nueva partida", 0, 64)) {
                    slot = i;
                    if (p)
                        scene = Confirm;
                    else
                        launch(Main);
                }
                ui::PopID();
            }
            gap();
            if (button("Volver"))
                back();
            break;
        case Confirm:
            center(560, 250);
            heading("NUEVA PARTIDA");
            label("Se reemplazará la partida " + to_string(slot + 1) + " al superar la primera fase.");
            label("El selector desbloqueado se conserva.", muted);
            gap();
            if (button("Empezar", 245, 45, true))
                launch(Main);
            same();
            if (button("Cancelar", 0, 45))
                back();
            break;
        case SelectStage:
            center(610, 570);
            heading("ELEGIR NIVEL");
            for (int i = 0; i < 32; i++) {
                if (i % 4)
                    same();
                if (button(stage(i), 131, 42, i % 4 == 3))
                    launch(Free, i);
            }
            label("Las fases doradas terminan con un jefe.", muted);
            if (button("Volver"))
                back();
            break;
        case Boss:
            center(636, 548);
            heading("BOSS RUSH");
            label("Ocho combates seguidos. Conservás las vidas entre jefes.");
            label("La energía se repone al entrar en cada arena.", muted);
            gap();
            rules(cfg.rush, true);
            gap();
            if (button("Empezar el desafío", 0, 48, true)) {
                persist();
                launch(Rush);
            }
            if (button("Restablecer", 279))
                cfg.rush = Config{}.rush;
            same();
            if (button("Volver"))
                back();
            break;
        case Settings: {
            center(636, 686);
            heading("Deluxe Settings");
            label("IMAGEN Y SONIDO", mint, small);
            ui::PushItemWidth(308);
            ui::Combo("Pantalla", &cfg.aspect,
                      "4:3   Clásico\0"
                      "16:9   Panorámico real\0"
                      "256 x 240   Píxel cuadrado\0");
            ui::SliderInt("Volumen", &cfg.volume, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp);
            ui::PopItemWidth();
#ifdef AID_PS2
            label("PS2   /   Triángulo pausa   ·   Círculo vuelve", muted);
#else
            bool f = cfg.full;
            if (ui::Checkbox("Pantalla completa   (F11)", &f)) {
                cfg.full = f;
                full();
            }
#endif
#ifndef __ANDROID__
#ifdef AID_PS2
            if (button("Mandos DualShock 2", 279)) {
#else
            if (button("Teclado y mandos", 279)) {
#endif
                mapping = 0;
                scene = Controls;
            }
            same();
            if (button("Cooperativo / fuego amigo")) {
                teamBack = Settings;
                scene = TeamMenu;
            }
#else
            if (button("Configurar teclado y joystick"))
                scene = Controls;
#endif
            gap(3);
            bool rushSettings = settingsBack == Pause && mode == Rush;
            label(rushSettings ? "BOSS RUSH" : "DIFICULTAD", mint, small);
            rules(rushSettings ? cfg.rush : cfg.normal, rushSettings);
            label(settingsBack == Pause ? "Los cambios se aplican al volver a la partida."
                                        : "Boss Rush tiene su propia dificultad.",
                  muted);
            if (button("Restablecer", 260)) {
                if (rushSettings)
                    cfg.rush = Config{}.rush;
                else
                    cfg.normal = Rules{};
                cfg.volume = 70;
                cfg.aspect = 0;
            }
            same();
            if (button("Guardar y volver", 0, 38, true))
                back();
            break;
        }
#ifndef __ANDROID__
        case TeamMenu: {
            center(826, 600);
            heading("COOPERATIVO LOCAL");
            bool live = teamBack == Settings && settingsBack == Pause;
            ui::BeginDisabled(live);
            if (button("1 jugador", 381, 44, !cfg.coop))
                cfg.coop = false;
            same();
            if (button("2 jugadores", 0, 44, cfg.coop))
                cfg.coop = true;
            ui::EndDisabled();
            label(live ? "Para cambiar la cantidad de jugadores, volvé al título."
                       : "El modo elegido se aplica a la campaña, Boss Rush, el selector y el taller.",
                  muted);
            gap();
            for (int j = 0; j < 2; j++) {
                ui::PushID(j);
                label("J" + to_string(j + 1) + "   " + skins[cfg.skin[j]].name, j ? mint : gold, small);
                for (int k = 0; k < int(std::size(skins)); k++) {
                    if (k)
                        same();
                    ui::PushID(k);
                    bool taken = cfg.skin[1 - j] == k;
                    ui::BeginDisabled(taken);
                    auto pos = ui::GetCursorScreenPos();
                    if (button(skins[k].name, 121, 49, cfg.skin[j] == k))
                        cfg.skin[j] = k;
                    for (int c = 0; c < 3; ++c) {
                        auto rgb = skins[k].colors[c];
                        box(ui::GetWindowDrawList(), pos.x + 6 + c * 36, pos.y + 38, 36, 6,
                            IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, taken ? 65 : 255));
                    }
                    ui::EndDisabled();
                    ui::PopID();
                }
                ui::PopID();
                gap(3);
            }
            label("Vidas y energía compartidas. Avancen juntos para mover la cámara.", paper);
            ui::Checkbox("Fuego amigo   /   Los proyectiles pueden dañar al compañero", &cfg.friendly);
            ui::Checkbox("Asignar el primer mando a J2 y el segundo a J1", &cfg.swapPads);
            label("Podés configurar los controles en Deluxe Settings.", muted);
            gap();
            if (button("Guardar y volver", 0, 46, true))
                back();
            break;
        }
#endif
        case Controls: {
            center(710, 660);
#ifndef __ANDROID__
            ui::BeginDisabled(binding >= 0);
            if (button("Controles J1", 320, 34, !mapping))
                mapping = 0;
            same();
            if (button("Controles J2", 0, 34, mapping))
                mapping = 1;
            ui::EndDisabled();
#else
            heading("CONTROLES");
#endif
            auto joy = deviceFor(mapping);
            const char *name = joy ? SDL_JoystickName(joy) : nullptr;
            label(joy ? string("Joystick   /   ") + (name ? name : "Mando")
                      : "Conectá un joystick para asignar sus botones o ejes.",
                  muted);
            const char *actions[] = {"Saltar", "Correr / atacar", "Select",  "Start",       "Arriba",
                                     "Abajo",  "Izquierda",       "Derecha", "Menú / pausa"};
            ui::BeginDisabled(binding >= 0);
            for (int i = 0; i < 9; i++) {
                ui::PushID(i);
                label(actions[i]);
                ui::SameLine(208);
#ifndef AID_PS2
                if (button(string(SDL_GetScancodeName(SDL_Scancode(keysFor(mapping)[i]))) + "##k", 220, 34))
                    binding = i;
                same();
#endif
                ui::BeginDisabled(!joy);
                if (button(padName(padFor(mapping)[i]) + "##p", 0, 34))
                    binding = i + 9;
                ui::EndDisabled();
                ui::PopID();
            }
            gap();
            if (button("Restablecer controles", 300)) {
                padFor(mapping) = Config{}.pad;
#ifndef AID_PS2
                // Keep the other player's keys, swapping only conflicting defaults.
                const Config defaults{};
                auto &keys = keysFor(mapping);
#ifndef __ANDROID__
                const auto &target = mapping ? defaults.keys2 : defaults.keys;
                auto &other = keysFor(!mapping);
                for (int i = 0; i < 9; ++i) {
                    auto it = std::find(other.begin(), other.end(), target[i]);
                    if (it != other.end())
                        std::swap(*it, keys[i]);
                    it = std::find(keys.begin(), keys.end(), target[i]);
                    if (it != keys.end())
                        std::swap(*it, keys[i]);
                    keys[i] = target[i];
                }
#else
                keys = defaults.keys;
#endif
#endif
            }
            same();
            if (button("Guardar y volver", 0, 38, true))
                back();
            ui::EndDisabled();
#ifdef AID_PS2
            label(binding >= 0 ? "Pulsá un botón del mando elegido." : "X para reasignar. Círculo para volver.",mint);
#else
            label(binding >= 0 ? (binding < 9 ? "Pulsá una tecla. Esc cancela. F5 y F11 están reservadas."
                                              : "Mové el eje o pulsá el botón. Esc cancela.")
                               : "Esc abre el menú. Las asignaciones repetidas se intercambian.",
                  mint);
#endif
            break;
        }
        case Pause:
            center(470, 336);
            heading("PAUSA");
            if (button("Continuar", 0, 50, true))
                back();
            if (button("Deluxe Settings")) {
                settingsBack = Pause;
                scene = Settings;
            }
            if (button(mode == Main ? "Reiniciar fase" : "Reiniciar intento")) {
                if (mode == Main) {
                    int here = game->loaded ? game->cpu.GetRam()[0x51] : game->run.start.stage;
                    if (slots[slot] && slots[slot]->stage < 32 && slots[slot]->stage == here)
                        launch(Main, 0, &*slots[slot]);
                    else
                        launch(Main, here);
                } else
                    launch(mode, mode == Rush || mode == Campaign ? 0 : round);
            }
            if (button(mode == Single || mode == Campaign ? "Volver al editor" : "Volver al título"))
                leave();
            break;
        case Finish:
            center(548, 271);
            heading("RESULTADO");
            label(result, mint);
            if (mode == Rush)
                label("Jefes vencidos   " + to_string(round + (won >= 85)) + " / 8");
            gap();
            if (button(mode == Single || mode == Campaign ? "Volver al editor" : "Volver al título", 0, 46,
                       true))
                leave();
            break;
        case Credits:
            center(610, 378);
            heading("CRÉDITOS");
            label("ADVENTURE ISLAND DELUXE", mint, small);
            gap();
            label("Galo Nicolas Piepoli Thierry", gold);
            label("Juego original de Hudson Soft y Westone");
            label("Port en C++ con Nestopia, SDL2 y Dear ImGui", muted);
            label("Tipografías Atkinson Hyperlegible y Press Start 2P", muted);
            gap();
            if (button("Volver"))
                back();
            break;
        case Editor:
            editor();
            break;
        case Files:
            library();
            break;
        case Play:
            return;
        }
        ui::End();
    }
    void edit() {
        if (undo.size() >= 64)
            undo.erase(undo.begin());
        undo.push_back(pack[current]);
        redo.clear();
        dirty = true;
    }
    void change(int i) {
        current = i;
        undo.clear();
        redo.clear();
        preview = true;
        page = 0;
        moving = -1;
        dirty = true;
    }
    void history(std::vector<Level> &from, std::vector<Level> &to) {
        if (from.empty())
            return;
        to.push_back(pack[current]);
        pack[current] = from.back();
        from.pop_back();
        page = std::min(page, pack[current].pages - 1);
        moving = -1;
        dirty = preview = true;
    }
    void importPack(const fs::path &path) {
        try {
            auto levels = readPack(path);
            bool empty = pack.size() == 1 && packText(pack) == packText(Pack{Level{}});
            if (pack.size() + levels.size() > 32 && !empty)
                throw std::runtime_error("Hay espacio para 32 fases.");
            if (empty)
                pack.clear();
            int n = pack.size();
            pack.insert(pack.end(), levels.begin(), levels.end());
            change(n);
            persist();
            scene = Editor;
            toast("Se añadieron " + to_string(levels.size()) + " niveles.");
        } catch (const std::exception &e) {
            toast("Error al importar. " + string(e.what()));
        }
    }
    void refresh() {
        files.clear();
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            auto p = it->path();
            if (p.filename() != "taller.aic" && (p.extension() == ".ail" || p.extension() == ".aic"))
                files.push_back(p);
        }
        std::sort(files.begin(), files.end());
    }
    void exportFile(bool all) {
        string s = filename;
        if (s.empty() || s.find_first_of("/\\:*?\"<>|") != string::npos || s.size() > 120) {
            toast("Elegí un nombre corto, sin barras ni signos especiales.");
            return;
        }
        fs::path p;
        for (int n = 0; n < 10000; n++) {
            p = dir / fs::u8path(s + (n ? " (" + to_string(n) + ")" : "") + (all ? ".aic" : ".ail"));
            if (!present(p)) {
                bool saved = save(p, packText(all ? pack : Pack{pack[current]}),
                                  "Guardado en " + p.filename().u8string());
                refresh();
#ifdef __ANDROID__
                if (saved) {
                    string path = p.u8string();
                    androidCall("exportPack", &path);
                }
#endif
                return;
            }
        }
    }
    void library() {
        panel("##library", (W - 820) / 2, (H - 620) / 2, 820, 620);
        heading("ARCHIVOS");
#ifdef AID_PS2
        label("Elegí un nombre para exportar o escribí un archivo con su extensión.", muted);
        if (button(string(filename) + "##file")) editName(2,filename);
#else
        label("Nombre para exportar o ruta completa para importar", muted);
        ui::SetNextItemWidth(-1);
        ui::InputText("##path", filename, sizeof filename);
#endif
        if (button("Exportar nivel  .ail", 238))
            exportFile(false);
        same();
        if (button("Exportar campaña  .aic", 264, 38, true))
            exportFile(true);
        same();
#ifdef AID_PS2
        if (button("Importar nombre"))
            importPack(dir / filename);
#else
        if (button("Importar ruta"))
            importPack(fs::u8path(filename));
#endif
#ifdef __ANDROID__
        if (button("Elegir archivo del teléfono"))
            androidCall("requestPack");
#endif
        gap();
        label("Elegí un archivo para añadirlo al final de la lista.", mint);
        ui::BeginChild("list", {0, 205}, ImGuiChildFlags_Borders);
        for (int i = 0; i < int(files.size()); i++) {
            ui::PushID(i);
            if (button(files[i].filename().u8string()))
                importPack(files[i]);
            ui::PopID();
        }
        if (files.empty())
#ifdef AID_PS2
            label("Copiá los archivos .ail y .aic a esta carpeta o importalos por nombre.", muted);
#else
            label("También podés arrastrar un .ail o .aic a la ventana.", muted);
#endif
        ui::EndChild();
        ui::TextWrapped("%s", dir.u8string().c_str());
#ifndef AID_PS2
        if (button("Copiar ruta de la carpeta", 310))
            SDL_SetClipboardText(dir.u8string().c_str());
        same();
#endif
        if (button("Actualizar", 160))
            refresh();
        same();
        if (button("Volver al editor"))
            back();
    }
    // Build the palette from the supplied game at run time. Subtract a frame
    // without the spawn so the editor never needs a distributed sprite sheet.
    std::array<SDL_Texture *, std::size(palette)> icons{};
    std::vector<decltype(pixels)> clean;
#ifdef AID_PS2
    Level iconLevel;
    std::unique_ptr<Game> iconGame;
    int iconFrame = 0;
#endif
    std::array<int, std::size(palette)> iconY{};
    int scan = 0;
    void nextIcon() {
        if (scan >= int(icons.size()))
            return;
        if (clean.empty()) clean.resize(6);
#ifdef AID_PS2
        // Yield between small batches so that the pointer keeps responding.
        if (!iconGame) {
            iconLevel.objects[14] = palette[scan].id;
            iconGame = std::make_unique<Game>(rom);
            Run q;
            q.level = &iconLevel;
            q.rules.drain = 0;
            iconGame->begin(q);
            iconFrame = 0;
        }
        auto &g = iconGame;
        for (int step = 0; step < 3; ++step) {
            g->step((iconFrame % 12 < 5 ? 2 : 0) | 128);
            ++iconFrame;
            if (iconFrame < 81 || (iconFrame - 81) % 4) continue;
            int j = (iconFrame - 81) / 4;
#else
        Level l;
        l.objects[14] = palette[scan].id;
        auto g = std::make_unique<Game>(rom);
        Run q;
        q.level = &l;
        q.rules.drain = 0;
        g->begin(q);
        for (int f = 0; f < 77; f++)
            g->step((f % 12 < 5 ? 2 : 0) | 128);
        for (int j = 0; j < 6; j++) {
            for (int k = 0; k < 4; k++)
                g->step(((77 + j * 4 + k) % 12 < 5 ? 2 : 0) | 128);
#endif
            if (!scan) {
                g->render(clean[j].data());
                if (j == 5) break;
                continue;
            }
            g->render(pixels.data());
            int delta = 0, best = 10000;
            for (int dx = -10; dx <= 10; dx++) {
                int diff = 0;
                for (int y = 64; y < 160; y += 4)
                    for (int x = 112; x < 228; x += 2)
                        if (clean[j][y * 256 + x + dx] != pixels[y * 256 + x])
                            ++diff;
                if (diff < best) {
                    best = diff;
                    delta = dx;
                }
            }
            int left = 240, right = 0, top = 190, bottom = 0;
            bool rear = palette[scan].id == 4 || palette[scan].id == 5;
            // Rolling stones approach from behind the player. At frame 100
            // both variants are clear of the starting sign and the player.
            if (rear && j != 5)
                continue;
            int x0 = rear ? (palette[scan].id == 4 ? 48 : 71) : 116;
            int y0 = rear ? (palette[scan].id == 4 ? 145 : 150) : 56;
            int side = palette[scan].id == 4 ? 24 : 16;
            for (int y = y0; y < (rear ? y0 + side : 176); y++)
                for (int x = x0; x < (rear ? x0 + side : 232); x++) {
                    int i = y * 256 + x;
                    int dx = (x - x0) * 2 - side + 1, dy = (y - y0) * 2 - side + 1;
                    if (rear ? dx * dx + dy * dy > side * side : clean[j][i + delta] == pixels[i])
                        pixels[i] = 0;
                    else {
                        left = std::min(x, left);
                        right = std::max(x, right);
                        top = std::min(y, top);
                        bottom = std::max(y, bottom);
                    }
                }
            if (right - left >= 6 && right - left < 50 && bottom - top < 48) {
                auto t = SDL_CreateTexture(renderer, gameFormat, SDL_TEXTUREACCESS_STATIC,
                                           right - left + 1, bottom - top + 1);
                if (t) {
                    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
                    SDL_UpdateTexture(t, nullptr, pixels.data() + top * 256 + left, 1024);
                    icons[scan] = t;
                    iconY[scan] = (top + bottom) / 2;
                }
#ifdef AID_PS2
                iconFrame = 101;
#endif
                break;
            }
#ifdef AID_PS2
            if (j == 5) break;
#endif
        }
#ifdef AID_PS2
        if (iconFrame < 101) return;
        iconGame.reset();
#endif
        ++scan;
        if (scan == int(icons.size())) std::vector<decltype(pixels)>().swap(clean);
    }
    void icon(int index, float x, float y, float size) {
        if (auto t = icons[index]) {
            int w, h;
            SDL_QueryTexture(t, nullptr, nullptr, &w, &h);
            float s = size / std::max(w, h);
            ui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)t, {x - w * s / 2, y - h * s / 2},
                                              {x + w * s / 2, y + h * s / 2});
        }
    }
    int dragging = 0, moving = -1, clipPage = -1, terrainFirst = 0, lastBase = -1;
    bool stroke = false, manager = false, grid = true;
    Level clipboard;
    std::array<SDL_Texture *, 64> tiles{};
    std::vector<int> choices;
    void terrain(Level l, SDL_Texture *target, bool sample = false) {
        l.objects.fill(0);
        auto g = std::make_unique<Game>(rom);
        Run q;
        if (sample) {
            l.pages = 32;
        } else if (page > 0) {
            // Start one half-screen before the selection and scroll into it.
            q.block = page * 2;
        }
        q.level = &l;
        q.scenery = true;
        q.start.stage = l.base;
        g->begin(q);
        int aim = sample ? 0 : page * 256;
        for (int f = 0; f < 115; f++) {
            auto &r = g->cpu.GetRam();
            g->scrollSpeed = std::clamp(aim - (int(r[0x3a]) * 256 + r[6] - 256), 0, 3);
            if (g->active)
                r[5] &= ~16;
            g->step(0);
            if (f >= 47 && g->active && g->camera.x >= aim)
                break;
        }
        g->render(pixels.data());
        // Keep the full playable preview. Only the terrain swatches are reduced.
        int div = sample ? sampleDiv : 1;
        if (div > 1)
            for (int y = 0; y < 240 / div; ++y)
                for (int x = 0; x < 256 / div; ++x)
                    pixels[y*(256/div) + x] = pixels[(y*256+x)*div];
        SDL_UpdateTexture(target, nullptr, pixels.data(), 1024 / div);
    }
    int piece(int id) const {
        for (int i = 1; i < int(icons.size()); ++i)
            if (palette[i].id == id)
                return i;
        return 0;
    }
    void jumpPage(int n) {
        n = std::clamp(n, 0, pack[current].pages - 1);
        if (page != n) {
            preview = true;
            page = n;
        }
    }
    void resizeLevel(int n) {
        auto &l = pack[current];
        if (n == l.pages)
            return;
        if (!ui::IsItemActive() || !resizing)
            edit();
        resizing = true;
        l.pages = std::clamp(n, 4, Level::maxPages);
        moving = -1;
        jumpPage(page);
        dirty = preview = true;
    }
    bool resizing = false;
    void startStroke() {
        if (!stroke) {
            edit();
            stroke = true;
        }
    }
    void timeline(Level &l) {
        at(18, 586);
        if (button("<", 42, 44))
            jumpPage(page - 1);
        at(742, 586);
        if (button(">", 42, 44))
            jumpPage(page + 1);
        at(68, 586);
        V a = ui::GetCursorScreenPos();
        ui::InvisibleButton("##map", {666, 44});
        auto d = ui::GetWindowDrawList();
        float step = 666.f / l.pages;
        if (ui::IsItemActive())
            jumpPage(int((ui::GetMousePos().x - a.x) / step));
        if (ui::IsItemHovered())
            ui::SetTooltip("Ir a pantalla %d",
                           1 + std::clamp(int((ui::GetMousePos().x - a.x) / step), 0, l.pages - 1));
        for (int i = 0; i < l.pages; i++) {
            float x = a.x + i * step;
            box(d, x, a.y, step - 1, 44, i == page ? gold : sea);
            for (int b = 0; b < 2; b++) {
                float h = 6 + (l.terrain[i * 2 + b] % 5) * 2;
                box(d, x + b * step / 2, a.y + 42 - h, step / 2 - 1, h, i == page ? ink : blue);
            }
            for (int j = 0; j < 16; j++) {
                int n = i * 16 + j, k = piece(l.objects[n]);
                if (k)
                    box(d, x + step * j / 16, a.y + std::clamp(20 - l.lift[n], 4, 26), 3, 5,
                        i == page ? ink
                        : k < 8   ? mint
                                  : coral);
            }
        }
        at(18, 645);
        label("Pantalla " + to_string(page + 1) + " / " + to_string(l.pages), gold);
        at(208, 645);
#ifdef AID_PS2
        label("L1 / R1  Página     Cuadrado  Borrar     L2 / R2  Deshacer y rehacer", muted);
#else
        label("Rueda para recorrer   ·   Clic derecho para borrar", muted);
#endif
    }
    void paint(Level &l) {
        if (preview) {
            terrain(l, editorTexture);
            preview = false;
        }
        at(18, 188);
        V a = ui::GetCursorScreenPos();
        ui::InvisibleButton("##lienzo", {768, 384},
                            ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        auto d = ui::GetWindowDrawList();
        d->AddImage((ImTextureID)(intptr_t)editorTexture, a, {a.x + 768, a.y + 384}, {0, 64.f / 240},
                    {1, 192.f / 240});
        V mouse = ui::GetMousePos();
        bool over = ui::IsItemHovered() || ui::IsItemActive() || dragging;
        float u = mouse.x - a.x, v = mouse.y - a.y;
        bool inside = over && u >= 0 && u < 768 && v >= 0 && v < 384;
        int c = std::clamp(int(u / 48), 0, 15), n = page * 16 + c;
        auto valid = [&](int i) {
            return i >= 8 && i < l.columns() - 4 && (!l.boss() || i < l.columns() - 48);
        };
        if (inside && ui::GetIO().MouseWheel != 0) {
            jumpPage(page + (ui::GetIO().MouseWheel < 0 ? 1 : -1));
            return;
        }
        if (!ui::IsMouseDown(0) && !ui::IsMouseDown(1))
            stroke = false;
        if (inside && ui::IsMouseClicked(2) && l.objects[n]) {
            brush = piece(l.objects[n]);
            tool = 0;
        }
        if (inside && ui::IsMouseClicked(0) && tool == 2 && valid(n) && l.objects[n])
            moving = n;
        if (moving >= 0 && !ui::IsMouseDown(0) && !ui::IsMouseReleased(0))
            moving = -1;
        int paintId = moving >= 0 ? piece(l.objects[moving]) : brush;
        auto anchor = [&](int k) { return iconY[k] ? iconY[k] : 154; };
        int lift = std::clamp(int(std::lround((anchor(paintId) - 64 - v / 3) / 8)), -9, 12);
        lift = std::clamp(lift, (anchor(paintId) - 180) / 8, (anchor(paintId) - 70) / 8);
        bool erase = ui::IsMouseDown(1) || tool == 3;
        if (dragging && ui::IsMouseReleased(0)) {
            if (inside && valid(n)) {
                edit();
                l.objects[n] = palette[dragging].id;
                l.lift[n] = lift;
            }
            dragging = 0;
        }
        if (!ui::IsMouseDown(0))
            dragging = 0;
        if (inside && ui::IsItemActive()) {
            if (tool == 1) {
                int b = n / 8, t = erase ? 0 : chunk;
                if ((!l.boss() || b < l.chunks() - 6) && l.terrain[b] != t) {
                    startStroke();
                    l.terrain[b] = t;
                    preview = true;
                }
            } else if (valid(n) && (tool != 2 || erase)) {
                int id = erase ? 0 : palette[brush].id;
                if (l.objects[n] != id || (id && l.lift[n] != lift)) {
                    startStroke();
                    l.objects[n] = id;
                    l.lift[n] = id ? lift : 0;
                }
            }
        }
        if (ui::IsMouseReleased(0) && moving >= 0) {
            if (inside && valid(n) && valid(moving)) {
                edit();
                if (moving != n) {
                    std::swap(l.objects[n], l.objects[moving]);
                    std::swap(l.lift[n], l.lift[moving]);
                }
                l.lift[n] = lift;
            }
            moving = -1;
        }
        d->PushClipRect(a, {a.x + 768, a.y + 384}, true);
        if (grid) {
            for (int row = 0; row < 16; row++)
                box(d, a.x, a.y + 24 * row, 768, 1, IM_COL32(0, 19, 38, 58));
            for (int col = 0; col < 16; col++)
                box(d, a.x + 48 * col, a.y, 1, 384, IM_COL32(0, 19, 38, 90));
        }
        box(d, a.x + 383, a.y, 2, 384, IM_COL32(255, 255, 255, 110));
        if (!page && tool != 1) {
            box(d, a.x, a.y, 384, 384, IM_COL32(10, 24, 51, 65));
            box(d, a.x + 20, a.y + 18, 112, 32, ink);
            text(d, small, a.x + 32, a.y + 28, mint, "INICIO");
        }
        if (page == l.pages - 1 || (l.boss() && page >= l.pages - 3)) {
            float cut = l.boss() ? 0 : 576;
            box(d, a.x + cut, a.y, 768 - cut, 384, IM_COL32(10, 24, 51, 88));
            box(d, a.x + 618, a.y + 18, 120, 32, ink);
            text(d, small, a.x + 637, a.y + 28, gold, l.boss() ? "JEFE" : "META");
        }
        if (inside) {
            bool enabled = tool == 1 ? (!l.boss() || n / 8 < l.chunks() - 6) : valid(n);
            float dx = tool == 1 ? 384 * (c / 8) : 48 * c;
            box(d, a.x + dx, a.y, tool == 1 ? 384 : 48, 384,
                enabled ? IM_COL32(255, 255, 255, 62) : IM_COL32(243, 63, 45, 78));
            if (enabled && (tool == 0 || moving >= 0) && !erase) {
                float y = a.y + 3 * (anchor(paintId) - 64 - 8 * lift);
                d->AddRect({a.x + 48 * c + 1, y - 23}, {a.x + 48 * c + 47, y + 23}, gold, 4, 0, 3);
                if (icons[paintId])
                    d->AddImage((ImTextureID)(intptr_t)icons[paintId], {a.x + 48 * c + 5, y - 19},
                                {a.x + 48 * c + 43, y + 19}, {0, 0}, {1, 1}, IM_COL32(255, 255, 255, 160));
            }
        }
        for (int k = 0; k < 16; k++) {
            int u = page * 16 + k, p = piece(l.objects[u]);
            if (!valid(u) || !p || u == moving)
                continue;
            float x = a.x + 48 * k + 24, y = a.y + std::clamp((anchor(p) - 64 - l.lift[u] * 8) * 3, 18, 366);
            d->AddCircleFilled({x, y}, 22, IM_COL32(10, 24, 51, 100));
            if (icons[p])
                icon(p, x, y, 41);
            else
                text(d, small, x - 6, y - 6, gold, to_string(p));
        }
        if (tool == 1)
            for (int b = 0; b < 2; b++) {
                float x = a.x + 12 + 384 * b;
                box(d, x, a.y + 338, 126, 33, ink);
                text(d, ui::GetFont(), x + 14, a.y + 344, mint,
                     "Pieza " + to_string(1 + l.terrain[page * 2 + b]));
            }
        d->PopClipRect();
        if (dragging && icons[dragging] && ui::IsMouseDragging(0)) {
            ui::GetForegroundDrawList()->AddImage((ImTextureID)(intptr_t)icons[dragging],
                                                  {mouse.x - 18, mouse.y - 18}, {mouse.x + 18, mouse.y + 18});
        }
        if (inside && tool == 2)
            ui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (inside && tool == 0 && !valid(n))
            ui::SetTooltip("Zona reservada");
    }
    void tray(Level &l) {
        if (lastBase != l.base) {
            for (auto &t : tiles) {
                if (t)
                    SDL_DestroyTexture(t);
                t = nullptr;
            }
            choices = game->brushes(l.base);
            terrainFirst = 0;
            chunk = choices[0];
            lastBase = l.base;
            preview = true;
        }
        if (tool != 1) {
            nextIcon();
            for (int i = 1; i < int(icons.size()); i++) {
                at(18 + 67 * (i - 1), 112);
                auto p = ui::GetCursorScreenPos();
                ui::PushID(i);
                if (button("##piece", 61, 60, brush == i && tool == 0)) {
                    brush = i;
                    tool = 0;
                }
                if (ui::IsItemActivated() && ui::IsMouseDown(0)) {
                    dragging = brush = i;
                    tool = 0;
                }
                if (ui::IsItemHovered())
                    ui::SetTooltip("%s", palette[i].name);
                if (icons[i])
                    icon(i, p.x + 30, p.y + 30, 39);
                else
                    text(ui::GetWindowDrawList(), small, p.x + 21, p.y + 23, muted, to_string(i));
                ui::PopID();
            }
        } else {
            at(18, 112);
            ui::BeginDisabled(terrainFirst == 0);
            if (button("<##prev", 42, 60))
                terrainFirst = std::max(0, terrainFirst - 8);
            ui::EndDisabled();
            at(1042, 112);
            ui::BeginDisabled(terrainFirst + 8 >= int(choices.size()));
            if (button(">##next", 42, 60))
                terrainFirst += 8;
            ui::EndDisabled();
            bool built = false;
            for (int i = 0; i < 8 && terrainFirst + i < int(choices.size()); i++) {
                int b = choices[terrainFirst + i];
                auto &t = tiles[b];
                if (!t && !built) {
                    t = SDL_CreateTexture(renderer, gameFormat, SDL_TEXTUREACCESS_STREAMING,
                                          256 / sampleDiv, 240 / sampleDiv);
                    if (t) {
                        Level sample;
                        sample.base = l.base;
                        sample.terrain.fill(b);
                        terrain(sample, t, true);
                    }
                    built = true;
                }
                at(68 + i * 122, 112);
                V a = ui::GetCursorScreenPos();
                ui::PushID(b);
                if (button("##brush", 116, 60, chunk == b))
                    chunk = b;
                ui::PopID();
                if (t)
                    ui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)t, {a.x + 4, a.y + 4},
                                                      {a.x + 112, a.y + 56}, {0, 98.f / 240},
                                                      {.5f, 200.f / 240});
                if (ui::IsItemHovered()) {
                    ui::BeginTooltip();
                    label("Pieza " + to_string(b + 1));
                    if (t)
                        ui::Image((ImTextureID)(intptr_t)t, {192, 192}, {0, 64.f / 240}, {.5f, 192.f / 240});
                    ui::EndTooltip();
                }
            }
        }
    }
    void order() {
        at(808, 235);
        ui::BeginChild("order", {276, 174}, ImGuiChildFlags_Borders);
        for (int i = 0; i < int(pack.size()); i++) {
            ui::PushID(i);
            if (button(to_string(i + 1) + "  " + pack[i].name, 0, 32, i == current))
                change(i);
            ui::PopID();
        }
        ui::EndChild();
        at(808, 417);
        ui::BeginDisabled(pack.size() >= 32);
        if (button("+ Nivel", 132)) {
            pack.emplace_back();
            change(pack.size() - 1);
        }
        same();
        if (button("Duplicar", 135)) {
            auto copy = pack[current];
            pack.insert(pack.begin() + current + 1, copy);
            change(current + 1);
        }
        ui::EndDisabled();
        at(808, 463);
        ui::BeginDisabled(!current);
        if (button("Subir", 132)) {
            std::swap(pack[current], pack[current - 1]);
            change(current - 1);
        }
        ui::EndDisabled();
        same();
        ui::BeginDisabled(current + 1 == int(pack.size()));
        if (button("Bajar", 135)) {
            std::swap(pack[current], pack[current + 1]);
            change(current + 1);
        }
        ui::EndDisabled();
        at(808, 509);
        if (button("Quitar", 132))
            ui::OpenPopup("Quitar nivel");
        same();
        if (button("Vaciar", 135))
            ui::OpenPopup("Vaciar taller");
        for (int all = 0; all < 2; all++) {
            if (ui::BeginPopupModal(all ? "Vaciar taller" : "Quitar nivel", nullptr,
                                    ImGuiWindowFlags_AlwaysAutoResize)) {
                label(all ? "¿Vaciar el taller? Los archivos exportados se conservan."
                          : "¿Quitar el nivel seleccionado?");
                if (button("Confirmar", 164)) {
                    if (all)
                        pack.clear();
                    else
                        pack.erase(pack.begin() + current);
                    if (pack.empty())
                        pack.emplace_back();
                    change(0);
                    ui::CloseCurrentPopup();
                }
                same();
                if (button("Cancelar", 164))
                    ui::CloseCurrentPopup();
                ui::EndPopup();
            }
        }
        at(808, 562);
        label(to_string(pack.size()) + " / 32 niveles", muted);
        at(808, 602);
        if (button("Jugar campaña", 276, 54, true)) {
            persist();
            launch(Campaign);
        }
    }
    void inspector(Level &l) {
        at(808, 245);
        label("AMBIENTE", mint, small);
        at(808, 271);
        ui::SetNextItemWidth(276);
        if (ui::BeginCombo("##theme", ("Fase " + stage(l.base) + (l.boss() ? "   + jefe" : "")).c_str())) {
            for (int i = 0; i < 32; i++)
                if (ui::Selectable((stage(i) + (i % 4 == 3 ? "   + jefe" : "")).c_str(), l.base == i)) {
                    edit();
                    l.base = i;
                    preview = true;
                }
            ui::EndCombo();
        }
        at(808, 324);
        label("LONGITUD", mint, small);
        at(808, 347);
        ui::SetNextItemWidth(276);
        int n = l.pages;
        if (ui::SliderInt("##length", &n, 4, Level::maxPages, "%d pantallas", ImGuiSliderFlags_AlwaysClamp))
            resizeLevel(n);
        if (!ui::IsItemActive())
            resizing = false;
        at(808, 391);
        if (button("-##length", 52, 34))
            resizeLevel(l.pages - 1);
        same();
        if (button("32 originales", 154, 34))
            resizeLevel(32);
        same();
        if (button("+##length", 52, 34))
            resizeLevel(l.pages + 1);
        at(808, 442);
        label("HERRAMIENTA", mint, small);
        at(808, 468);
        label(tool == 0   ? palette[brush].name
              : tool == 1 ? "Pieza " + to_string(chunk + 1)
              : tool == 2 ? "Mover y soltar"
                          : "Borrador",
              gold);
        at(808, 496);
        if (tool == 1) {
            if (button("Trazado original", 276, 36)) {
                edit();
                for (int i = 0; i < l.chunks(); i++)
                    l.terrain[i] = i % 64;
                preview = true;
            }
            at(808, 539);
            if (button("Rellenar con esta pieza", 276, 36)) {
                edit();
                l.terrain.fill(chunk);
                preview = true;
            }
        } else {
            label(tool == 2 ? "Arrastrá un objeto para" : "Arrastrá sobre la grilla", muted);
            at(808, 522);
            label(tool == 2 ? "cambiarlo de posición." : "para editar varias casillas.", muted);
            at(808, 554);
            ui::Checkbox("Mostrar grilla", &grid);
        }
        at(808, 608);
#ifdef AID_PS2
        if (button("Probar desde aquí   START", 276, 48, true)) {
#else
        if (button("Probar desde aquí   F5", 276, 48, true)) {
#endif
            persist();
            launch(Single, current, nullptr, page * 2);
        }
    }
    void editor() {
        panel("##editor", (W - 1104) / 2, (H - 684) / 2, 1104, 684);
        Level &l = pack[current];
        bool ctrl = ui::GetIO().KeyCtrl;
        if (!ui::GetIO().WantTextInput &&
            !ui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
            if (ctrl && ui::IsKeyPressed(ImGuiKey_Z))
                history(undo, redo);
            if (ctrl && ui::IsKeyPressed(ImGuiKey_Y))
                history(redo, undo);
            if (ui::IsKeyPressed(ImGuiKey_PageUp))
                jumpPage(page - 1);
            if (ui::IsKeyPressed(ImGuiKey_PageDown))
                jumpPage(page + 1);
        }
        at(18, 22);
        label("TALLER", gold, big);
        at(192, 14);
#ifdef AID_PS2
        if (button(l.name+"##name",270,39)) editName(1,l.name);
#else
        char buf[49]{};
        std::strncpy(buf, l.name.c_str(), 48);
        ui::SetNextItemWidth(270);
        if (ui::InputText("##name", buf, sizeof buf)) {
            l.name = buf;
            dirty = true;
        }
#endif
        at(478, 12);
        if (button("Guardar", 123, 40)) {
            dirty = true;
            persist();
            if (!dirty)
                toast("Taller guardado");
        }
        same();
        if (button("Archivos", 128, 40)) {
            refresh();
            scene = Files;
        }
        same();
        if (button("Probar nivel", 183, 40, true)) {
            persist();
            launch(Single, current);
        }
        same();
        if (button("Volver", 141, 40))
            back();
        at(18, 64);
        const char *tools[] = {"Objetos", "Terreno", "Mover", "Borrar"};
        for (int i = 0; i < 4; i++) {
            if (i)
                same();
            if (button(tools[i], 120, 38, tool == i)) {
                moving = -1;
                tool = i;
            }
        }
        at(550, 64);
        ui::BeginDisabled(undo.empty());
        if (button("Deshacer", 128))
            history(undo, redo);
        ui::EndDisabled();
        same();
        ui::BeginDisabled(redo.empty());
        if (button("Rehacer", 117))
            history(redo, undo);
        ui::EndDisabled();
        same();
        if (button("Copiar", 116)) {
            clipboard = l;
            clipPage = page;
            toast("Pantalla copiada");
        }
        same();
        ui::BeginDisabled(clipPage < 0);
        if (button("Pegar", 138)) {
            edit();
            for (int j = 0; j < 16; j++) {
                int d = page * 16 + j, s = clipPage * 16 + j;
                if (d >= 8 && d < l.columns() - 4) {
                    l.objects[d] = clipboard.objects[s];
                    l.lift[d] = clipboard.lift[s];
                }
                l.terrain[d / 8] = clipboard.terrain[s / 8];
            }
            preview = true;
        }
        ui::EndDisabled();
        tray(l);
        timeline(l);
        paint(l);
        at(808, 188);
        if (button("Nivel", 129, 39, !manager))
            manager = false;
        same();
        if (button("Campaña", 138, 39, manager))
            manager = true;
        if (manager)
            order();
        else
            inspector(l);
    }
};
// Exercise the same persistence and mode routing as the on-screen menus,
// using only a temporary directory created for --test.
static void checkSessions(App &a) {
    a.unlocked = false;
    a.pack.resize(2);
    a.pack[1].name = "Isla dos";
    a.pack[1].base = 3;
    a.pack[1].terrain[5] = 29;
    a.pack[1].objects[42] = 2;
    a.pack[1].lift[42] = 4;
    auto campaign = packText(a.pack);
    a.exportFile(true);
    a.exportFile(false);
    require(a.files.size() == 2);
    a.pack = {Level{}};
    for (auto &p : a.files)
        if (p.extension() == ".aic")
            a.importPack(p);
    require(packText(a.pack) == campaign);
    for (auto &p : a.files)
        if (p.extension() == ".ail")
            a.importPack(p);
    require(a.pack.size() == 3 && a.pack[2].objects[11] == 16);
    auto bad = a.dir / "bad.ail";
    saveFile(bad, "AID-PACK-1 2\n\"mal\" 35\n");
    a.importPack(bad);
    require(a.pack.size() == 3);
    a.cfg.volume = 38;
    a.cfg.normal.energy = 9;
    a.cfg.rush.lives = 8;
    a.persist();
    require(Config::load(a.dir / "settings.ini").encode() == a.cfg.encode());
    auto signal = [&](bool final) {
        for (int i = 0; i < 205; ++i)
            a.tick(0);
        auto &ram = a.game->cpu.GetRam();
        ram[0x45] = 1;
        ram[0x46] = final;
        for (int i = 0; i < 1250 && a.scene == Play && a.game->active; i++)
            a.tick(0);
    };
    a.launch(Free, 31);
    signal(true);
    require(!a.unlocked && a.scene == Finish);
    a.launch(Campaign);
    signal(false);
    require(a.round == 1 && a.scene == Play && !a.unlocked);
    for (int i = 0; i < 3; i++) {
        a.slot = i;
        require(!fs::exists(a.slotPath(i)));
        a.launch(Main, i);
        signal(false);
        require(progressFile(a.slotPath(i)).stage == i + 1);
    }
    require(!a.unlocked);
    a.launch(Main, 31);
    signal(true);
    require(a.unlocked && progressFile(a.slotPath(2)).stage == 32);
    for (int i = 0; i < 2; i++)
        require(progressFile(a.slotPath(i)).stage == i + 1);
    a.cfg.rush = {0, 11, 0, 2, 1};
    a.launch(Rush);
    int step = 0, previous = -1;
    for (int f = 0; f < 12000 && a.scene == Play; f++) {
        if (a.round != previous) {
            previous = a.round;
            step = 0;
        }
        a.tick((step % 9 < 5 ? 2 : 0) | (step % 44 < 30 ? 1 : 0));
        step++;
    }
    require(a.scene == Finish && a.round == 7 && a.won == 85);
    if (!a.joy) {
        int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 1);
        require(device >= 0);
        a.connect();
        require(a.joy);
        SDL_JoystickSetVirtualButton(a.joy, a.cfg.pad[0], 1);
        SDL_JoystickSetVirtualAxis(a.joy, 0, 26000);
        SDL_JoystickUpdate();
        require((a.input() & 129) == 129);
        SDL_JoystickDetachVirtual(device);
        a.connect();
    }
#ifndef __ANDROID__
    if (!a.joy && !a.joy2) {
        int one = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 1);
        int two = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 1);
        a.connect();
        require(a.joy && a.joy2);
        a.cfg.coop = true;
        SDL_JoystickSetVirtualButton(a.joy, a.cfg.pad[0], 1);
        SDL_JoystickSetVirtualButton(a.joy2, a.cfg.pad2[1], 1);
        SDL_JoystickUpdate();
        require(a.input() == 1 && a.input(1) == 2);
        a.cfg.swapPads = true;
        require(a.input() == 2 && a.input(1) == 1);
        SDL_JoystickDetachVirtual(two);
        SDL_JoystickDetachVirtual(one);
        a.connect();
    }
    a.cfg.coop = true;
    a.cfg.skin = {3, 4};
    a.persist();
    require(Config::load(a.dir / "settings.ini").encode() == a.cfg.encode());
    for (auto mode : {Main, Free, Single, Campaign, Rush}) {
        a.launch(mode);
        for (int t = 0; t < 205; ++t)
            a.tick(0, 0);
        require(a.game->run.coop && a.game->active && a.game->player(1, 0x584) != a.game->player(0, 0x584));
    }
    a.launch(Main);
    signal(false);
    require(progressFile(a.slotPath(a.slot)).partnerWeapon >= 0);
#endif
    std::puts("OK files, unlock, boss rush, joystick");
}
static void setup() {
    auto &io = ui::GetIO();
    io.IniFilename = nullptr;
#ifdef AID_PS2
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    io.ConfigInputTrickleEventQueue = false;
    ui::GetStyle().MouseCursorScale = 1.3f;
    io.Fonts->TexDesiredWidth = 512;
    auto font = [&](const char *name, float size) {
        ImFontConfig config;
        config.FontDataOwnedByAtlas = false;
        config.OversampleH = config.OversampleV = 1;
        bool normal = name[0]=='A';
        return io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char *>(normal?Atkinson:PressStart2P),
            normal?sizeof Atkinson:sizeof PressStart2P,size,&config);
    };
#else
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    char *path = SDL_GetBasePath();
    string root = path ? path : "./";
    SDL_free(path);
    auto font = [&](const char *name, float size) {
#ifdef __ANDROID__
        string asset = string("assets/") + name + ".ttf";
        SDL_RWops *rw = SDL_RWFromFile(asset.c_str(), "rb");
        if (!rw)
            throw std::runtime_error("Falta la fuente " + asset);
        auto length = SDL_RWsize(rw);
        void *data = IM_ALLOC(size_t(length));
        if (SDL_RWread(rw, data, 1, size_t(length)) != size_t(length)) {
            SDL_RWclose(rw);
            IM_FREE(data);
            throw std::runtime_error("No se pudo abrir " + asset);
        }
        SDL_RWclose(rw);
        return io.Fonts->AddFontFromMemoryTTF(data, int(length), size);
#else
        auto file = root + "assets/" + name + ".ttf";
        if (!fs::exists(fs::u8path(file)))
            throw std::runtime_error("Falta la fuente " + file);
        auto f = io.Fonts->AddFontFromFileTTF(file.c_str(), size);
        if (!f)
            throw std::runtime_error("No se pudo abrir " + file);
        return f;
#endif
    };
#endif
    font("Atkinson", 20);
    small = font("PressStart2P", 14);
    big = font("PressStart2P", 23);

    auto &s = ui::GetStyle();
    s.WindowPadding = {24, 24};
    s.FramePadding = {8, 7};
    s.ItemSpacing = {9, 9};
    s.WindowRounding = 10;
    s.FrameRounding = 5;
    s.GrabRounding = 4;
    s.WindowBorderSize = 2;
#ifdef AID_PS2
    s.AntiAliasedLines = s.AntiAliasedFill = false;
    s.FrameRounding = s.WindowRounding = s.GrabRounding = 0;
    s.ScrollbarSize = 18;
#else
    s.ScrollbarSize = 12;
#endif
    auto set = [&](int i, Color c) { s.Colors[i] = ui::ColorConvertU32ToFloat4(c); };
    set(ImGuiCol_WindowBg, ink);
    set(ImGuiCol_PopupBg, ink);
    set(ImGuiCol_Button, sea);
    set(ImGuiCol_ButtonHovered, blue);
    set(ImGuiCol_ButtonActive, 0xff847732);
    set(ImGuiCol_FrameBg, sea);
    set(ImGuiCol_Text, paper);
    set(ImGuiCol_SliderGrab, mint);
    set(ImGuiCol_SliderGrabActive, gold);
    set(ImGuiCol_CheckMark, mint);
    set(ImGuiCol_Border, blue);
    set(ImGuiCol_NavCursor, mint);
}
static void capture(SDL_Renderer *r, string name) {
    if (!std::getenv("DELUXE_CAPTURE"))
        return;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1120, 700, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_RenderReadPixels(r, nullptr, s->format->format, s->pixels, s->pitch);
    SDL_SaveBMP(s, (name + ".bmp").c_str());
    SDL_FreeSurface(s);
}
#ifdef AID_PS2
#include "../ps2/Boot.inc"
#endif
static int play(bool test, string rom) {
    SDL_SetMainReady();
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
    if (test)
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
#ifdef __PS2__
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK))
#else
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER))
#endif
        throw std::runtime_error(SDL_GetError());
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
#ifdef AID_PS2
    auto win = SDL_CreateWindow("Adventure Island Deluxe",0,0,test?1120:640,test?700:448,SDL_WINDOW_SHOWN);
#else
    auto win =
        SDL_CreateWindow("Adventure Island Deluxe", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1120, 700,
                         SDL_WINDOW_RESIZABLE | (test ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN));
#endif
    if (!win)
        throw std::runtime_error(SDL_GetError());
#ifndef AID_PS2
    SDL_SetWindowMinimumSize(win, 800, 500);
#endif
    auto r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!r)
        r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        throw std::runtime_error(SDL_GetError());
    auto tex = SDL_CreateTexture(r, gameFormat, SDL_TEXTUREACCESS_STREAMING, 256, 240);
    if (!tex)
        throw std::runtime_error(SDL_GetError());
    std::unique_ptr<App> app(new App{win, r, tex});
    auto &a = *app;
    ui::CreateContext();
    setup();
    ImGui_ImplSDL2_InitForSDLRenderer(win, r);
    ImGui_ImplSDLRenderer2_Init(r);
    a.rom = rom;
#ifdef AID_PS2
    if (!test && !mountGame(a,rom)) return 0;
    if (!test) ui::GetIO().Fonts->ClearTexData();
#endif
    SDL_AudioSpec spec{};
    spec.freq = Game::rate;
    spec.format = AUDIO_S16SYS;
    spec.channels = 1;
    spec.samples = 512;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        a.audio = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (a.audio)
        SDL_PauseAudioDevice(a.audio, 0);
    else
        a.toast("Audio no disponible");
    if (test)
        a.dir = fs::temp_directory_path() / ("aid-test-" + to_string(SDL_GetPerformanceCounter()));
#ifndef AID_PS2
    else {
        auto dir = SDL_GetPrefPath("GaloPiepoli", "AdventureIslandDeluxe");
        if (!dir)
            throw std::runtime_error(SDL_GetError());
        a.dir = fs::u8path(dir);
        SDL_free(dir);
    }
#endif
    a.load();
    a.loadCover();
    auto &io = ui::GetIO();
    double hz = SDL_GetPerformanceFrequency(), next = SDL_GetPerformanceCounter();
    const Scene tests[] = {Home,  Slots,   Settings,    Controls, Boss,  Editor,
                           Files, Credits, SelectStage, Pause,    Finish};
    int frame = 0;
    while (!a.quit) {
        int w, h;
        SDL_GetRendererOutputSize(r, &w, &h);
        float scale = std::max(0.1f, std::min(w / 1120.f, h / 700.f));
#ifdef AID_PS2
        if (!test) scale = std::min(w / 1184.f, h / 750.f);
#endif
        W = w / scale;
        H = h / scale;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_MOUSEMOTION) {
                e.motion.x = int(e.motion.x / scale);
                e.motion.y = int(e.motion.y / scale);
            }
            ImGui_ImplSDL2_ProcessEvent(&e);
            a.event(e);
        }
        if (test) {
#ifndef __ANDROID__
            if (frame == 23)
                a.scene = TeamMenu;
            if (frame == 24)
                a.launch(Main);
#endif
            if (frame < 22) {
                a.scene = tests[frame / 2];
                if (frame == 10) {
                    while (a.scan < int(a.icons.size()))
                        a.nextIcon();
                    a.pack[0].pages = 12;
                    a.pack[0].objects[9] = 17;
                    a.pack[0].objects[12] = 28;
                    a.pack[0].objects[11] = 16;
                    a.pack[0].objects[14] = 14;
                    a.unlocked = true;
                }
            }
            if (frame == 19) {
                a.scene = Editor;
                a.manager = true;
            }
            if (frame == 20 || frame == 21) {
                a.scene = Editor;
                a.tool = 1;
                a.manager = false;
            }
            if (frame == 22) {
                a.cfg.aspect = 1;
                a.cfg.normal.lives = 0;
                a.cfg.rush.lives = 0;
                a.launch(Main);
            }
            if (frame == 310) {
                require(a.game->active && a.game->cpu.GetRam()[6] != 0);
                a.launch(Rush);
            }
            if (frame == 430) {
                require(a.game->cpu.GetRam()[0x91] != 0);
                a.launch(Single);
            }
            if (frame == 555) {
                require(a.game->active && a.audio);
                a.scene = Editor;
                a.manager = false;
                a.tool = 0;
                a.preview = true;
            }
            if (frame == 558) {
                require(a.pack[0].objects[10] == 16);
            }
            if (frame == 560) {
                require(a.tool == 2);
            }
            if (frame == 564) {
                require(a.pack[0].objects[13] == 16 && !a.pack[0].objects[10]);
            }
            if (frame == 566) {
                require(!a.pack[0].objects[13]);
            }
            if (frame == 569) {
                require(a.pack[0].objects[13] == 17);
            }
            if (frame == 571) {
                require(a.pack[0].pages == 13);
            }
            if (frame == 572) {
                a.tool = 1;
            }
            if (frame == 582) {
                a.cfg.normal.lives = 3;
                a.launch(Free, 1);
            }
            if (frame == 782) {
                a.launch(Free, 2);
            }
            if (frame == 986) {
                checkSessions(a);
                std::puts("OK SDL Deluxe");
                break;
            }
        }
        SDL_SetRenderDrawColor(r, 6, 10, 24, 255);
        SDL_RenderClear(r);
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        io.DisplaySize = {W, H};
        io.DisplayFramebufferScale = {1, 1};
#ifdef AID_PS2
        if (!test) a.padUI(io);
#else
        int mx, my;
        SDL_GetMouseState(&mx, &my);
        if (SDL_GetMouseFocus() == win)
            io.AddMousePosEvent(mx / scale, my / scale);
#endif
        if (test && frame >= 555 && frame <= 571) {
            io.ConfigInputTrickleEventQueue = false;
            auto place = [&](int x, int y, int button, bool down) {
                io.AddMousePosEvent(x, y);
                io.AddMouseButtonEvent(button, down);
            };
            switch (frame) {
            case 556:
            case 557:
                place(530, 296, 0, frame == 556);
                break;
            case 558:
            case 559:
                place(336, 88, 0, frame == 558);
                break;
            case 560:
                place(530, 296, 0, true);
                break;
            case 561:
                io.AddMousePosEvent(674, 315);
                break;
            case 562:
                place(674, 315, 0, false);
                break;
            case 564:
            case 565:
                place(674, 315, 1, frame == 564);
                break;
            case 566:
                place(121, 148, 0, true);
                break;
            case 567:
                io.AddMousePosEvent(674, 315);
                break;
            case 568:
                place(674, 315, 0, false);
                break;
            case 569:
            case 570:
                place(1066, 417, 0, frame == 569);
                break;
            }
        }
        ui::NewFrame();
        if (a.scene == Play)
            a.tick(test ? (a.mode == Rush ? 0 : 128) : a.input());
        if (a.scene == Play || a.scene == Pause)
            a.drawGame();
        else if (a.scene != Home)
            background();
        a.menu();
#ifdef AID_PS2
        if (a.scene != Play && a.scene != Pause) a.ahead.reset();
        if (a.typing) a.namePanel();
#endif
#ifdef __ANDROID__
        if (a.scene == Play)
            a.touchOverlay();
        else
            a.touches.clear();
        if (io.WantTextInput && !SDL_IsTextInputActive())
            SDL_StartTextInput();
        if (!io.WantTextInput && SDL_IsTextInputActive())
            SDL_StopTextInput();
#endif
        if (a.until && !SDL_TICKS_PASSED(SDL_GetTicks(), a.until)) {
            auto d = ui::GetForegroundDrawList();
            box(d, 0, H - 46, W, 46, ink);
            text(d, ui::GetFont(), 24, H - 34, mint, a.notice);
        }
        ui::Render();
        SDL_RenderSetScale(r, scale, scale);
        ImGui_ImplSDLRenderer2_RenderDrawData(ui::GetDrawData(), r);
        SDL_RenderSetScale(r, 1, 1);
        if (test && (frame < 24 || frame == 570 || frame == 581 || frame == 774 || frame == 978 ||
                     frame == 65 || frame == 210 || frame == 275 || frame == 415 || frame == 530))
            capture(r, "deluxe" + to_string(frame));
        SDL_RenderPresent(r);
        frame++;
        if (!test) {
            next += hz / Game::fps;
            if (next + hz * 0.07 < SDL_GetPerformanceCounter())
                next = SDL_GetPerformanceCounter();
            while (SDL_GetPerformanceCounter() < next) {
                double ms = (next - SDL_GetPerformanceCounter()) * 1000 / hz;
                SDL_Delay(ms > 1.5 ? unsigned(ms - 0.5) : 0);
            }
        }
    }
    if (!test)
        a.persist();
    for (auto t : a.tiles)
        if (t)
            SDL_DestroyTexture(t);
    for (auto t : a.icons)
        if (t)
            SDL_DestroyTexture(t);
    if (a.joy)
        SDL_JoystickClose(a.joy);
#ifndef __ANDROID__
    if (a.joy2)
        SDL_JoystickClose(a.joy2);
#endif
    if (a.audio)
        SDL_CloseAudioDevice(a.audio);
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ui::DestroyContext();
    SDL_DestroyTexture(a.editorTexture);
    SDL_DestroyTexture(a.cover);
    SDL_DestroyTexture(a.wideTexture);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    return 0;
}
int main(int argc, char **argv) {
#ifdef __PS2__
    constexpr bool test = false;
#else
    bool test = argc > 1 && string(argv[1]) == "--test";
#endif
    string rom;
    if (test) {
        if (auto s = std::getenv("ROM_PATH"))
            rom = s;
    }
#ifdef AID_PS2
    else if (argc > 0 && argv[0])
        rom = argv[0];
#else
    else if (argc > 1)
        rom = argv[1];
#ifdef __ANDROID__
    else {
        return 1;
    }
#elif defined(_WIN32)
    else {
        wchar_t path[32768]{};
        OPENFILENAMEW dlg{};
        dlg.lStructSize = sizeof dlg;
        dlg.lpstrFile = path;
        dlg.nMaxFile = 32768;
        dlg.lpstrFilter = L"ROM NES (*.nes)\0*.nes\0Todos (*.*)\0*.*\0";
        dlg.lpstrTitle = L"Adventure Island Deluxe - Selecciona Adventure Island Classic (Europe).nes";
        dlg.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&dlg))
            return 0;
        rom = fs::path(path).u8string();
    }
#else
    else {
        std::cout << "Ruta de Adventure Island Classic (Europe).nes: " << std::flush;
        std::getline(std::cin, rom);
    }
#endif
#endif
    int status = 1;
    try {
        status = play(test, rom);
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << std::endl;
#ifdef __PS2__
        init_scr();
        scr_printf("Adventure Island Deluxe\n%s\n", ex.what());
        SDL_Delay(9000);
#else
        if (!test)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Adventure Island Deluxe", ex.what(), nullptr);
#endif
    }
    SDL_Quit();
    return status;
}
