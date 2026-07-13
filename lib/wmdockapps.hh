#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <cstdint>

#include <array>
#include <memory>
#include <optional>
#include <vector>

#define PIMPL private: struct priv; std::unique_ptr<priv> p;
#define NON_COPYABLE(klass) public: klass(klass const&) noexcept = delete; klass& operator=(klass const&) noexcept = delete;
#define DEFAULT_MOVEABLE(klass) public: klass(klass&&) noexcept = default; klass& operator=(klass&&) noexcept = default;

namespace wmd {

//
// Image
//

using XPM = char**;

struct Image {
    ~Image();

    NON_COPYABLE(Image)
    DEFAULT_MOVEABLE(Image)

    [[nodiscard]] unsigned int w() const;
    [[nodiscard]] unsigned int h() const;

    PIMPL
private:
    Image(class WMDockApp const* app, XPM xpm);
    friend class WMDockApp;
};

using Bitmap = std::array<Image, 4>;

//
// Font
//

struct Font {
private:
    Font(class WMDockApp* app, XPM bitmap_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_);
    Font(class WMDockApp* app, XPM bitmap_, uint8_t char_start_, size_t char_w_);

    Bitmap const& bitmap;
    Bitmap const& null_char;
    uint8_t       char_start;
    size_t        char_w, char_h;
    bool          has_null_char;

    friend class WMDockApp;
};

//
// main functions
//

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

class Frame {
public:
    explicit operator bool() const;

    void render();

    bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
    void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

    bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    bool draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);

    void text(Font const& font, LCDColor color, int pos_x, int pos_y, const char* fmt, ...);

private:
    Frame();

    friend class WMDockApp;
};

class WMDockApp {
public:
    WMDockApp(int argc, char* argv[], const char* instance_name, const char* class_name);
    ~WMDockApp();

    Image const& create_color_image(XPM xpm);
    Image const& create_themed_image(XPM xpm);
    Bitmap const& create_bitmap(XPM xpm);

    void set_transparency_mask(XPM xpm);
    void set_transparency_panel(int x, int y, int w, int h);

    [[nodiscard]] Frame next_frame();

    [[nodiscard]] Font const& font_large_digits() const;
    [[nodiscard]] Font const& font_medium() const;

PIMPL
    friend Image;
    friend Font;
    friend Frame;
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
