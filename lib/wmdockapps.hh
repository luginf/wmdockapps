#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <cstdint>

#include <memory>
#include <string>
#include <vector>

#define PIMPL private: struct priv; std::unique_ptr<priv> p;
#define NON_COPYABLE(klass) public: klass(klass const&) = delete; klass& operator=(klass const&) = delete;
#define DEFAULT_MOVEABLE(klass) public: klass(klass&&) noexcept = default; klass& operator=(klass&&) noexcept = default;

namespace wmd {

using XPM = char**;

struct Image;
struct Bitmap;
struct Font;

//
// main functions
//

enum class Panel { Normal, Backlight, Warning, Error };
enum class LCDColor { Off, Dim, On, Bright };

class Frame {
public:
    ~Frame();

    NON_COPYABLE(Frame)
    DEFAULT_MOVEABLE(Frame)

    explicit operator bool() const;  // return false if the application should quit

    void render();

    bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
    void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

    bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    bool draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Image const& image, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);
    void draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x=0, int src_y=0, int w=0, int h=0);

    void text(Font const& font, LCDColor color, int pos_x, int pos_y, std::string const& text);

private:
    explicit Frame(class WMDockApp* app, size_t max_wait_in_ms);
    friend class WMDockApp;

    PIMPL
};

class WMDockApp {
public:
    WMDockApp(int argc, char* argv[], const char* instance_name, const char* class_name);
    ~WMDockApp();

    NON_COPYABLE(WMDockApp)
    DEFAULT_MOVEABLE(WMDockApp)

    struct Image const&  create_color_image(XPM xpm);
    struct Image const&  create_themed_image(XPM xpm);
    struct Bitmap const& create_bitmap(XPM xpm);
    struct Font const&   create_font(XPM bitmap_xpm, XPM null_char_xpm, uint8_t char_start, size_t char_w);
    struct Font const&   create_font(XPM bitmap_xpm, uint8_t char_start, size_t char_w);

    void set_transparency_mask(XPM xpm);
    void set_transparency_panel(int x, int y, int w, int h);

    [[nodiscard]] Frame next_frame(size_t max_wait_in_ms=50);

    [[nodiscard]] Font const& font_large_digits() const;
    [[nodiscard]] Font const& font_medium() const;

    friend class  Frame;
    friend struct Image;

    PIMPL
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
