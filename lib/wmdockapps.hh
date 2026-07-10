#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <memory>
#include <vector>

namespace wmd {

struct Image {
    explicit Image(char* xpm[]);
    ~Image();

private:
    struct priv; std::unique_ptr<priv> p;

    friend void clip_mask(Image const& image);
    friend void draw(Image const& image, int pos_x, int pos_y);
};

void init(int argc, char* argv[], const char* instance_name, const char* class_name);
void finalize();

void clip_mask(Image const& image);

bool running();
void wait_events(size_t max_wait_ms=50);
void new_frame();
void render();

void draw(Image const& image, int pos_x, int pos_y);

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
