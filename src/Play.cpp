#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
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
static ImFont *small, *big, *title;
static float W, H;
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
static void logo() {
    auto d = ui::GetBackgroundDrawList();
    float x = (W - 1120) / 2, y = (H - 700) / 2;
    auto word = [&](float a, float b, const char *s, Color c) {
        for (int i : {-4, 0, 4})
            for (int j : {-4, 0, 4, 8})
                text(d, title, x + a + i, y + b + j, ink, s);
        text(d, title, x + a, y + b, c, s);
    };
    word(84, 126, "ADVENTURE", paper);
    word(162, 194, "ISLAND", gold);
    box(d, x + 203, y + 263, 238, 54, ink);
    box(d, x + 207, y + 267, 230, 42, coral);
    text(d, big, x + 251, y + 277, ink, "DELUXE");
    text(d, small, x + 46, y + 671, mint, "DELUXE");
    text(d, ui::GetFont(), x + 148, y + 667, paper, "Galo Nicolas Piepoli Thierry");
}
static string padName(int code) {
    if (code < 256)
        return "Botón " + to_string(code + 1);
    if (code >= 512)
        return "Eje " + to_string((code - 512) / 2 + 1) + (code % 2 ? " +" : " -");
    return "Cruceta " + to_string(code - 256);
}
enum Scene {
    Home,
    Slots,
    Confirm,
    SelectStage,
    Settings,
    Controls,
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
    int current = 0, page = 0, brush = 1, height = 0, tool = 0, chunk = 0;
    std::vector<Level> undo, redo;
    bool preview = true;
    char filename[1024] = "Mi campaña";
    std::vector<fs::path> files;
    fs::path slotPath(int i) { return dir / ("partida" + to_string(i + 1) + ".sav"); }
    void toast(string s) {
        notice = s;
        until = SDL_GetTicks() + 3500;
    }
    bool save(const fs::path &path, string data, string ok = "") {
        try {
            saveFile(path, data);
            if (!ok.empty())
                toast(ok);
            return true;
        } catch (const std::exception &e) {
            toast("Error al guardar. " + string(e.what()));
            return false;
        }
    }
    void connect() {
        if (joy && !SDL_JoystickGetAttached(joy)) {
            SDL_JoystickClose(joy);
            joy = nullptr;
        }
        for (int i = 0; !joy && i < SDL_NumJoysticks(); i++)
            joy = SDL_JoystickOpen(i);
    }
    void full() { SDL_SetWindowFullscreen(window, cfg.full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }
    void load() {
        game = std::make_unique<Game>(rom);
        fs::create_directories(dir);
        if (fs::exists(dir / "settings.ini"))
            try {
                cfg = Config::load(dir / "settings.ini");
            } catch (...) {
                toast("Ajustes inválidos. Se usan los predeterminados.");
            }
        unlocked = fs::exists(dir / "victoria.dat");
        for (int i = 0; i < 3; i++)
            if (fs::exists(slotPath(i)))
                try {
                    slots[i] = progressFile(slotPath(i));
                    unlocked |= slots[i]->stage == 32;
                } catch (...) {
                    toast("No se pudo leer la partida " + to_string(i + 1));
                }
        if (fs::exists(dir / "taller.aic"))
            try {
                pack = readPack(dir / "taller.aic");
            } catch (...) {
                toast("No se pudo recuperar el taller.");
            }
        connect();
        if (cfg.full)
            full();
    }
    void persist() {
        save(dir / "settings.ini", cfg.encode());
        if (dirty)
            dirty = !save(dir / "taller.aic", packText(pack));
    }
    void launch(Mode m, int n = 0, const Progress *p = nullptr, int block = 0) {
        mode = m;
        round = n;
        won = 0;
        Run q;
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
            }
            if (!p->lives)
                q.rules.lives = 0;
        }
        game = std::make_unique<Game>(rom);
        game->begin(q);
        scene = Play;
        if (audio)
            SDL_ClearQueuedAudio(audio);
    }
    void leave() { scene = (mode == Campaign || mode == Single) ? Editor : Home; }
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
        case Controls:
            scene = Settings;
            persist();
            break;
        case Settings:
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
    bool held(int code) {
        if (!joy)
            return false;
        if (code < 256)
            return SDL_JoystickGetButton(joy, code);
        if (code < 512)
            return SDL_JoystickGetHat(joy, 0) & (code - 256);
        return SDL_JoystickGetAxis(joy, (code - 512) / 2) * (code % 2 ? 1 : -1) > 16000;
    }
    int input() {
        int mask = 0;
        auto keys = SDL_GetKeyboardState(nullptr);
        for (int i = 0; i < 8; i++)
            if (keys[cfg.keys[i]] || held(cfg.pad[i]))
                mask |= 1 << i;
        if ((mask & 48) == 48)
            mask &= ~48;
        if ((mask & 192) == 192)
            mask &= ~192;
        return mask;
    }
    void bind(int code) {
        auto &a = binding < 9 ? cfg.keys : cfg.pad;
        auto it = std::find(a.begin(), a.end(), code);
        if (it != a.end())
            std::swap(*it, a[binding % 9]);
        else
            a[binding % 9] = code;
        binding = -1;
        persist();
    }
    void event(SDL_Event &e) {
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
        if (key && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
            if (!ui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
                back();
            return;
        }
        if (binding >= 0) {
            if (binding < 9 && key && e.key.keysym.scancode && e.key.keysym.scancode != SDL_SCANCODE_F11)
                bind(e.key.keysym.scancode);
            else if (binding >= 9) {
                if (e.type == SDL_JOYBUTTONDOWN)
                    bind(e.jbutton.button);
                if (e.type == SDL_JOYAXISMOTION && std::abs(int(e.jaxis.value)) > 23500)
                    bind(512 + e.jaxis.axis * 2 + (e.jaxis.value > 0));
                if (e.type == SDL_JOYHATMOTION && !e.jhat.hat && e.jhat.value)
                    bind(256 + e.jhat.value);
            }
            return;
        }
        if (key && e.key.keysym.scancode == SDL_SCANCODE_F11) {
            cfg.full = !cfg.full;
            full();
            persist();
            return;
        }
        if ((scene == Play || scene == Pause) &&
            ((key && e.key.keysym.scancode == cfg.keys[8]) ||
             (e.type == SDL_JOYBUTTONDOWN && e.jbutton.button == cfg.pad[8]) ||
             (e.type == SDL_JOYHATMOTION && e.jhat.value + 256 == cfg.pad[8]) ||
             (e.type == SDL_JOYAXISMOTION && cfg.pad[8] >= 512 && held(cfg.pad[8]) &&
              e.jaxis.axis == (cfg.pad[8] - 512) / 2 && !pauseHeld))) {
            back();
            pauseHeld = true;
            return;
        }
        if (e.type == SDL_JOYAXISMOTION && !held(cfg.pad[8]))
            pauseHeld = false;
    }
    bool pauseHeld = false;
    void finishRun(string msg) {
        result = msg;
        scene = Finish;
    }
    void tick(int mask) {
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
    void drawGame() {
        game->render(pixels.data());
        SDL_UpdateTexture(screen, nullptr, pixels.data(), 1024);
        float ratio = cfg.aspect == 0 ? 4.f / 3 : cfg.aspect == 1 ? 16.f / 9 : 256.f / 240;
        float w = std::min(H * ratio, W), h = w / ratio;
        V a{(W - w) / 2, (H - h) / 2};
        auto d = ui::GetBackgroundDrawList();
        d->AddImage((ImTextureID)(intptr_t)screen, a, {a.x + w, a.y + h});
        string hud;
        if (mode == Rush)
            hud = "BOSS " + to_string(round + 1) + "/8    ";
        if (mode == Campaign)
            hud = to_string(round + 1) + "/" + to_string(pack.size()) + "    ";
        int life = game->cpu.GetRam()[0x3f];
        if (!game->run.rules.lives)
            hud += "VIDAS INF";
        else if (life > 9 || mode == Rush)
            hud += "VIDAS " + to_string(life);
        if (!hud.empty()) {
            box(d, a.x, a.y, hud.size() * 14 + 24, 30, ink);
            text(d, small, a.x + 12, a.y + 9, mint, hud);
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
            logo();
            panel("##menu", (W - 1120) / 2 + 628, (H - 700) / 2 + 88, 408, 514);
            heading("ISLA PRINCIPAL");
            if (button("Campaña principal", 0, 52, true))
                scene = Slots;
            if (button("Boss Rush", 0, 47))
                scene = Boss;
            if (button("Editor y campañas", 0, 47))
                scene = Editor;
            ui::BeginDisabled(!unlocked);
            if (button(unlocked ? "Selector de niveles" : "Selector de niveles   /   Bloqueado", 0, 47))
                scene = SelectStage;
            ui::EndDisabled();
            if (button("Deluxe Settings", 0, 47)) {
                settingsBack = Home;
                scene = Settings;
            }
            if (button("Créditos", 0, 43))
                scene = Credits;
            if (button("Salir", 0, 39))
                quit = true;
            label(unlocked ? "Las 32 fases están disponibles." : "Completá la campaña para elegir fase.",
                  muted);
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
            center(636, 650);
            heading("Deluxe Settings");
            label("IMAGEN Y SONIDO", mint, small);
            ui::PushItemWidth(308);
            ui::Combo("Pantalla", &cfg.aspect,
                      "4:3   Clásico\0"
                      "16:9   Panorámico estirado\0"
                      "256 x 240   Píxel cuadrado\0");
            ui::SliderInt("Volumen", &cfg.volume, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp);
            ui::PopItemWidth();
            bool f = cfg.full;
            if (ui::Checkbox("Pantalla completa   (F11)", &f)) {
                cfg.full = f;
                full();
            }
            if (button("Configurar teclado y joystick"))
                scene = Controls;
            gap(3);
            label("DIFICULTAD", mint, small);
            rules(cfg.normal, false);
            label("Los cambios de dificultad se aplican al iniciar una sesión.", muted);
            if (button("Restablecer", 260)) {
                cfg.normal = Rules{};
                cfg.volume = 70;
                cfg.aspect = 0;
            }
            same();
            if (button("Guardar y volver", 0, 38, true))
                back();
            break;
        }
        case Controls: {
            center(710, 660);
            heading("CONTROLES");
            label(joy ? string("Joystick   /   ") + SDL_JoystickName(joy)
                      : "Conectá un joystick para asignar sus botones o ejes.",
                  muted);
            const char *actions[] = {"Saltar", "Correr / atacar", "Select",  "Start",       "Arriba",
                                     "Abajo",  "Izquierda",       "Derecha", "Menú / pausa"};
            ui::BeginDisabled(binding >= 0);
            for (int i = 0; i < 9; i++) {
                ui::PushID(i);
                label(actions[i]);
                ui::SameLine(208);
                if (button(string(SDL_GetScancodeName(SDL_Scancode(cfg.keys[i]))) + "##k", 220, 34))
                    binding = i;
                same();
                if (button(padName(cfg.pad[i]) + "##p", 0, 34))
                    binding = i + 9;
                ui::PopID();
            }
            gap();
            if (button("Restablecer", 300)) {
                cfg.keys = Config{}.keys;
                cfg.pad = Config{}.pad;
            }
            same();
            if (button("Guardar y volver", 0, 38, true))
                back();
            ui::EndDisabled();
            label(binding >= 0 ? (binding < 9 ? "Pulsá una tecla. Esc cancela."
                                              : "Mové el eje o pulsá el botón. Esc cancela.")
                               : "Esc abre el menú. Las asignaciones repetidas se intercambian.",
                  mint);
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
        dirty = true;
    }
    void history(std::vector<Level> &from, std::vector<Level> &to) {
        if (from.empty())
            return;
        to.push_back(pack[current]);
        pack[current] = from.back();
        from.pop_back();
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
        for (auto &e : fs::directory_iterator(dir, ec)) {
            auto p = e.path();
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
            if (!fs::exists(p)) {
                save(p, packText(all ? pack : Pack{pack[current]}),
                     "Guardado en " + p.filename().u8string());
                refresh();
                return;
            }
        }
    }
    void library() {
        panel("##library", (W - 820) / 2, (H - 620) / 2, 820, 620);
        heading("ARCHIVOS");
        label("Nombre para exportar o ruta completa para importar", muted);
        ui::SetNextItemWidth(-1);
        ui::InputText("##path", filename, sizeof filename);
        if (button("Exportar nivel  .ail", 238))
            exportFile(false);
        same();
        if (button("Exportar campaña  .aic", 264, 38, true))
            exportFile(true);
        same();
        if (button("Importar ruta"))
            importPack(fs::u8path(filename));
        gap();
        label("Hacé clic en un archivo para añadirlo al final de la lista.", mint);
        ui::BeginChild("list", {0, 205}, ImGuiChildFlags_Borders);
        for (int i = 0; i < int(files.size()); i++) {
            ui::PushID(i);
            if (button(files[i].filename().u8string()))
                importPack(files[i]);
            ui::PopID();
        }
        if (files.empty())
            label("También podés arrastrar un .ail o .aic a la ventana.", muted);
        ui::EndChild();
        ui::TextWrapped("%s", dir.u8string().c_str());
        if (button("Copiar ruta de la carpeta", 310))
            SDL_SetClipboardText(dir.u8string().c_str());
        same();
        if (button("Actualizar", 160))
            refresh();
        same();
        if (button("Volver al editor"))
            back();
    }
    // Build the palette from the supplied game at run time. Subtract a frame
    // without the spawn so the editor never needs a distributed sprite sheet.
    std::array<SDL_Texture *, std::size(palette)> icons{};
    std::vector<decltype(pixels)> clean = std::vector<decltype(pixels)>(6);
    std::array<int, std::size(palette)> iconY{};
    int scan = 0;
    void nextIcon() {
        if (scan >= int(icons.size()))
            return;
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
            if (!scan) {
                g->render(clean[j].data());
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
                auto t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                           right - left + 1, bottom - top + 1);
                if (t) {
                    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
                    SDL_UpdateTexture(t, nullptr, pixels.data() + top * 256 + left, 1024);
                    icons[scan] = t;
                    iconY[scan] = (top + bottom) / 2;
                }
                break;
            }
        }
        ++scan;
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
    SDL_Texture *swatch = nullptr;
    int swatchBase = -1, swatchChunk = -1;
    void terrain(Level l, SDL_Texture *target) {
        // Draw two native chunks with the original renderer. The overlays remain editable.
        l.objects.fill(0);
        l.terrain[0] = l.terrain[page * 2];
        l.terrain[1] = l.terrain[page * 2 + 1];
        auto g = std::make_unique<Game>(rom);
        Run q;
        q.level = &l;
        q.start.stage = l.base;
        g->begin(q);
        for (int i = 0; i < 52; i++) {
            if (i > 44)
                g->cpu.GetRam()[5] &= ~16;
            g->step(0);
        }
        g->render(pixels.data());
        SDL_UpdateTexture(target, nullptr, pixels.data(), 1024);
    }
    void canvas(Level &l) {
        if (preview) {
            terrain(l, screen);
            preview = false;
        }
        at(265, 165);
        auto a = ui::GetCursorScreenPos();
        auto d = ui::GetWindowDrawList();
        ui::InvisibleButton("##map", {512, 344},
                            ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        d->AddImage((ImTextureID)(intptr_t)screen, a, {a.x + 512, a.y + 344}, {0, 52.f / 240},
                    {1, 224.f / 240});
        V mouse = ui::GetMousePos();
        for (int c = 0; c < 16; c++) {
            int n = page * 16 + c;
            float x = a.x + 32 * c;
            bool allow = n >= 8 && n < 508;
            bool hover = ui::IsItemHovered() && mouse.x >= x && mouse.x < x + 32;
            if (!allow && !tool)
                box(d, x, a.y, 32, 344, IM_COL32(10, 24, 51, 135));
            box(d, x, a.y, c == 8 ? 3 : 1, 344, c == 8 ? paper : IM_COL32(255, 255, 255, 95));
            if (hover) {
                bool clear = ui::IsMouseDown(ImGuiMouseButton_Right);
                if (tool) {
                    int b = n / 8;
                    box(d, a.x + 256 * (c / 8), a.y, 256, 344, IM_COL32(255, 218, 100, 78));
                    if (ui::IsMouseClicked(0) || clear) {
                        int v = clear ? 0 : chunk;
                        if (l.terrain[b] != v) {
                            edit();
                            l.terrain[b] = v;
                            preview = true;
                        }
                    }
                    ui::SetTooltip("Tramo %d   /   Pieza %d", b + 1, l.terrain[b] + 1);
                } else if (allow) {
                    box(d, x, a.y, 32, 344, IM_COL32(255, 255, 255, 90));
                    if (ui::IsMouseDown(0) || clear) {
                        int id = clear ? 0 : palette[brush].id;
                        if (id != l.objects[n] || (id && height != l.lift[n])) {
                            edit();
                            l.objects[n] = id;
                            l.lift[n] = id ? height : 0;
                        }
                    }
                    const char *name = "Libre";
                    for (auto &p : palette)
                        if (p.id == l.objects[n])
                            name = p.name;
                    ui::SetTooltip("Columna %d   /   %s   /   Altura +%d", n + 1, name, l.lift[n] * 8);
                } else
                    ui::SetTooltip("Zona de entrada o salida");
            }
            if (int id = l.objects[n]) {
                int idx = 0;
                while (palette[idx].id != id)
                    ++idx;
                float y = a.y + std::max(18, (iconY[idx] ? iconY[idx] * 2 - 104 : 218) - l.lift[n] * 16);
                Color col = idx <= 5 ? gold : idx <= 7 || id == 54 ? mint : coral;
                if (icons[idx]) {
                    box(d, x + 1, y - 16, 30, 32, IM_COL32(6, 16, 37, 176));
                    box(d, x + 1, y + 14, 30, 3, col);
                    icon(idx, x + 16, y, 28);
                } else {
                    box(d, x + 1, y - 16, 30, 31, ink);
                    box(d, x + 3, y - 14, 26, 26, col);
                    string code = to_string(idx);
                    text(d, ui::GetFont(), x + (idx < 10 ? 10 : 5), y - 11, ink, code);
                }
            }
        }
        for (int b = 0; b < 2; b++) {
            float x = a.x + b * 256;
            box(d, x, a.y + 313, 256, 31, ink);
            text(d, ui::GetFont(), x + 12, a.y + 318, muted,
                 "Tramo " + to_string(page * 2 + b + 1) + "     /     Pieza " +
                     to_string(l.terrain[page * 2 + b] + 1));
        }
    }
    void editor() {
        nextIcon();
        panel("##editor", (W - 1110) / 2, (H - 684) / 2, 1110, 684);
        at(23, 24);
        label("TALLER", gold, big);
        at(265, 16);
        if (button("Archivos", 120)) {
            refresh();
            scene = Files;
        }
        same();
        if (button("Probar nivel", 152)) {
            persist();
            launch(Single, current);
        }
        same();
        if (button("Desde aquí", 145)) {
            persist();
            launch(Single, current, nullptr, page * 2);
        }
        same();
        if (button("Jugar campaña", 200, 38, true)) {
            persist();
            launch(Campaign);
        }
        same();
        if (button("Salir y guardar", 167))
            back();
        at(23, 85);
        label("CAMPAÑA", mint, small);
        at(23, 117);
        ui::BeginChild("order", {222, 282}, ImGuiChildFlags_Borders);
        for (int i = 0; i < int(pack.size()); i++) {
            ui::PushID(i);
            if (button(to_string(i + 1) + "   " + pack[i].name, 0, 36, i == current))
                change(i);
            ui::PopID();
        }
        ui::EndChild();
        at(23, 410);
        ui::BeginDisabled(pack.size() >= 32);
        if (button("+ Nivel", 105)) {
            pack.emplace_back();
            change(pack.size() - 1);
        }
        same();
        if (button("Duplicar", 107)) {
            auto copy = pack[current];
            pack.insert(pack.begin() + current + 1, copy);
            change(current + 1);
        }
        ui::EndDisabled();
        at(23, 457);
        ui::BeginDisabled(!current);
        if (button("Subir", 105)) {
            std::swap(pack[current], pack[current - 1]);
            change(current - 1);
        }
        ui::EndDisabled();
        same();
        ui::BeginDisabled(current + 1 == int(pack.size()));
        if (button("Bajar", 107)) {
            std::swap(pack[current], pack[current + 1]);
            change(current + 1);
        }
        ui::EndDisabled();
        at(23, 504);
        if (button("Quitar nivel", 222))
            ui::OpenPopup("Quitar nivel");
        if (ui::BeginPopupModal("Quitar nivel", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            label("¿Quitar el nivel seleccionado?");
            if (button("Quitar", 140)) {
                pack.erase(pack.begin() + current);
                if (pack.empty())
                    pack.emplace_back();
                change(0);
                ui::CloseCurrentPopup();
            }
            same();
            if (button("Cancelar", 140))
                ui::CloseCurrentPopup();
            ui::EndPopup();
        }
        at(23, 551);
        if (button("Vaciar taller", 222))
            ui::OpenPopup("Vaciar taller");
        if (ui::BeginPopupModal("Vaciar taller", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            label("Se quitarán los niveles del taller. Los archivos exportados se conservan.");
            if (button("Vaciar", 210)) {
                pack = {Level{}};
                change(0);
                ui::CloseCurrentPopup();
            }
            same();
            if (button("Cancelar", 210))
                ui::CloseCurrentPopup();
            ui::EndPopup();
        }
        at(23, 610);
        if (button("Guardar taller", 222)) {
            dirty = true;
            persist();
            if (!dirty)
                toast("Taller guardado");
        }
        Level &l = pack[current];
        at(265, 72);
        char buf[49]{};
        std::strncpy(buf, l.name.c_str(), 48);
        ui::SetNextItemWidth(242);
        if (ui::InputText("##name", buf, sizeof buf)) {
            l.name = buf;
            dirty = true;
        }
        same();
        ui::SetNextItemWidth(260);
        if (ui::BeginCombo(
                "##theme",
                ("Ambiente   " + stage(l.base) + (l.base % 4 == 3 ? "   + jefe" : "")).c_str())) {
            for (int i = 0; i < 32; i++)
                if (ui::Selectable((stage(i) + (i % 4 == 3 ? "   + jefe" : "")).c_str(), l.base == i)) {
                    edit();
                    l.base = i;
                    preview = true;
                }
            ui::EndCombo();
        }
        at(265, 116);
        if (button("<", 48, 35) && page) {
            page--;
            preview = true;
        }
        same();
        ui::SetNextItemWidth(396);
        int p = page + 1;
        if (ui::SliderInt("##page", &p, 1, 32, "Pantalla %d de 32", ImGuiSliderFlags_AlwaysClamp)) {
            page = p - 1;
            preview = true;
        }
        same();
        if (button(">", 48, 35) && page < 31) {
            page++;
            preview = true;
        }
        canvas(l);
        at(265, 520);
        ui::BeginDisabled(undo.empty());
        if (button("Deshacer", 117))
            history(undo, redo);
        ui::EndDisabled();
        same();
        ui::BeginDisabled(redo.empty());
        if (button("Rehacer", 117))
            history(redo, undo);
        ui::EndDisabled();
        same();
        if (button("Copiar", 121)) {
            clipboard = l;
            clipPage = page;
        }
        same();
        ui::BeginDisabled(clipPage < 0);
        if (button("Pegar", 127)) {
            edit();
            for (int i = 0; i < 16; i++) {
                int n = page * 16 + i, m = clipPage * 16 + i;
                if (n >= 8 && n < 508) {
                    l.objects[n] = clipboard.objects[m];
                    l.lift[n] = clipboard.lift[m];
                }
                l.terrain[n / 8] = clipboard.terrain[m / 8];
            }
            preview = true;
        }
        ui::EndDisabled();
        at(265, 576);
        label("Clic o arrastre para colocar. Botón derecho para borrar.", muted);
        at(265, 606);
        label("Los iconos indican la columna de aparición.", muted);
        at(265, 633);
        label("Probá el recorrido para comprobar saltos y alturas.", mint);
        at(802, 73);
        if (button("Objetos", 134, 36, !tool))
            tool = 0;
        same();
        if (button("Terreno", 141, 36, tool))
            tool = 1;
        if (!tool) {
            for (int i = 0; i < int(std::size(palette)); i++) {
                at(802 + 145 * (i % 2), 124 + 44 * (i / 2));
                V item = ui::GetCursorScreenPos();
                if (button((i ? string("     ") : "") + palette[i].name, 138, 36, i == brush))
                    brush = i;
                icon(i, item.x + 19, item.y + 18, 24);
            }
            at(802, 533);
            label("Elevación adicional", mint);
            at(802, 564);
            ui::SetNextItemWidth(282);
            ui::SliderInt("##lift", &height, 0, 12, "%d bloques", ImGuiSliderFlags_AlwaysClamp);
            at(802, 615);
            label("Cada bloque suma 8 píxeles.", muted);
        } else {
            at(802, 128);
            label("Piezas del ambiente", mint);
            at(802, 157);
            ui::BeginChild("tiles", {286, 319});
            for (int i = 0; i < 64; i++) {
                if (i % 4)
                    same();
                if (button(to_string(i + 1), 56, 30, chunk == i))
                    chunk = i;
                if (ui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
                    if (!swatch)
                        swatch = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                                   SDL_TEXTUREACCESS_STREAMING, 256, 240);
                    if (swatch && (i != swatchChunk || swatchBase != l.base)) {
                        swatchChunk = i;
                        swatchBase = l.base;
                        Level sample = l;
                        sample.terrain.fill(i);
                        terrain(sample, swatch);
                    }
                    if (swatch) {
                        ui::BeginTooltip();
                        ui::Image((ImTextureID)(intptr_t)swatch, {256, 172}, {0, 52.f / 240},
                                  {1, 224.f / 240});
                        ui::EndTooltip();
                    }
                }
            }
            ui::EndChild();
            at(802, 490);
            if (button("Usar trazado original", 282)) {
                edit();
                std::iota(l.terrain.begin(), l.terrain.end(), 0);
                preview = true;
            }
            at(802, 540);
            if (button("Rellenar con esta pieza", 282)) {
                edit();
                l.terrain.fill(chunk);
                preview = true;
            }
            at(802, 600);
            label("Elegí una pieza y hacé clic", muted);
            at(802, 626);
            label("en la mitad a reemplazar.", muted);
        }
    }
    int clipPage = -1;
    Level clipboard;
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
        int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 2, 10, 1);
        require(device >= 0);
        a.connect();
        require(a.joy);
        SDL_JoystickSetVirtualButton(a.joy, 0, 1);
        SDL_JoystickSetVirtualAxis(a.joy, 0, 26000);
        SDL_JoystickUpdate();
        require((a.input() & 129) == 129);
        SDL_JoystickDetachVirtual(device);
        a.connect();
    }
    std::puts("OK files, unlock, boss rush, joystick");
}
static void setup() {
    auto &io = ui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    char *path = SDL_GetBasePath();
    string root = path ? path : "./";
    SDL_free(path);
    auto font = [&](const char *name, float size) {
        auto file = root + "assets/" + name + ".ttf";
        if (!fs::exists(fs::u8path(file)))
            throw std::runtime_error("Falta la fuente " + file);
        auto f = io.Fonts->AddFontFromFileTTF(file.c_str(), size);
        if (!f)
            throw std::runtime_error("No se pudo abrir " + file);
        return f;
    };
    font("Atkinson", 20);
    small = font("PressStart2P", 14);
    big = font("PressStart2P", 23);
    title = font("PressStart2P", 52);
    auto &s = ui::GetStyle();
    s.WindowPadding = {24, 24};
    s.FramePadding = {8, 7};
    s.ItemSpacing = {9, 9};
    s.WindowRounding = 10;
    s.FrameRounding = 5;
    s.GrabRounding = 4;
    s.WindowBorderSize = 2;
    s.ScrollbarSize = 12;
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
static int play(bool test, string rom) {
    SDL_SetMainReady();
    if (test)
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER))
        throw std::runtime_error(SDL_GetError());
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    auto win =
        SDL_CreateWindow("Adventure Island Deluxe", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1120,
                         700, SDL_WINDOW_RESIZABLE | (test ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN));
    if (!win)
        throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(win, 800, 500);
    auto r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!r)
        r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        throw std::runtime_error(SDL_GetError());
    auto tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 240);
    if (!tex)
        throw std::runtime_error(SDL_GetError());
    App a{win, r, tex};
    a.rom = rom;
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
    else {
        auto dir = SDL_GetPrefPath("GaloPiepoli", "AdventureIslandDeluxe");
        if (!dir)
            throw std::runtime_error(SDL_GetError());
        a.dir = fs::u8path(dir);
        SDL_free(dir);
    }
    a.load();
    ui::CreateContext();
    setup();
    ImGui_ImplSDL2_InitForSDLRenderer(win, r);
    ImGui_ImplSDLRenderer2_Init(r);
    auto &io = ui::GetIO();
    double hz = SDL_GetPerformanceFrequency(), next = SDL_GetPerformanceCounter();
    const Scene tests[] = {Home,  Slots,   Settings,    Controls, Boss,  Editor,
                           Files, Credits, SelectStage, Pause,    Finish};
    int frame = 0;
    while (!a.quit) {
        int w, h;
        SDL_GetRendererOutputSize(r, &w, &h);
        float scale = std::max(0.1f, std::min(w / 1120.f, h / 700.f));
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
            if (frame < 22) {
                a.scene = tests[frame / 2];
                if (frame == 10) {
                    while (a.scan < int(a.icons.size()))
                        a.nextIcon();
                    a.pack[0].objects[11] = 16;
                    a.pack[0].objects[14] = 14;
                    a.unlocked = true;
                }
            }
            if (frame == 22)
                a.launch(Main);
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
        int mx, my;
        SDL_GetMouseState(&mx, &my);
        if (SDL_GetMouseFocus() == win)
            io.AddMousePosEvent(mx / scale, my / scale);
        ui::NewFrame();
        if (a.scene == Play)
            a.tick(test ? (a.mode == Rush ? 0 : 128) : a.input());
        if (a.scene == Play || a.scene == Pause)
            a.drawGame();
        else
            background();
        a.menu();
        if (a.until && !SDL_TICKS_PASSED(SDL_GetTicks(), a.until)) {
            auto d = ui::GetForegroundDrawList();
            box(d, 0, H - 46, W, 46, ink);
            text(d, ui::GetFont(), 24, H - 34, mint, a.notice);
        }
        ui::Render();
        SDL_RenderSetScale(r, scale, scale);
        ImGui_ImplSDLRenderer2_RenderDrawData(ui::GetDrawData(), r);
        SDL_RenderSetScale(r, 1, 1);
        if (test && (frame < 22 || frame == 275 || frame == 415 || frame == 530))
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
    if (a.swatch)
        SDL_DestroyTexture(a.swatch);
    for (auto t : a.icons)
        if (t)
            SDL_DestroyTexture(t);
    if (a.joy)
        SDL_JoystickClose(a.joy);
    if (a.audio)
        SDL_CloseAudioDevice(a.audio);
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ui::DestroyContext();
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    return 0;
}
int main(int argc, char **argv) {
    bool test = argc > 1 && string(argv[1]) == "--test";
    string rom;
    if (test) {
        if (auto s = std::getenv("ROM_PATH"))
            rom = s;
    } else if (argc > 1)
        rom = argv[1];
#ifdef _WIN32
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
    int status = 1;
    try {
        status = play(test, rom);
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << std::endl;
        if (!test)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Adventure Island Deluxe", ex.what(), nullptr);
    }
    SDL_Quit();
    return status;
}
