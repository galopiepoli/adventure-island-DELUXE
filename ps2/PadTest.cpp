// Linux/SDL regression test for the PS2 menu, including the actual scaled viewport.
#define main deluxe_entry
#include "../src/Play.cpp"
#undef main
#include "GsColor.hpp"
static_assert(deluxe::gsTint(0xffffffffu) == 0x40808080u);
static_assert(deluxe::gsTint(0) == 0);
static_assert(deluxe::gsTint(0xff804020u) == 0x40402010u);
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "PadTest line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    require(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK));
    auto *win = SDL_CreateWindow("PS2", 0, 0, 640, 448, SDL_WINDOW_HIDDEN);
    auto *r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    require(r);
    auto a = std::unique_ptr<App>(
        new App{win, r, SDL_CreateTexture(r, gameFormat, SDL_TEXTUREACCESS_STREAMING, 256, 240)});
    ui::CreateContext();
    setup();
    ImGui_ImplSDL2_InitForSDLRenderer(win, r);
    ImGui_ImplSDLRenderer2_Init(r);
    require(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 0) >= 0);
    require(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 0) >= 0);
    a->connect();
    require(a->joy && a->joy2);
    require(mountGame(*a, "./DELUXE.ELF"));
    ui::GetIO().Fonts->ClearTexData();
    a->load();
    a->loadCover();
    auto &io = ui::GetIO();
    std::printf("Atlas %d x %d\n", io.Fonts->TexWidth, io.Fonts->TexHeight);
    require(io.Fonts->TexWidth <= 512 && io.Fonts->TexHeight <= 512);
    float scale = 640.f / 1184;
    W = 640 / scale;
    H = 448 / scale;
    auto tick = [&](int key = -1, int down = 0) {
        if (key >= 0)
            SDL_JoystickSetVirtualButton(a->joy, key, down);
        SDL_JoystickUpdate();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            a->event(e);
        }
        SDL_RenderClear(r);
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        io.DisplaySize = {W, H};
        io.DeltaTime = .02f;
        a->padUI(io);
        ui::NewFrame();
        if (a->scene == Play)
            a->tick(a->input());
        if (a->scene == Play || a->scene == Pause)
            a->drawGame();
        else if (a->scene != Home)
            background();
        a->menu();
        if (a->typing)
            a->namePanel();
        ui::Render();
        SDL_RenderSetScale(r, scale, scale);
        ImGui_ImplSDLRenderer2_RenderDrawData(ui::GetDrawData(), r);
        SDL_RenderSetScale(r, 1, 1);
        SDL_RenderPresent(r);
    };
    auto tap = [&](int key) {
        tick(key, 1);
        tick(key, 0);
        tick();
    };
    tick();
    tick();
    tap(App::Cross);
    require(a->scene == Slots);
    tap(App::Cross);
    require(a->scene == Play);
    tap(App::Triangle);
    require(a->scene == Pause);
    tap(App::Circle);
    require(a->scene == Play);
    a->leave();
    tick();
    tap(App::DownPS);
    tap(App::DownPS);
    tap(App::Cross);
    require(a->scene == Editor);
    a->editName(1, "");
    tick();
    tap(App::RightPS);
    tap(App::Cross);
    tap(App::StartPS);
    require(a->pack[0].name == "B");
    tap(App::StartPS);
    require(a->scene == Play && a->mode == Single);
    auto click = [&](float x, float y) {
        a->px = x;
        a->py = y;
        tick();
        tap(App::Cross);
    };
    auto second = [&](int button) {
        SDL_JoystickSetVirtualButton(a->joy2, button, 1);
        tick();
        SDL_JoystickSetVirtualButton(a->joy2, button, 0);
        tick();
    };
    a->leave();
    a->scene = Home;
    const float menuY = H / 2 - 19;
    click(W / 2, menuY + 5 * 34);
    CHECK(a->scene == TeamMenu);
    click(W / 2 + 150, H / 2 - 216);
    CHECK(a->cfg.coop);
    tap(App::Circle);
    CHECK(a->scene == Home && Config::load("settings.ini").coop);
    click(W / 2, menuY);
    CHECK(a->scene == Slots);
    tap(App::Cross);
    CHECK(a->scene == Play && a->game->run.coop);
    for (int i = 0; i < 210; ++i)
        tick();
    CHECK(a->game->active);
    second(App::Triangle);
    CHECK(a->scene == Pause);
    tap(App::Circle);
    CHECK(a->scene == Play);
    a->leave();
    a->scene = Controls;
    tick();
    click(W / 2, H / 2 - 218);
    CHECK(a->binding == 9);
    SDL_JoystickSetVirtualAxis(a->joy, 0, 30000);
    tick();
    SDL_JoystickSetVirtualAxis(a->joy, 0, 0);
    tick();
    CHECK(a->binding == 9);
    tap(App::Square);
    CHECK(a->binding == -1 && a->cfg.pad[0] == App::Square && a->cfg.pad[1] == App::Cross);
    click(W / 2 + 160, H / 2 - 288);
    CHECK(a->mapping == 1);
    click(W / 2, H / 2 - 218);
    CHECK(a->binding == 9);
    tap(App::Circle);
    CHECK(a->binding == -1 && a->scene == Controls);
    click(W / 2, H / 2 - 218);
    second(App::R1);
    CHECK(a->cfg.pad2[0] == App::R1);
    tap(App::Circle);
    CHECK(a->scene == Settings && Config::load("settings.ini").encode() == a->cfg.encode());
    a->scene = Controls;
    click(W / 2, H / 2 - 218);
    CHECK(a->binding == 9);
    CHECK(!SDL_JoystickDetachVirtual(1));
    tick();
    CHECK(!a->joy2 && a->binding == -1 && a->input(1) == 0);
    CHECK(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 0) >= 0);
    tick();
    CHECK(a->joy2);
    a->dir = "ISLAND.NES"; // A file cannot be a directory, even as root.
    a->cfg.swapPads = true;
    tap(App::Circle);
    CHECK(a->scene == Settings && a->notice.find("guardar") != string::npos);
    a->dir = ".";
    a->cfg = Config{};
    a->cfg.coop = true;
    a->launch(Main);
    SDL_JoystickSetVirtualButton(a->joy2, App::Square, 1);
    SDL_JoystickSetVirtualButton(a->joy, App::Cross, 1);
    SDL_JoystickUpdate();
    require(a->input() == 1 && a->input(1) == 2);
    SDL_JoystickClose(a->joy);
    SDL_JoystickClose(a->joy2);
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ui::DestroyContext();
    a.reset();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
    std::puts("OK PS2 menus, coop start, remap, disconnect, failed save, editor and two controllers");
    return 0;
}
