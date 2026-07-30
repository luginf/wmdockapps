/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "config.hh"

#include <cstring>

#include <getopt.h>

#include "tomlc17.h"

template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };

namespace wmd {

Config::Config(int argc, char** argv, std::vector<CustomArg> const& args, char const* name, char const* description)
{
    themes_.emplace(DEFAULT_THEME_NAME, Theme());

    std::optional<std::string> alternative_configpath;
    for (int i = 1; i < argc - 1; ++i)
        if ((strcmp(argv[i], "-C") == 0 || strcmp(argv[i], "--config") == 0) && argv[i+1][0] != '-')
            alternative_configpath = argv[i+1];
    read_config_files(alternative_configpath);

    auto print_help = [name, description, &args]() {
        printf("%s: ", name);
        if (description)
            printf("%s\n", description);
        else
            printf("a WindowMaker dock application.\n");
        printf("  -d,  --display <string>      display to use\n");
        printf("  -C,  --config <filename>     load this config file\n");
        printf("  -T,  --theme <name>          choose theme (as defined in wmdockapps.toml)\n");
        if (!args.empty()) {
            for (auto const& arg: args) {
                std::string long_opt = arg.long_opt;
                switch (arg.arg_type) {
                    case ArgType::Boolean: break;
                    case ArgType::Integer: long_opt += " <int>"; break;
                    case ArgType::Double:  long_opt += " <double>"; break;
                    case ArgType::String:  long_opt += " <string>"; break;
                }
                printf("  -%c,  --%-21s %s\n", arg.short_opt, long_opt.c_str(), arg.help_text.c_str());
            }
        }
        printf("  -h,  --help                  print this help\n");
    };

    std::string short_opts = "d:C:T:vh";
    std::vector<option> long_options = {
        {"display", required_argument, nullptr, 'd' },
        {"help",    no_argument,       nullptr, 'h' },
        {"config",  required_argument, nullptr, 'C' },
        {"theme",   required_argument, nullptr, 'T' },
    };
    for (auto const& arg: args) {
        short_opts += std::string(1, arg.short_opt) + (arg.arg_type != ArgType::Boolean ? ":" : "");
        long_options.push_back({ arg.long_opt.c_str(), arg.arg_type == ArgType::Boolean ? no_argument : required_argument, nullptr, arg.short_opt });
    }
    long_options.push_back({ nullptr, 0, nullptr, 0 });

    while (true) {
        int idx;
        int c = getopt_long(argc, argv, short_opts.c_str(), long_options.data(), &idx);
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
                if (!check_custom_option(args, c))
                    abort();
        }
    }

    reconcile_theme();
}

bool Config::check_custom_option(std::vector<CustomArg> const& args, int c)
{
    for (auto const& arg: args) {
        if (c == arg.short_opt) {
            switch (arg.arg_type) {
                case ArgType::Boolean:
                    custom_options_.emplace(arg.long_opt, true);
                    return true;
                case ArgType::Integer: {
                    int value;
                    auto [ptr, ec] = std::from_chars(optarg, optarg + strlen(optarg), value);
                    if (ec != std::errc{}) {
                        fprintf(stderr, "Invalid int value for option --%s.\n", arg.long_opt.c_str());
                        exit(EXIT_FAILURE);
                    }
                    custom_options_.emplace(arg.long_opt, value);
                    return true;
                }
                case ArgType::Double: {
                    double value;
                    auto [ptr, ec] = std::from_chars(optarg, optarg + strlen(optarg), value);
                    if (ec != std::errc{}) {
                        fprintf(stderr, "Invalid double value for option --%s.\n", arg.long_opt.c_str());
                        exit(EXIT_FAILURE);
                    }
                    custom_options_.emplace(arg.long_opt, value);
                    return true;
                }
                case ArgType::String:
                    custom_options_.emplace(arg.long_opt, std::string(optarg));
                    return true;
            }
        }
    }
    return false;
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