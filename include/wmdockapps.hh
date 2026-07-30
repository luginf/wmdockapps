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
#include <optional>
#include <string>
#include <variant>
#include <vector>

#define WMD_PIMPL private: struct priv; std::unique_ptr<priv> p;
#define WMD_NON_COPYABLE(klass) public: klass(klass const&) = delete; klass& operator=(klass const&) = delete;
#define WMD_NON_MOVEABLE(klass) public: klass(klass&&) noexcept = delete; klass& operator=(klass&&) noexcept = delete;
#define WMD_DEFAULT_MOVEABLE(klass) public: klass(klass&&) noexcept = default; klass& operator=(klass&&) noexcept = default;

namespace wmd {

//
// aux classes/enums
//

using XPM = char**;

class Image;
class Font;

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

enum class ArgType { Boolean, Integer, Double, String };
struct CustomArg {
    char        short_opt;
    std::string long_opt;
    std::string help_text;
    ArgType     arg_type;
};
using CustomArgs = std::vector<CustomArg>;

struct CharSequence {
    char first_ch, last_ch;
    int x, y;
};

enum class FontImageType { LCD, Bitmap };

struct RGBColor { uint8_t r=255, g=0, b=254; };

struct Color {
    Color(Panel panel_=Panel::Normal, LCDColor lcd_color_=LCDColor::On);
    Color(LCDColor lcd_color_);
    Color(uint8_t r, uint8_t g, uint8_t b);
    Color(RGBColor const& color);
    ~Color();

    Color(Color const& other);
    Color& operator=(Color const& other);

    WMD_PIMPL
    friend class Image; friend class Frame; friend class ImageColor; friend class BitmapLCD; friend class ImageLCD;
};

enum class Align { Left, Center, Right };

struct TextConfig {
    TextConfig(Font const* font_=nullptr, Color const& color_={}, Align align_=Align::Left) :font(font_), color(color_), align(align_) {}
    TextConfig(Font const* font_, Align align_, Color const& color_={}) :font(font_), color(color_), align(align_) {}
    TextConfig(Color const& color_, Align align_=Align::Left) :font(nullptr), color(color_), align(align_) {}
    TextConfig(Align align_, Color const& color_={}) : font(nullptr), color(color_), align(align_) {}

    Font const*  font;
    Color const& color;
    Align        align;
};

enum class MouseButton { Left, Middle, Right, WheelUp, WheelDown };

struct Event {
    MouseButton button;
    int         pos_x, pos_y;
};

// Keyboard support: the app window requests input focus (and grabs it on
// click), so a dock app can receive key events once it has focus. Only
// printable ASCII plus a handful of control keys are surfaced, matching the
// kind of text entry a small dock app typically needs.
// note: the enumerator can't be called "None" -- X11/X.h #defines that to 0L
enum class SpecialKey { NoSpecial, Enter, Backspace, Escape, Tab, Delete };

struct KeyEvent {
    char       ch = 0;                        // printable ASCII character, or 0 if none
    SpecialKey special = SpecialKey::NoSpecial;
};

enum class Direction { Horizontal, Vertical, HorizontalInv };

struct GraphSegment {
    double start, end;
    Color  color;
};
using GraphLine = std::variant<GraphSegment, std::vector<GraphSegment>>;
using Graph = std::vector<GraphLine>;

using GraphFunction = GraphLine(size_t n, void const* data);

//
// main classes
//

class Frame {
public:
    ~Frame();

    WMD_NON_COPYABLE(Frame)
    WMD_DEFAULT_MOVEABLE(Frame)

    [[nodiscard]] explicit operator bool() const;  // return false if the application should quit

    void draw_point(Color const& color, int pos_x, int pos_y);
    void draw_line(Color const& color, int x1, int y1, int x2, int y2);
    void draw_rectangle(Color const& color, int x, int y, unsigned int w, unsigned int h, bool filled=false);

    [[nodiscard]] std::optional<Event> draw(std::string const& id, Image const* image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    [[nodiscard]] std::optional<Event> draw(std::string const& id, Image const* image, Color const& color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const* image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const* image, Color const& color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);

    [[gnu::format(printf, 5, 6)]] void text(TextConfig const& cfg, int pos_x, int pos_y, const char* fmt, ...);
    void text(TextConfig const& cfg, int pos_x, int pos_y, std::string const& txt) { text(cfg, pos_x, pos_y, "%s", txt.c_str()); }

    [[nodiscard]] std::optional<Event> panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
    void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

    [[nodiscard]] std::optional<Event> event_area(std::string const& id, int x, int y, int w, int h);

    // key events received since the last frame (usually 0 or 1, but a fast
    // typist against a slow poll interval can produce more than one)
    [[nodiscard]] std::vector<KeyEvent> const& keys() const;

    [[nodiscard]] std::optional<Event> button(std::string const& text, int x, int y, int w, int h, bool toggled=false, Font const* font=nullptr);

    void graph(int x, int y, int w, int h, Direction dir, GraphFunction graph_f, void const* data=nullptr);
    void graph(int x, int y, int w, int h, Direction dir, Graph const& graph);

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
    WMD_NON_MOVEABLE(WMDockApp)

    [[nodiscard]] Frame next_frame(std::chrono::milliseconds max_wait=std::chrono::milliseconds{50});

    [[nodiscard]] Image const* create_color_image(XPM xpm);
    [[nodiscard]] Image const* create_lcd_image(XPM xpm);
    [[nodiscard]] Image const* create_lcd_bitmap(XPM xpm);
    [[nodiscard]] Font const*  create_font(XPM image_xpm, size_t char_w, std::vector<CharSequence> const& char_seqs, FontImageType type);

    [[nodiscard]] Font const* font_large() const;
    [[nodiscard]] Font const* font_medium() const;
    [[nodiscard]] Font const* font_medium_wide() const;
    [[nodiscard]] Font const* font_small() const;
    [[nodiscard]] Font const* font_tiny() const;

    [[nodiscard]] bool                       option_b(std::string const& long_opt) const;
    [[nodiscard]] std::optional<int>         option_i(std::string const& long_opt) const;
    [[nodiscard]] std::optional<double>      option_d(std::string const& long_opt) const;
    [[nodiscard]] std::optional<std::string> option_s(std::string const& long_opt) const;

    void draw_panel_to_mask(int x, int y, int w, int h);
    void draw_image_to_mask(Image const* image, int pos_x=0, int pos_y=0, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw_rectangle_to_mask(int x, int y, int w, int h);

    // claims the X CLIPBOARD selection and offers `text` to whoever pastes
    void set_clipboard(std::string const& text);

    [[nodiscard]] static std::string version();

    friend class Frame;
    WMD_PIMPL
};

}

#endif //WMDOCKAPPS_HH
