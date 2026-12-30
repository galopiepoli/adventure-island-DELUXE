// Included in App. The menu uses the first port even when game pads are swapped.
enum Button {
    SelectPS,
    L3,
    R3,
    StartPS,
    UpPS,
    RightPS,
    DownPS,
    LeftPS,
    L2,
    R2,
    L1,
    R1,
    Triangle,
    Circle,
    Cross,
    Square
};
bool previousPad[16]{};
float px = 0, py = 0;
int typing = 0, letter = 0;
string draft;
bool waitRelease = false;
int axis(SDL_Joystick *d, int i) {
    if (!d || SDL_JoystickNumAxes(d) <= i)
        return 0;
    int n = SDL_JoystickGetAxis(d, i);
    return std::abs(n) < 9500 ? 0 : n;
}
void editName(int field, const string &initial) {
    typing = field;
    draft = initial;
    letter = 0;
    waitRelease = true;
}
static constexpr char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_.";
void namePanel() {
    auto *d = ui::GetForegroundDrawList();
    float x = (W - 760) / 2, y = (H - 460) / 2;
    box(d, 0, 0, W, H, IM_COL32(0, 0, 0, 165));
    box(d, x, y, 760, 460, ink);
    text(d, big, x + 28, y + 28, gold, typing == 1 ? "NIVEL" : "ARCHIVO");
    text(d, ui::GetFont(), x + 28, y + 85, paper, draft + "_");
    for (int i = 0; i < 40; ++i) {
        float a = x + 30 + (i % 10) * 70, b = y + 130 + (i / 10) * 61;
        box(d, a, b, 62, 52, i == letter ? gold : blue);
        text(d, small, a + 24, b + 19, i == letter ? ink : paper, string(1, letters[i]));
    }
    text(d, ui::GetFont(), x + 30, y + 396, mint,
         "X  Añadir       Cuadrado  Borrar       START  Aceptar       Círculo  Cancelar");
}
void padUI(ImGuiIO &io) {
    bool down[16], pressed[16];
    for (int i = 0; i < 16; ++i) {
        down[i] = joy && SDL_JoystickGetButton(joy, i);
        pressed[i] = down[i] && !previousPad[i];
        previousPad[i] = down[i];
    }
    io.MouseDrawCursor = scene != Play && !typing;
    if (!px) {
        px = W / 2 - 200;
        py = H / 2 - 19;
    }
    if (scene == Play || binding >= 0 || waitRelease || typing) {
        io.AddMouseButtonEvent(0, false);
        io.AddMouseButtonEvent(1, false);
        io.AddMouseButtonEvent(2, false);
        if (binding >= 0 && deviceFor(mapping) != joy && pressed[Circle])
            back();
        if (waitRelease && !down[Cross] && !down[Square] && !down[Circle])
            waitRelease = false;
        if (!typing || waitRelease)
            return;
        int col = (letter % 10 + 10 + pressed[RightPS] - pressed[LeftPS]) % 10;
        int row = (letter / 10 + 4 + pressed[DownPS] - pressed[UpPS]) % 4;
        letter = row * 10 + col;
        if (pressed[Cross] && draft.size() < 48)
            draft += letters[letter];
        if (pressed[Square] && !draft.empty()) {
            do {
                unsigned char c = draft.back();
                draft.pop_back();
                if ((c & 0xc0) != 0x80)
                    break;
            } while (!draft.empty());
        }
        if (pressed[StartPS] && !draft.empty()) {
            if (typing == 1) {
                pack[current].name = draft;
                dirty = true;
            } else
                std::snprintf(filename, sizeof filename, "%s", draft.c_str());
            typing = 0;
        }
        if (pressed[Circle])
            typing = 0;
        return;
    }
    bool popup = ui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    io.AddKeyEvent(ImGuiKey_Escape, popup && down[Circle]);
    if (!popup && pressed[Circle]) {
        back();
        return;
    }
    if (!popup && scene == Editor) {
        if (pressed[L1])
            jumpPage(page - 1);
        if (pressed[R1])
            jumpPage(page + 1);
        if (pressed[L2])
            history(undo, redo);
        if (pressed[R2])
            history(redo, undo);
        if (pressed[StartPS]) {
            persist();
            launch(Single, current, nullptr, page * 2);
            return;
        }
    }
    float dt = std::clamp(io.DeltaTime, 0.005f, 0.052f);
    float speed = down[Triangle] ? 125.f : 665.f;
    float vx = axis(joy, 0) / 32768.f, vy = axis(joy, 1) / 32768.f;
    if (scene == Home && (pressed[UpPS] || pressed[DownPS])) {
        int item = std::clamp(int((py - H / 2 + 36) / 34), 0, 7);
        int step = pressed[DownPS] ? 1 : -1;
        item = (item + 8 + step) % 8;
        if (item == 3 && !unlocked)
            item += step;
        px = W / 2 - 200;
        py = H / 2 - 19 + item * 34;
    } else if (scene != Home) {
        vy += down[DownPS] - down[UpPS];
    }
    vx += down[RightPS] - down[LeftPS];
    px = std::clamp(px + vx * speed * dt, 1.f, W - 2);
    py = std::clamp(py + vy * speed * dt, 1.f, H - 2);
    io.AddMousePosEvent(px, py);
    io.AddMouseButtonEvent(0, down[Cross]);
    io.AddMouseButtonEvent(1, down[Square]);
    io.AddMouseButtonEvent(2, down[R3]);
    float wheel = -axis(joy, 3) / 32768.f;
    if (scene != Editor)
        wheel += down[L1] - down[R1];
    if (wheel)
        io.AddMouseWheelEvent(0, wheel * dt * 12);
}
