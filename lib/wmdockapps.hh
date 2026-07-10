#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <memory>

struct WMDockOpts {
    const char*     display             = nullptr;
    unsigned int    size                = 64;
    std::string     instance_name       = "unnamed";
    std::string     class_name          = "WMDockApp";
    size_t          ms_between_frames   = 50;
};

enum class WMDockButton { Left, Middle, Right, WheelUp, WheelDown };

class WMDockComponent {
public:
    virtual void draw() {}

    virtual void on_button_press(WMDockButton button) { (void) button; }
    virtual void on_button_release(WMDockButton button) { (void) button; }

    virtual char** xpm_background() const { return nullptr; }

    void init();

protected:
    explicit WMDockComponent(class WMDockApp& app);

private:
    struct priv; std::unique_ptr<priv> p;       // private fields (pimpl)
    class WMDockApp& app_;
};

class WMDockApp : public WMDockComponent {
public:
    WMDockApp(int argc, char* argv[], WMDockOpts opts={});
    ~WMDockApp();

    void run();

protected:
    WMDockOpts opts;

private:
    struct priv; std::unique_ptr<priv> p;       // private fields (pimpl)

    friend class WMDockComponent;
};

#endif //WMDOCKAPPS_WMDOCKAPP_HH
