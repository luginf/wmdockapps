#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <memory>
#include <vector>

namespace wmd {

void init(int argc, char* argv[], const char* instance_name, const char* class_name);
void finalize();

void set_background(char* xpm[]);

bool running();
void wait_events(size_t max_wait_ms=50);
void new_frame();
void render();

}

#if 0
//
// VIRTUAL COMPONENT
//

enum class WMDockButton { Left, Middle, Right, WheelUp, WheelDown };

class WMDockComponent {
public:
    virtual ~WMDockComponent() = default;

    virtual void init() {}
    virtual void draw() {}

    virtual void on_button_press(WMDockButton button) { (void) button; }
    virtual void on_button_release(WMDockButton button) { (void) button; }

protected:
    explicit WMDockComponent(class WMDockApp& app) : app_(app) {}

private:
    class WMDockApp& app_;
};

//
// COMPONENTS
//

class WMDockImage : public WMDockComponent {
public:
    WMDockImage(class WMDockApp& app, char** xpm) : WMDockComponent(app) {}
    void init() override;
};

//
// WMDockApp

struct WMDockOpts {
    const char*     display             = nullptr;
    unsigned int    size                = 64;
    std::string     instance_name       = "unnamed";
    std::string     class_name          = "WMDockApp";
    size_t          ms_between_frames   = 50;
};

class WMDockApp {
public:
    WMDockApp(int argc, char* argv[], WMDockOpts opts={});
    ~WMDockApp();

    void run();

    template<typename T, typename... Args>
    void add(Args&&... args) {
        components_.emplace_back(std::make_unique<T>(*this, std::forward<Args>(args)...));
    }

protected:
    WMDockOpts opts;

private:
    struct priv; std::unique_ptr<priv> p;       // private fields (pimpl)
    std::vector<std::unique_ptr<WMDockComponent>> components_;

    friend class WMDockComponent;
};
#endif

#endif //WMDOCKAPPS_WMDOCKAPP_HH
