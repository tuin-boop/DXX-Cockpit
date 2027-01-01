struct command_guide_items
{
    std::array<newmenu_item, 16> menu_items{{
        newmenu_item::nm_item_text{"COMMANDS     /     Tab to return"},
        newmenu_item::nm_item_text{""},
        newmenu_item::nm_item_text{"god          Toggle invulnerability"},
        newmenu_item::nm_item_text{"weapons      All guns, quad lasers and ammo"},
        newmenu_item::nm_item_text{"ammo         Refill Vulcan and missiles"},
        newmenu_item::nm_item_text{"energy       Restore energy"},
        newmenu_item::nm_item_text{"shields      Restore shields"},
        newmenu_item::nm_item_text{"keys         Get all three keys"},
        newmenu_item::nm_item_text{"life         Add one life"},
        newmenu_item::nm_item_text{"cloak        Toggle timed invisibility"},
        newmenu_item::nm_item_text{"rapidfire    Toggle rapid fire"},
        newmenu_item::nm_item_text{"noclip       Toggle flight through walls"},
        newmenu_item::nm_item_text{"turbo        Toggle turbo speed"},
        newmenu_item::nm_item_text{"ceasefire    Toggle robot firing"},
        newmenu_item::nm_item_text{"status       Show toggles (1 is on)"},
        newmenu_item::nm_item_text{"help         Show this list"}
    }};
};

struct command_guide : command_guide_items, passive_newmenu
{
    explicit command_guide(grs_canvas &src) :
        passive_newmenu(menu_title{nullptr}, menu_subtitle{nullptr}, menu_filename{nullptr},
            tiny_mode_flag::tiny, tab_processing_flag::ignore, adjusted_citem::create(menu_items, 0), src)
    {
    }
    window_event_result event_handler(const d_event &event) override
    {
        if (event.type == event_type::key_command && event_key_get(event) == KEY_TAB)
            return window_event_result::close;
        return newmenu::event_handler(event);
    }
};

struct pilot_console_items
{
    std::array<char, 22> command{};
    std::array<char, 64> reply{"Ready. Try god or weapons."};
    std::array<newmenu_item, 7> menu_items{{
        newmenu_item::nm_item_text{"PILOT CONSOLE     /     Single player"},
        newmenu_item::nm_item_text{"Tab  Commands     Enter  Run     Esc  Close"},
        newmenu_item::nm_item_text{"Using a cheat resets your score."},
        newmenu_item::nm_item_text{""},
        newmenu_item::nm_item_text{reply.data()},
        newmenu_item::nm_item_text{"Command"},
        newmenu_item::nm_item_input(command)
    }};
};

struct pilot_console : pilot_console_items, passive_newmenu
{
    explicit pilot_console(grs_canvas &src) :
        passive_newmenu(menu_title{nullptr}, menu_subtitle{nullptr}, menu_filename{nullptr},
            tiny_mode_flag::tiny, tab_processing_flag::ignore, adjusted_citem::create(menu_items, 6), src)
    {
    }

    void execute()
    {
        if (+(Game_mode & GM_MULTI) || Player_dead_state != player_dead_state::no)
            return;
        auto &vmobjptr = LevelUniqueObjectState.Objects.vmptr;
        auto &ship = get_local_plrobj();
        auto &info = ship.ctype.player_info;
        auto &flags = info.powerup_flags;
        auto *cmd = command.data();
        while (*cmd == ' ') ++cmd;
        for (auto n = strlen(cmd); n && cmd[n-1] == ' '; --n)
            cmd[n-1] = 0;
        auto is = [cmd](const char *name){return !d_stricmp(cmd, name);};
        auto say = [this](const char *msg){snprintf(reply.data(), reply.size(), "%s", msg);};
        auto toggle = [this](const char *name, auto &value){
            value = !value;
            snprintf(reply.data(), reply.size(), "%s %s", name, value ? "ON" : "OFF");
        };
        if (!*cmd) return;
        if (is("help"))
        {
            (void)window_create<command_guide>(grd_curscreen->sc_canvas);
            return;
        }
        if (is("status"))
        {
            snprintf(reply.data(), reply.size(), "God %d  Rapid %d  Ghost %d  Turbo %d  Truce %d",
                int(cheats.console_god), cheats.rapidfire, cheats.ghostphysics, cheats.turbo, cheats.robotfiringsuspended);
            return;
        }
        if (is("god") || is("godmode") || is("god mode"))
        {
            toggle("God mode", cheats.console_god);
            info.FakingInvul = 0;
            info.invulnerable_time = GameTime64;
            if (cheats.console_god)
                flags |= player_flag::invulnerable;
            else
                flags &= ~player_flag::invulnerable;
        }
        else if (is("weapons") || is("guns") || is("allweapons"))
        {
            if(d2pack::ready)d2pack::gear.grant();
            info.primary_weapon_flags = HAS_LASER_FLAG | HAS_VULCAN_FLAG | HAS_SPREADFIRE_FLAG | HAS_PLASMA_FLAG | HAS_FUSION_FLAG;
            info.vulcan_ammo = VULCAN_AMMO_MAX;
            info.secondary_ammo = Secondary_ammo_max;
            wire::ammo=wire::capacity;
            if (Newdemo_state == ND_STATE_RECORDING)
                newdemo_record_laser_level(info.laser_level, MAX_LASER_LEVEL);
            info.energy = MAX_ENERGY;
            info.laser_level = MAX_LASER_LEVEL;
            flags |= player_flag::quad_lasers;
            update_laser_weapon_info();
            say("All weapons, quad lasers, ammo and energy.");
        }
        else if (is("ammo"))
        {
            info.vulcan_ammo = VULCAN_AMMO_MAX;
            info.secondary_ammo = Secondary_ammo_max;
            wire::ammo=wire::capacity;
            if(d2pack::ready)d2pack::gear.ammo={20,0,10,10,5};
            say("Ammo and missiles full.");
        }
        else if (is("energy")) {info.energy = MAX_ENERGY; say("Energy full.");}
        else if (is("shields")) {ship.shields = MAX_SHIELDS; say("Shields full.");}
        else if (is("keys"))
        {
            flags |= player_flag::blue_key | player_flag::gold_key | player_flag::red_key;
            say("Blue, gold and red keys acquired.");
        }
        else if (is("life"))
        {
            auto &lives = get_local_player().lives;
            if (lives >= 50) return say("Life limit reached.");
            ++lives;
            say("Extra life granted.");
        }
        else if (is("cloak"))
        {
            flags ^= player_flag::cloaked;
            if (+(flags & player_flag::cloaked))
            {
                info.cloak_time = {GameTime64};
                ai_do_cloak_stuff();
                say("Cloak ON (timed)");
            }
            else say("Cloak OFF");
        }
        else if (is("rapidfire")) toggle("Rapid fire", cheats.rapidfire);
        else if (is("noclip")) toggle("Fly through walls", cheats.ghostphysics);
        else if (is("turbo")) toggle("Turbo", cheats.turbo);
        else if (is("ceasefire")) toggle("Robot ceasefire", cheats.robotfiringsuspended);
        else return say("Unknown command. Press Tab for help.");
        cheats.enabled = 1;
        info.mission.score = 0;
    }

    window_event_result event_handler(const d_event &event) override
    {
        if (event.type == event_type::key_command && event_key_get(event) == KEY_LAPOSTRO)
        {
            (void)key_ascii();
            return window_event_result::close;
        }
        if (event.type == event_type::key_command && event_key_get(event) == KEY_TAB)
        {
            (void)window_create<command_guide>(grd_curscreen->sc_canvas);
            return window_event_result::handled;
        }
        if (event.type == event_type::newmenu_selected)
        {
            execute();
            command.fill(0);
            menu_items.back().value = -1;
            return window_event_result::handled;
        }
        return newmenu::event_handler(event);
    }
};
