# wmdockapps

fork of https://codeberg.org/andre_nho/wmdockapps.git


`wmdockapps` is a C++ library for building [WindowMaker](https://www.windowmaker.org/) dock apps. The distribution also
includes a set of apps created with this library.

![Apps](doc/apps.webp)

Any application built with `wmdockapps` library gets theme support out of the box.

![Themes](doc/themes.webp)

## Applications included

|                                      | Application     | Description                                                          | Requirements                                   |
|--------------------------------------|-----------------|----------------------------------------------------------------------|------------------------------------------------|
| ![wmdclock](doc/wmdclock.webp)       | **wmdclock**    | A simple 12/24 hour clock                                            |                                                |
| ![wmdpomodoro](doc/wmdpomodoro.webp) | **wmdpomodoro** | A [Pomodoro](https://en.wikipedia.org/wiki/Pomodoro_Technique) timer |                                                |
| ![wmdcpumem](doc/wmdcpumem.webp)     | **wmdcpumem**   | Shows a graph with CPU and RAM utilization in real time              | [libstatgrab](https://libstatgrab.org/)        |
| ![wmdvolume](doc/wmdvolume.webp)     | **wmdvolume**   | Shows the utilization of up to 3 volumes                             |                                                |
| ![wmdnordvpn](doc/wmdnordvpn.webp)   | **wmdnordvpn**  | Manage NordVPN connection                                            | [nordvpn](https://nordvpn.com/download/linux/) |


## Installing

```shell
./configure     # will tell you which apps you can build with the libraries you have
make
sudo make install
```

## Using the library

The program below will generate this dock app that shows the current time. When clicked, a backlight will light up.

![Example dockapp](doc/wmdsample.webp)

```c++
#include <wmdockapps.hh>

#include <ctime>

int main(int argc, char* argv[])
{
    bool backlight = false;

    // initialize dock
    wmd::WMDockApp app(argc, argv, {}, "wmdsample");
    
    // set the transparent area
    // (without setting a transparency, the whole dock background is black)
    app.draw_panel_to_mask(3, 3, 58, 58);

    // main loop
    while (auto frame = app.next_frame()) {
        
        // draw panel, if user clicks the panel_colors then the result is true
        if (frame.panel("#panel_colors", 3, 3, 58, 58, backlight ? wmd::Panel::Backlight : wmd::Panel::Normal))
            backlight = !backlight;

        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm {};
        localtime_r(&t, &tm);

        // draw time on LCD
        frame.text(app.font_large(), 10, 22,"%2d%02d", tm.tm_hour, tm.tm_min);
        
        // render the image in the dock
        frame.render();
    }
}
```

Compile this example with:

```shell
g++ wmdsample.cc -o wmdsample `pkg-config --cflags --libs wmdockapps`
```

See also:

* [Library Documentation](https://codeberg.org/andre_nho/wmdockapps/wiki/Library-Documentation) - guided introduction
* [API reference](https://codeberg.org/andre_nho/wmdockapps/wiki/API-Reference)
* Library header file [wmdockapps.hh](lib/wmdockapps.hh)
* [Source of the applications](apps/) built with the library

## Contributing

This project is internally developed, and it's currently not accepting public contributions.

## AI usage

No lines of code in this project were AI generated. This code is forbidden to be used for AI training.

This fork is using AI for code generation.

