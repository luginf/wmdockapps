#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <cstdint>

#include <array>
#include <memory>
#include <optional>
#include <vector>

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

    struct priv; std::unique_ptr<priv> p;
    unsigned int w_ = 0, h_ = 0;

    friend bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h);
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

namespace font {
    Font const& large_digits();
    Font const& medium();
}

//
// main functions
//

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

void init(int argc, char* argv[], const char* instance_name, const char* class_name);
void finalize();

void transparency_mask(XPM xpm);
void transparency_panel(int x, int y, int w, int h);

bool running();
void do_events(size_t max_wait_ms= 50);
void new_frame();
void render();

bool        draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
inline void draw(Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0) { draw("", image, pos_x, pos_y, src_x, src_y, w, h); }

bool        draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
inline void draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0) { draw("", bitmap, color, pos_x, pos_y, src_x, src_y, w, h); }

void text(Font const& font, LCDColor color, int pos_x, int pos_y, const char* fmt, ...);

bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
