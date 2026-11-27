// Compiled only into the isolated lab build. The harness discards the test save.
float probeLocal[2][3]{};
unsigned probeSamples[2]{};
int __cdecl measureHand(float x, float y, float z, float *distance, float tolerance, int h) {
    if (unsigned(h) < 2) {
        probeLocal[h][0] = x;
        probeLocal[h][1] = y;
        probeLocal[h][2] = z;
        ++probeSamples[h];
    }
    return fn<Nearby>(0x23cab0)(x, y, z, distance, tolerance, h);
}
void exercise(Ptr pc) {
    static unsigned phase = 0;
    static bool testKit = GetFileAttributesA("Data\\HolsterKitQA.flag") != INVALID_FILE_ATTRIBUTES;
    static bool testFlare = GetFileAttributesA("Data\\HolsterFlareQA.flag") != INVALID_FILE_ATTRIBUTES;
    static void *countFlares{};
    static int slot = -1;
    static DWORD generation{};
    static void *equipped{};
    if (!pc || phase > 1)
        return;
    auto lookup = [](unsigned id) {
        auto map = at<Ptr>(reinterpret_cast<void *>(0x11c54c0));
        auto n = at<unsigned>(map, 4);
        if (!n)
            return static_cast<Ptr>(nullptr);
        for (auto e = at<Ptr>(at<Ptr>(map, 8), 4 * (id % n)); e; e = at<Ptr>(e))
            if (at<unsigned>(e, 4) == id)
                return at<Ptr>(e, 8);
        return static_cast<Ptr>(nullptr);
    };
    Ptr grenade = lookup(0x4330), mine = lookup(0x433c);
    auto fail = [&](const char *why) {
        log(why, slot);
        phase = 2;
    };
    if (!grenade || !mine)
        return fail("TEST FAIL forms");
    if (!phase) {
        Hook measure{host + 0x23cd38, host + 0x23cab0, address(measureHand)};
        if (!patch(measure, measure.original, measure.replacement))
            return fail("TEST FAIL measuring hand");
        auto add = scripts->compile(
            "begin Function {}\n player.AddItem WeapGrenadeFrag 2 1\n player.AddItem WeapMineFrag 2 1\nend");
        if (!add)
            return fail("TEST FAIL setup");
        call(add);
        SlotItem original{};
        for (int i = 7; i >= 0; --i)
            if (!forms[i] && !fn<Resolve>(0x6929)(pc, i, &original)) {
                slot = i;
                break;
            }
        if (slot < 0)
            return fail("TEST FAIL needs free lab slot");
        bool wrote = fn<bool(__cdecl *)(Ptr, Ptr, int)>(0x146ae0)(pc, grenade, slot);
        if (!wrote || !fn<Resolve>(0x6929)(pc, slot, &original) || original.form != grenade)
            return fail("TEST FAIL native primary");
        if (!bind(slot, mine))
            return fail("TEST FAIL alternate bind");
        if (testKit) {
            void *assign = scripts->compile("int n\nbegin Function {n}\n SetFunctionValue (Call "
                                            "(CompileScript \"TTWVRLockKit/AssignPin.txt\") n)\nend");
            void *stock = scripts->compile("begin Function {}\n player.AddItem 0000000A 2 1\nend");
            call(stock);
            if (!kitToken || call(assign, slot + 1).number != slot + 1)
                return fail("TEST FAIL real kit assignment");
            if (bind(slot, grenade) || alternateAllowed(slot) || forms[slot] != mine)
                return fail("TEST FAIL reserved assignment");
            for (int h = 0; h < 2; ++h) {
                pulls[h] = {slot, true};
                SlotItem native{}, selected{};
                bool expected = fn<Resolve>(0x6929)(pc, slot, &native);
                if (resolve(h, pc, slot, &selected) != expected || selected.form != native.form ||
                    selected.form == mine)
                    return fail("TEST FAIL reserved draw");
                pulls[h] = {};
            }
            int moved = slot == 0 ? 1 : slot - 1;
            if (call(assign, moved + 1).number != moved + 1)
                return fail("TEST FAIL move kit");
            updateKitSlot();
            if (!alternateAllowed(slot) || alternateAllowed(moved) || forms[slot] != mine ||
                bind(moved, grenade) || bind(slot, kitToken) || bind(slot, lookup(0x0a)))
                return fail("TEST FAIL moved reservation");
            if (!fn<bool(__cdecl *)(Ptr, Ptr, int)>(0x146ae0)(pc, grenade, slot))
                return fail("TEST FAIL restore primary");
            log("TEST kit reserved and moved", moved, at<unsigned>(kitToken, 12));
        }
        for (int h = 0; h < 2; ++h) {
            pulls[h] = {slot, true};
            SlotItem a{}, p{};
            if (!resolve(h, pc, slot, &a) || a.form != mine || !a.weapon || a.count < 1)
                return fail("TEST FAIL mine inventory resolver");
            if (!resolve(1 - h, pc, slot, &p) || p.form != grenade)
                return fail("TEST FAIL primary isolation");
            pulls[h] = {};
        }
        if (flareToken && flareProvider) {
            if (!bind(slot, flareToken) || !bind(slot, mine))
                return fail("TEST FAIL flare assignment");
            log("TEST flare bridge", slot, at<unsigned>(flareToken, 12));
        }
        equipped =
            scripts->compile("begin Function {}\n SetFunctionValue (player.GetEquipped WeapMineFrag)\nend");
        if (testFlare) {
            auto supply = scripts->compile(
                "ref item\nint amount\nbegin Function {item}\n let amount := player.GetItemCount item\n if "
                "amount > 0\n  player.RemoveItem item amount 1\n endif\n player.AddItem item 1 1\nend");
            countFlares = scripts->compile(
                "ref item\nbegin Function {item}\n SetFunctionValue (player.GetItemCount item)\nend");
            if (!flareProvider || !flareToken || !supply || !countFlares || !bind(slot, flareToken))
                return fail("TEST FAIL flare setup");
            auto item = lookup((at<unsigned>(flareToken, 12) & 0xff000000) | 0x801);
            call(supply, item);
        }
        generation = loadTime;
        phase = 1;
        log("TEST WAIT_DRAW", slot);
        return;
    }
    if (!refreshed)
        return;
    if (generation == loadTime) {
        static bool verified = false;
        if (verified)
            return;
        if (testFlare) {
            auto item = lookup((at<unsigned>(flareToken, 12) & 0xff000000) | 0x801);
            static double baseline = call(countFlares, item).number;
            if (baseline != 1)
                return fail("TEST FAIL single flare setup");
            static bool drew = false;
            auto stock = call(countFlares, item).number;
            if (!drew && stock == baseline - 1) {
                drew = true;
                log("TEST FLARE HELD", slot);
            }
            if (drew && stock == baseline) {
                log("TEST PASS flare draw and stow", slot);
                phase = 2;
                return;
            }
        }
        if (!testFlare && call(equipped).number == 1 && at<int>(host, 0x1243fcc + 4) == slot) {
            verified = true;
            log("TEST WAIT_SAVE equipped mine", slot, at<unsigned>(mine, 12));
            return;
        }
        static DWORD last{};
        if (GetTickCount() - last < 100)
            return;
        last = GetTickCount();
        int nearest = fn<int(__cdecl *)(Ptr, int)>(0x23cbd0)(pc, 1);
        if (!probeSamples[1]) {
            static bool warned = false;
            if (!warned) {
                warned = true;
                log("TEST waiting controller pose");
            }
            return;
        }
        auto center = reinterpret_cast<float *>(host + 0x182fe48 + 16 * slot);
        if (auto out = std::fopen("TTWVRAdvancedHolsters.log", "a")) {
            std::fprintf(out, "TEST DELTA %.4f %.4f %.4f near=%d aimed=%d latched=%d\n",
                         center[0] - probeLocal[1][0], center[1] - probeLocal[1][1],
                         center[2] - probeLocal[1][2], nearest, pulls[1].slot, int(raw(1, true)));
            std::fclose(out);
        }
        return;
    }
    if (testKit) {
        int moved = slot == 0 ? 1 : slot - 1;
        if (alternateAllowed(moved) || bind(moved, grenade) || !alternateAllowed(slot))
            return fail("TEST FAIL reloaded reservation");
    }
    SlotItem primary{}, alt{};
    if (forms[slot] != mine || !altResolve(pc, slot, &alt) || alt.form != mine ||
        !fn<Resolve>(0x6929)(pc, slot, &primary) || primary.form != grenade)
        return fail("TEST FAIL reload");
    if (!bind(slot, mine) || forms[slot])
        return fail("TEST FAIL clear");
    pulls[0] = {slot, true};
    bool resolved = resolve(0, pc, slot, &alt);
    pulls[0] = {};
    if (resolved || alt.form)
        return fail("TEST FAIL empty fell back to primary");
    log("TEST PASS save reload clear", slot, at<unsigned>(primary.form, 12));
    phase = 2;
}

// The runner drives an actual simulated trigger while Fallout's InventoryMenu is open.
void exercisePauseWheel(Ptr pc, bool inventory) {
    static int phase{}, slot{-1};
    static std::string originalLabel, originalIcon;
    static std::array<Ptr, 8> originals{}, previousAlts{};
    static Ptr selected{};
    if (!pc || phase < 0)
        return;
    auto fail = [&](const char *why) { log(why, slot); phase = -1; };
    if (!phase) {
        for (int i = 0; i < 8; ++i)
            if (at<unsigned>(forms[i], 12) == 0x433c)
                slot = i;
        if (slot < 0)
            return;
        phase = 1;
        return;
    }
    if (!inventory)
        return;
    auto menu = at<Ptr>(reinterpret_cast<void *>(0x11d9ea4));
    if (!menu)
        return;
    auto wheel = reinterpret_cast<PauseWheel *>(menu + 0xe8);
    Ptr tile = wheel->slots[slot];
    if (!tile || !wheel->tile)
        return;
    using Trait = unsigned(__cdecl *)(const char *);
    static const auto icon = reinterpret_cast<Trait>(0xa01860)("_HotKeyIcon");
    if (phase == 1) {
        reinterpret_cast<void(__thiscall *)(PauseWheel *, bool)>(0x701760)(wheel, true);
        reinterpret_cast<void(__thiscall *)(PauseWheel *, int)>(0x701e00)(wheel, slot);
        originalLabel = tileText(tile, tileString);
        originalIcon = tileText(tile, icon);
        if (originalLabel.empty() || originalIcon.empty())
            return fail("TEST FAIL no main-slot name or icon");
        log("TEST WHEEL hold trigger", slot);
        phase = 2;
    } else if (phase == 2 && pauseBank.root) {
        reinterpret_cast<void(__thiscall *)(PauseWheel *, int)>(0x701e00)(wheel, slot);
        std::string alternate = tileText(tile, tileString);
        if (auto out = std::fopen("TTWVRAdvancedHolsters.log", "a")) {
            std::fprintf(out, "TEST WHEEL main=[%s][%s] alternate=[%s][%s] caption=[%s]\n",
                         originalLabel.c_str(), originalIcon.c_str(), alternate.c_str(),
                         tileText(tile, icon), tileText(wheel->tile, wheel->selectedTextTrait));
            std::fclose(out);
        }
        if (alternate.find(nameOf(forms[slot])) == std::string::npos ||
            alternate != tileText(wheel->tile, wheel->selectedTextTrait) ||
            !*tileText(tile, icon) || originalIcon == tileText(tile, icon))
            return fail("TEST FAIL alternate wheel tile or caption");
        log("TEST WHEEL release trigger", slot);
        phase = 3;
    } else if (phase == 3 && !pauseBank.root) {
        reinterpret_cast<void(__thiscall *)(PauseWheel *, int)>(0x701e00)(wheel, slot);
        if (originalLabel != tileText(tile, tileString) || originalIcon != tileText(tile, icon) ||
            originalLabel != tileText(wheel->tile, wheel->selectedTextTrait))
            return fail("TEST FAIL regular wheel did not return");
        reinterpret_cast<void(__thiscall *)(PauseWheel *, bool)>(0x701760)(wheel, false);
        // Start the assignment with the favorites wheel closed, as the player would.
        for (int i = 0; i < 8; ++i) {
            SlotItem native{};
            fn<Resolve>(0x6929)(pc, i, &native);
            originals[i] = native.form;
        }
        previousAlts = forms;
        log("TEST WHEEL restored regular icons and caption", slot);
        phase = 4;
    } else if (phase == 4) {
        selected = at<Ptr>(at<Ptr>(reinterpret_cast<void *>(0x11d9ea8)), 8);
        if (!supported(selected) || isKitItem(selected))
            return;
        log("TEST WHEEL assign with Hotkey", -1, at<unsigned>(selected, 12));
        phase = 5;
    } else if (phase == 5 && reinterpret_cast<bool(__thiscall *)(PauseWheel *)>(0x701740)(wheel)) {
        log("TEST WHEEL hotkey is open", slot);
        phase = 6;
    } else if (phase == 6 && pauseBank.root) {
        log("TEST WHEEL alternate is visible", slot);
        phase = 7;
    } else if (phase >= 5 && forms != previousAlts) {
        int changes = 0;
        for (int i = 0; i < 8; ++i) {
            SlotItem native{};
            fn<Resolve>(0x6929)(pc, i, &native);
            if (native.form != originals[i])
                return fail("TEST FAIL alternate changed primary");
            if (forms[i] != previousAlts[i]) {
                if (forms[i] != selected || !alternateAllowed(i))
                    return fail("TEST FAIL wrong alternate");
                ++changes;
                slot = i;
            }
        }
        if (changes != 1)
            return fail("TEST FAIL multiple assignments");
        log("TEST PASS native wheel display switch and controller assignment", slot, at<unsigned>(selected, 12));
        phase = -1;
    }
}
