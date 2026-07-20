/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_HH
#define WMDOCKAPPS_HH

#include <cstdint>
#include <cstddef>

#include <chrono>
#include <memory>
#include <string>
#include <variant>
#include <unordered_map>

#define WMD_PIMPL private: struct priv; std::unique_ptr<priv> p;
#define WMD_NON_COPYABLE(klass) public: klass(klass const&) = delete; klass& operator=(klass const&) = delete;
#define WMD_NON_MOVEABLE(klass) public: klass(klass&&) noexcept = delete; klass& operator=(klass&&) noexcept = delete;
#define WMD_DEFAULT_MOVEABLE(klass) public: klass(klass&&) noexcept = default; klass& operator=(klass&&) noexcept = default;

using namespace std::chrono_literals;

namespace wmd {

//
// aux classes/enums
//

using XPM = char**;

class Image;
class Font;

struct RGBColor { uint8_t r=255, g=0, b=254; };

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

enum class ArgType { Boolean, Integer, Double, String };
struct CustomArg {
    char        short_opt;
    std::string long_opt;
    std::string help_text;
    ArgType     arg_type;
};

struct CharSequence {
    char first_ch, last_ch;
    int x, y;
};

enum class FontImageType { LCD, Bitmap };

//
// main classes
//

class Frame {
public:
    ~Frame();

    WMD_NON_COPYABLE(Frame)
    WMD_DEFAULT_MOVEABLE(Frame)

    [[nodiscard]] explicit operator bool() const;  // return false if the application should quit

    [[nodiscard]] bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
    void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

    [[nodiscard]] bool draw(std::string const& id, Image const* image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    [[nodiscard]] bool draw(std::string const& id, Image const* image, Panel panel, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    [[nodiscard]] bool draw(std::string const& id, Image const* image, Panel panel, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const* image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const* image, Panel panel, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const* image, Panel panel, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);

    void text(Font const* font, int pos_x, int pos_y, std::string const& text);
    void text(Font const* font, int pos_x, int pos_y, const char* fmt, ...);
    void text(Font const* font, Panel panel, int pos_x, int pos_y, std::string const& text);
    void text(Font const* font, Panel panel, int pos_x, int pos_y, const char* fmt, ...);
    void text(Font const* font, Panel panel, LCDColor color, int pos_x, int pos_y, std::string const& text);
    void text(Font const* font, Panel panel, LCDColor color, int pos_x, int pos_y, const char* fmt, ...);

    void render();

private:
    explicit Frame(class WMDockApp* app, std::chrono::milliseconds max_wait_in_ms);
    friend class WMDockApp;
    WMD_PIMPL
};

class WMDockApp {
public:
    WMDockApp(int argc, char* argv[], std::vector<CustomArg> const& args, const char* instance_name, const char* description=nullptr);
    ~WMDockApp();

    WMD_NON_COPYABLE(WMDockApp)
    WMD_DEFAULT_MOVEABLE(WMDockApp)

    [[nodiscard]] Image const* create_color_image(XPM xpm);
    [[nodiscard]] Image const* create_lcd_image(XPM xpm);
    [[nodiscard]] Image const* create_lcd_bitmap(XPM xpm);
    [[nodiscard]] Font const*  create_font(XPM image_xpm, size_t char_w, std::vector<CharSequence> const& char_seqs, FontImageType type);

    void set_transparency_mask(XPM xpm);
    void set_transparency_panel(int x, int y, int w, int h);

    [[nodiscard]] Frame next_frame(std::chrono::milliseconds max_wait=50ms);

    [[nodiscard]] Font const* font_large() const;
    [[nodiscard]] Font const* font_medium() const;
    [[nodiscard]] Font const* font_medium_wide() const;
    [[nodiscard]] Font const* font_small() const;

    [[nodiscard]] bool                       option_b(std::string const& long_opt) const;
    [[nodiscard]] std::optional<int>         option_i(std::string const& long_opt) const;
    [[nodiscard]] std::optional<double>      option_d(std::string const& long_opt) const;
    [[nodiscard]] std::optional<std::string> option_s(std::string const& long_opt) const;

    [[nodiscard]] static std::string version();

    friend class Frame;
    WMD_PIMPL
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
