#include "config.hh"

#include <cstring>
#include <getopt.h>

namespace wmd {

Config::Config(int argc, char** argv, char const* name, char const* description)
{
    themes_.emplace(DEFAULT_THEME_NAME, Theme());

    std::optional<std::string> alternative_configpath;
    for (int i = 1; i < argc - 1; ++i)
        if ((strcmp(argv[i], "-C") == 0 || strcmp(argv[i], "--config") == 0) && argv[i+1][0] != '-')
            alternative_configpath = argv[i+1];
    read_config_files(alternative_configpath);

    auto print_help = [name, description]() {
        printf("%s: ", name);
        if (description)
            printf("%s\n", description);
        else
            printf("a WindowMaker dock application.\n");
        printf("  -d,  --display <string>      display to use\n");
        printf("  -C,  --config <filename>     load this config file\n");
        printf("  -T,  --theme <name>          choose theme (as defined in config file)\n");
        printf("  -h,  --help                  print this help\n");
    };

    while (true) {
        static struct option long_options[] = {
            {"display", required_argument, nullptr,  0 },
            {"help",    no_argument,       nullptr,  0 },
            {"config",  required_argument, nullptr,  0 },
            {"theme",   required_argument, nullptr,  0 },
            {nullptr,   0,                 nullptr,  0 }
        };

        int idx;
        int c = getopt_long(argc, argv, "d:C:T:vh", long_options, &idx);
        if (c == -1)
            break;

        switch (c) {
            case 'h':
                print_help();
                exit(EXIT_SUCCESS);
            case 'd':
                this->display = optarg;
                break;
            case 'C':
                alternative_configpath = optarg;
                break;
            case 'T':
                this->default_theme = optarg;
                break;
            case '?':
                print_help();
                exit(EXIT_FAILURE);
            default:
                abort();
        }
    }

    reconcile_theme();
}

void Config::read_config_files(std::optional<std::string> alternate_path)
{
    read_config_file(CONFIGDIR "/wmdockapps.toml");
    if (!alternate_path) {
        const char* home_config_dir = getenv("XDG_CONFIG_HOME");
        const char* home = getenv("HOME");
        read_config_file((home_config_dir ? home_config_dir : std::string(home) + "/.config") + "/wmdockapps.toml");
    } else {
        read_config_file(*alternate_path);
    }
}

void Config::read_config_file(std::string const& path)
{
    /*
    toml_result_t r = toml_parse_file_ex(path.c_str());
    if (!r.ok) {
        // fprintf(stderr, "%s -- skipping file\n", r.errmsg);
        return;
    }

    //
    // user options
    //

    if (auto v = toml_seek(r.toptab, "wmdockapps.default_theme"); v.type == TOML_STRING)
        default_theme = v.u.s;

    //
    // themes
    //

    auto field_incorrect_value = [path](const char* theme_name, const char* field_name) {
        fprintf(stderr, "Field 'theme.%s.%s' is incorrectly formatted in file '%s' -- skipping it.\n", theme_name, field_name, path.c_str());
    };

    auto set_color = [field_incorrect_value](RGBColor& color, toml_datum_t const& t, std::string const& theme_name, const char* field_name) {
        auto node = toml_seek(t, field_name);
        if (node.type == TOML_UNKNOWN)
            return;
        if (node.type != TOML_STRING || strlen(node.u.s) != 7 || node.u.s[0] != '#')
            field_incorrect_value(theme_name.c_str(), field_name);
        std::string str = node.u.s;
        for (size_t i = 1; i <= 6; ++i)
            if (!isalnum(str[i]))
                field_incorrect_value(theme_name.c_str(), field_name);
        color = {
            .r = (uint8_t) stoul(str.substr(1, 2), nullptr, 16),
            .g = (uint8_t) stoul(str.substr(3, 2), nullptr, 16),
            .b = (uint8_t) stoul(str.substr(5, 2), nullptr, 16),
        };
    };

    auto set_panel = [set_color](PanelColors& panel, toml_datum_t const& tt, std::string const& theme_name, const char* panel_type) {
        auto node = toml_seek(tt, panel_type);
        if (node.type != TOML_TABLE)
            return;
        set_color(panel.bevel_dark_1, node, theme_name, "bevel_dark_1");
        set_color(panel.bevel_dark_2, node, theme_name, "bevel_dark_2");
        set_color(panel.bevel_dark_3, node, theme_name, "bevel_dark_3");
        set_color(panel.bevel_dark_4, node, theme_name, "bevel_dark_4");
        set_color(panel.bevel_light, node, theme_name, "bevel_light");
        set_color(panel.bg, node, theme_name, "bg");
    };

    auto themes = toml_seek(r.toptab, "theme");
    for (int i = 0; i < themes.u.tab.size; ++i) {
        std::string theme_name = themes.u.tab.key[i];
        auto t = themes.u.tab.value[i];
        Theme theme;

        if (t.type == TOML_TABLE) {
            set_color(theme.lcd_off,    t, default_theme, "lcd_off");
            set_color(theme.lcd_dim,    t, default_theme, "lcd_dim");
            set_color(theme.lcd_on,     t, default_theme, "lcd_on");
            set_color(theme.lcd_bright, t, default_theme, "lcd_bright");
            if (auto tt = toml_seek(t, "panel"); tt.type == TOML_TABLE) {
                set_panel(theme.panel_normal,    tt, default_theme, "normal");
                set_panel(theme.panel_backlight, tt, default_theme, "backlight");
                set_panel(theme.panel_warning,   tt, default_theme, "warning");
                set_panel(theme.panel_error,     tt, default_theme, "error");
            }
        }

        themes_.emplace(theme_name, std::move(theme));
    }

    printf("config file loaded from %s\n", path.c_str());

    toml_free(r);
     */
}

void Config::reconcile_theme()
{
again:
    auto it = themes_.find(default_theme);
    if (it == themes_.end()) {
        fprintf(stderr, "theme '%s' not found in config files\n", default_theme.c_str());
        default_theme = DEFAULT_THEME_NAME;
        goto again;
    }

    selected_theme_ = it->second;
    themes_.clear();  // not needed anymore, remove from memory
}

}