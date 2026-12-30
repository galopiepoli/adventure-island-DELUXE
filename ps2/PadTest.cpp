// Linux/SDL regression test for the PS2 menu, including the actual scaled viewport.
#define main deluxe_entry
#include "../src/Play.cpp"
#undef main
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
    a->cfg.coop = true;
    SDL_JoystickSetVirtualButton(a->joy2, App::Square, 1);
    SDL_JoystickSetVirtualButton(a->joy, App::Cross, 1);
    SDL_JoystickUpdate();
    require(a->input() == 1 && a->input(1) == 2);
    std::puts("OK PS2 menu, pause, editor, keyboard and two controllers");
    return 0;
}
