// Player state occupies slot zero of each native object array. Swap only that
// slot and the individual movement/equipment fields, never the world or HUD.
void Game::selectPlayer(bool second) {
    if (team.second == second)
        return;
    auto &r = cpu.GetRam();
    auto exchange = [&](int i) { std::swap(r[i], team.other[i]); };
    for (int i = 0x6a; i <= 0x75; ++i)
        exchange(i);
    for (int i : {8, 0x79, 0x7a, 0x7b, 0x534, 0x535, 0x53a, 0x53b})
        exchange(i);
    for (int i = 0x554; i <= 0x684; i += 16)
        exchange(i);
    team.second = second;
}

void Game::coopSite(unsigned addr, uint &x, uint &y, uint &pc) {
    auto &r = cpu.GetRam();
    auto &p = team.other;
    if (addr == 0xb71e) {
        if (!r[0x41]) {
            for (int j = 0; j < 2; j++) {
                team.visible[j].swap(team.pending[j]);
                team.pending[j].clear();
            }
        }
        return;
    }
    if (addr == 0x80c4) {
        int weapon = p[0x6d], skate = p[0x6e], eggs = p[0x534];
        std::copy_n(r, 2048, p.begin());
        if (loaded && !team.retry) {
            p[0x6d] = weapon;
            p[0x6e] = skate;
            p[0x534] = eggs;
        } else if (!loaded && run.resume && run.start.partnerWeapon >= 0) {
            p[0x6d] = run.start.partnerWeapon;
            p[0x6e] = run.start.partnerSkate;
        }
        if (run.rules.weapon || run.rush)
            p[0x6d] = r[0x6d];
        if (!r[0x49])
            p[0x584] -= 24;
        team.retry = team.second = false;
        team.owner.fill(0);
        return;
    }
    if (!active)
        return;
    switch (addr) {
    case 0x811c:
        team.retry = true;
        break;
    case 0x80da:
        if (!team.second) {
            unsigned v = team.input;
            p[8] = 0;
            for (int i = 0; i < 8; i++, v >>= 1)
                p[8] = (p[8] << 1) | (v & 1);
        }
        break;
    case 0x82a8:
        // Both players must reach the finish gate before the scripted run.
        if (!p[0x7a] && (p[0x584] < 128 || p[0x594] || p[0x72])) {
            r[0x584] = std::min(int(r[0x584]), 148);
            pc = 0x8297;
        }
        break;
    case 0x80dd: {
        if (!team.second) {
            selectPlayer(true);
            pc = 0x80da;
            return;
        }
        selectPlayer(false);
        // Use the midpoint as a camera target, with a rear margin for the
        // trailing player. Limit each update to one native scroll increment.
        if (!r[0x2e] && !r[0x594] && !p[0x594]) {
            r[0x584] = std::min(224, int(r[0x584]));
            p[0x584] = std::min(224, int(p[0x584]));
            int rear = std::min(r[0x584], p[0x584]);
            int speed = std::max(0, std::min({3, (r[0x584] + p[0x584]) / 2 - 96, rear - 20}));
            team.realX = r[0x584];
            r[0x584] = 96 + speed;
        } else
            team.realX = -1;
        break;
    }
    case 0x80e0: {
        int dx = int(int8_t(r[0x3c]));
        if (team.realX >= 0)
            r[0x584] = team.realX + dx;
        int px = p[0x584] + 256 * int(int8_t(p[0x594])) + dx;
        p[0x584] = px;
        p[0x594] = (px >> 8) & 255;
        int py = p[0x5c4] + 256 * int(int8_t(p[0x6a])) + int(int8_t(r[0x3d]));
        p[0x5c4] = py;
        p[0x6a] = (py >> 8) & 255;
        break;
    }
    case 0xa966:   // Moving platform
    case 0xa6cf: { // Spring
        auto canLand = [&](const auto &v) {
            int dx = int(r[0x584 + x]) - v[0x584] + 256 * (int(int8_t(r[0x594 + x])) - int(int8_t(v[0x594])));
            int dy = int(r[0x5c4 + x]) - v[0x5c4];
            return !v[0x72] && !v[0x6a] && v[0x5d4] < 128 && std::abs(dx) < r[0x604 + x] + v[0x604] &&
                   dy >= (addr == 0xa966 ? 16 : 8) && dy < r[0x614 + x] + v[0x614];
        };
        bool first = canLand(r), other = canLand(p);
        if (!first && other)
            selectPlayer(!team.second);
        team.rider = first && other;
        if (team.rider && addr == 0xa6cf) {
            if (r[0x664 + x] || p[0x5d4] < 5) {
                p[0x5c4] = r[0x5c4 + x] - 19;
                p[0x5d4] = p[0x5b4] = p[0x6f] = p[0x70] = 0;
            } else {
                p[0x5d4] = 0x88;
                p[0x71] = p[0x6f] = 1;
            }
        }
        break;
    }
    case 0xa981:
        if (team.rider && r[0x8b] && r[0x5c4 + x] >= 23) {
            // Move the other rider by the same displacement without ticking
            // the platform a second time.
            int px = p[0x584] + 256 * p[0x594] - r[0] - 256 * r[1];
            p[0x584] = px;
            p[0x594] = (px >> 8) & 255;
            p[0x5c4] = r[0x5c4 + x] - 23;
            p[0x5d4] = p[0x5b4] = p[0x6f] = p[0x70] = 0;
        }
        break;
    case 0x87f6:
        y = 0;
        for (int i = 1; i < 16; i++)
            if (r[0x554 + i] && r[0x564 + i] == 0x42 && team.owner[i] == team.second)
                ++y;
        break;
    case 0x8814:
        team.owner[x] = team.second;
        break;
    case 0xad06:
        team.owner[x] = team.second;
        break;
    case 0x8e8e: {
        // Run each object only once. Give its AI and collision routine the
        // nearest eligible avatar, including vertical separation on platforms.
        int type = r[0x564 + x];
        auto distance = [&](const auto &v) {
            int dx = r[0x584 + x] + 256 * int(int8_t(r[0x594 + x])) - v[0x584] - 256 * int(int8_t(v[0x594]));
            int dy = int(r[0x5c4 + x]) - v[0x5c4];
            int miss = std::abs(dx) >= r[0x604 + x] + v[0x604] || std::abs(dy) >= r[0x614 + x] + v[0x614];
            return (v[0x72] || v[0x7a] || v[0x6a] ? 100000 : 0) + miss * 10000 + std::abs(dx) + std::abs(dy);
        };
        if (type == 0x42) {
            selectPlayer(!team.owner[x]);
            if (run.friendly && r[0x554 + x] != 255 && distance(r) < 10000 && !r[0x70])
                team.hit = x;
        } else if (type == 0xc7)
            selectPlayer(team.owner[x]);
        else
            selectPlayer(distance(p) < distance(r));
        break;
    }
    case 0x929e:
        // Tail-call the original damage handler with the projectile as collider.
        if (team.hit)
            pc = 0xc046;
        break;
    case 0x8e91:
        if (team.hit) {
            r[0x554 + team.hit] = 0;
            team.hit = 0;
        }
        selectPlayer(false);
        break;
    case 0x8ed3:
        if (!x && !r[0x684] && p[0x684])
            selectPlayer(true), pc = 0x8ed5;
        break;
    case 0x8ed7:
        if (!x) {
            team.drawing = true;
            std::copy_n(r + 0x700, 256, team.oam.begin());
            team.cursor = r[0x67];
            team.used = r[0x68];
            team.full = r[0x65];
            r[0x65] = r[0x68] = 0;
        }
        break;
    case 0xc4bb:
        if (team.drawing)
            team.pending[team.second].push_back({r[0x5c], r[0x60] + 1, r[0x701 + x], r[0x702 + x]});
        break;
    case 0x8eda:
        if (team.drawing) {
            team.drawing = false;
            std::copy(team.oam.begin(), team.oam.end(), r + 0x700);
            r[0x67] = team.cursor;
            r[0x68] = team.used;
            r[0x65] = team.full;
            if (!team.second && p[0x684]) {
                selectPlayer(true);
                x = 0;
                pc = 0x8ed7;
            } else
                selectPlayer(false);
        }
        break;
    case 0x80ef:
        if (r[0x72] || p[0x72]) {
            r[0x45] = 0;
            // A knockout ends the shared attempt, including simultaneous hits.
            if (r[0x72] == 255 || p[0x72] == 255)
                r[0x44] = 1;
        }
        break;
    case 0x9b57:
        p[0x7a] = 1;
        break;
    }
}

// Compose the same animated tiles that the native metasprite routine selected,
// with private palettes, without borrowing any of the enemies' palette slots.
void Game::drawTeam(std::uint32_t *out) {
    if (!(camera.mask & 16))
        return;
    auto &chr = ppu.GetChrMem();
    auto pal = ppu.GetPaletteRam();
    for (int j = 0; j < 2; ++j) {
        auto &tiles = team.visible[j];
        auto skin = run.skins[j];
        for (auto it = tiles.rbegin(); it != tiles.rend(); ++it) {
            auto &t = *it;
            for (int dy = 0; dy < 8 && t.y + dy < 240; dy++) {
                int addr = ((camera.control & 8) ? 4096 : 0) + t.tile * 16 + ((t.attr & 128) ? 7 - dy : dy);
                int low = chr.Peek(addr), high = chr.Peek(addr + 8);
                for (int dx = 0; dx < 8 && t.x + dx < 256; dx++) {
                    int b = (t.attr & 64) ? dx : 7 - dx;
                    int n = ((low >> b) & 1) | (((high >> b) & 1) << 1);
                    if (!n)
                        continue;
                    auto c = color(pal[16 + 4 * (t.attr & 3) + n]);
                    if (skin) {
                        auto rgb = textureColor(c);
                        int light = (3 * ((rgb >> 16) & 255) + 5 * ((rgb >> 8) & 255) + (rgb & 255)) / 9;
                        c = textureColor(deluxe::skins[skin].colors[light < 65 ? 0 : light < 155 ? 1 : 2]);
                    }
                    out[256 * (t.y + dy) + t.x + dx] = c;
                }
            }
        }
    }
}
