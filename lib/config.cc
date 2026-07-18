#include "config.hh"

#include <cstring>
#include <getopt.h>

#include "tomlc17.h"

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
    toml_result_t r = toml_parse_file_ex(path.c_str());
    if (!r.ok) {
        // fprintf(stderr, "%s -- skipping file\n", r.errmsg);
        return;
    }

    // user options
    if (auto v = toml_seek(r.toptab, "wmdockapps.default_theme"); v.type == TOML_STRING)
        default_theme = v.u.s;

    // themes
    auto themes = toml_seek(r.toptab, "theme");
    if (themes.type == TOML_TABLE)
        Theme::load_themes_from_toml(themes, path, themes_);

    // done
    printf("config file loaded from %s\n", path.c_str());
    toml_free(r);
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

    selected_theme_.calculate_missing_colors();
}

}