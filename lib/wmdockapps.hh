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

class WMDockApp {
public:
    WMDockApp(int argc, char* argv[], WMDockOpts opts={});
    ~WMDockApp();

    WMDockApp& set_xpm_background(char* xpm[]);

    void run();

protected:
    WMDockOpts opts;

private:
    struct priv; std::unique_ptr<priv> p;       // private fields (pimpl)
};

#endif //WMDOCKAPPS_WMDOCKAPP_HH
