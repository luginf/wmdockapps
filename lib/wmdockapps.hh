#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <array>
#include <memory>
#include <vector>

namespace wmd {

//
// Image
//

struct Image {
    ~Image();

    Image(Image&&) noexcept = default;
    Image& operator=(Image&&) noexcept = default;
    Image(Image const&) noexcept = delete;
    Image& operator=(Image const&) noexcept = delete;

    [[nodiscard]] unsigned int w() const { return w_; }
    [[nodiscard]] unsigned int h() const { return h_; }

    static Image  color_image(char* xpm[]);
    static Image  themed_lcd_image(char* xpm[]);
    static std::array<Image, 4> themed_bitmap(char* xpm[]);

private:
    explicit Image(char* xpm[]);

    struct priv; std::unique_ptr<priv> p;
    unsigned int w_ = 0, h_ = 0;

    friend bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int w, int h);
};

using Bitmap = std::array<Image, 4>;

//
// Font
//

/*
struct Font {
    Font(Image image_, uint8_t char_start_, uint8_t char_end_, int char_w_, int char_h_, int chars_per_line_)
        : image(std::move(image_)),
          char_start(char_start_), char_end(char_end_),
          char_w(char_w_), char_h(char_h_),
          chars_per_line(chars_per_line_) {}

    Image image;
    uint8_t char_start, char_end;
    int char_w, char_h;
    int chars_per_line;
};
*/

//
// main functions
//

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

void init(int argc, char* argv[], const char* instance_name, const char* class_name);
void finalize();

void transparency_mask(char* xpm[]);
void transparency_panel(int x, int y, int w, int h);

bool running();
void do_events(size_t max_wait_ms= 50);
void new_frame();
void render();

bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int w=0, int h=0);
inline void draw(Image const& image, int pos_x, int pos_y, int w=0, int h=0) { draw("", image, pos_x, pos_y, w, h); }

bool draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int w=0, int h=0);
inline void draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int w=0, int h=0) { draw("", bitmap, color, pos_x, pos_y, w, h); }

bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
