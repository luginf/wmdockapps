#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <cstdint>

#include <array>
#include <memory>
#include <optional>
#include <vector>

#define PIMPL private: struct priv; std::unique_ptr<priv> p;

namespace wmd {

//
// Image
//

using XPM = char**;

struct Image {
    ~Image();

    Image(Image&&) noexcept;
    Image& operator=(Image&&) noexcept;
    Image(Image const&) noexcept = delete;
    Image& operator=(Image const&) noexcept = delete;

    [[nodiscard]] unsigned int w() const { return w_; }
    [[nodiscard]] unsigned int h() const { return h_; }

    static Image  color_image(XPM xpm);
    static Image  themed_lcd_image(XPM xpm);
    static std::array<Image, 4> themed_bitmap(XPM xpm);

private:
    explicit Image(XPM xpm);

    unsigned int w_ = 0, h_ = 0;

    friend bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h);

    PIMPL
};

using Bitmap = std::array<Image, 4>;

//
// Font
//

struct Font {
    Font(XPM bitmap_, XPM null_char_, uint8_t char_start_, size_t char_w_);
    Font(XPM bitmap_, uint8_t char_start_, size_t char_w_) : Font(bitmap_, nullptr, char_start_, char_w_) {}

    Bitmap bitmap;
    std::unique_ptr<Bitmap> null_char;
    uint8_t char_start, char_end;
    size_t char_w, char_h;

    friend Image::~Image();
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

    Frame next_frame();

    Font const& font_large_digits() const;
    Font const& font_medium() const;

PIMPL
    friend Image;
    friend Font;
    friend Frame;
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
