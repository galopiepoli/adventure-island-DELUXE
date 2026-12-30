// SDL2main initializes PS2SDK, the IOP and the filesystem drivers before SDL_main.
static void bootCard(SDL_Renderer *r, const string &status, bool error) {
    SDL_SetRenderDrawColor(r, 10, 24, 51, 255);
    SDL_RenderClear(r);
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    auto &io = ui::GetIO();
    io.DisplaySize = {1120, 784};
    io.DisplayFramebufferScale = {1, 1};
    ui::NewFrame();
    auto *d = ui::GetBackgroundDrawList();
    text(d, big, 104, 183, gold, "ADVENTURE ISLAND DELUXE");
    text(d, small, 104, 243, mint, "PLAYSTATION 2");
    text(d, ui::GetFont(), 104, 328, paper, status);
    if (error) {
        text(d, ui::GetFont(), 104, 380, paper,
             "Copiá Adventure Island Classic (Europe).nes como ISLAND.NES");
        text(d, ui::GetFont(), 104, 414, paper,
             "junto a DELUXE.ELF o en mass:/DELUXE/. En PCSX2 activá HostFS.");
        text(d, small, 104, 534, gold, "X  REINTENTAR      CÍRCULO  SALIR");
    }
    ui::Render();
    SDL_RenderSetScale(r, 640.f / 1120, 448.f / 784);
    ImGui_ImplSDLRenderer2_RenderDrawData(ui::GetDrawData(), r);
    SDL_RenderSetScale(r, 1, 1);
    SDL_RenderPresent(r);
}
static bool mountGame(App &a, string boot) {
    std::replace(boot.begin(), boot.end(), '\\', '/');
    auto end = boot.find_last_of("/:");
    string base = end == string::npos ? "" : boot.substr(0, end + 1);
    a.connect();
    bool disc = base.find("cdrom") == 0 || base.find("cdfs") == 0;
    if (disc)
        base = "cdfs:/";
    for (;;) {
        bootCard(a.renderer, "Buscando ISLAND.NES...", false);
        bool found = false;
        for (auto &dir : std::vector<string>{base, "", "host:", "host:/", "mass:/DELUXE/", "mass:/", "cdfs:/",
                                             "cdrom0:/"}) {
            for (auto name :
                 {"ISLAND.NES", "island.nes", "Adventure Island Classic (Europe).nes", "ISLAND.NES;1"}) {
                string path = dir + name;
                if (!std::ifstream(path, std::ios::binary))
                    continue;
                found = true;
                try {
                    a.game = std::make_unique<Game>(path);
                } catch (const std::runtime_error &) {
                    continue;
                }
                a.rom = path;
                a.dir = dir.empty() ? "." : dir;
                if (disc || dir.find("cdrom") == 0 || dir.find("cdfs") == 0) {
                    a.dir = "mc0:/AIDELUXE";
                    std::error_code ec;
                    fs::create_directory(a.dir, ec);
                }
                bootCard(a.renderer, "Preparando la portada y los controles...", false);
                return true;
            }
        }
        bootCard(a.renderer, found ? "La ROM no coincide con la versión europea." : "No se encontró la ROM.",
                 true);
        bool ready = false;
        for (;;) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT)
                    return false;
                if (e.type == SDL_JOYDEVICEADDED || e.type == SDL_JOYDEVICEREMOVED)
                    a.connect();
            }
            if (a.joy && SDL_JoystickGetButton(a.joy, App::Circle))
                return false;
            if (!a.joy || !SDL_JoystickGetButton(a.joy, App::Cross))
                ready = true;
            else if (ready)
                break;
            SDL_Delay(20);
        }
    }
}
