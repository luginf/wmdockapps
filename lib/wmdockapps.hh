#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <memory>
#include <vector>

namespace wmd {

//
// Image
//

struct Image {
    explicit Image(char* xpm[]);
    ~Image();

    [[nodiscard]] unsigned int w() const { return w_; }
    [[nodiscard]] unsigned int h() const { return h_; }

private:
    struct priv; std::unique_ptr<priv> p;
    unsigned int w_ = 0, h_ = 0;

    friend bool draw(std::string const& id, Image const& image, int pos_x, int pos_y);
};

//
// main functions
//

void init(int argc, char* argv[], const char* instance_name, const char* class_name);
void finalize();

void transparency_mask(char* xpm[]);
void transparency_panel(int x, int y, int w, int h);

bool running();
void do_events(size_t max_wait_ms= 50);
void new_frame();
void render();

void draw(Image const& image, int pos_x, int pos_y);
bool draw(std::string const& id, Image const& image, int pos_x, int pos_y);

enum class Panel { Normal, Backlight, Warning, Error };
bool panel(std::string const& id, int x, int y, int w, int h, Panel type=Panel::Normal);
void panel(int x, int y, int w, int h, Panel type=Panel::Normal);

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
