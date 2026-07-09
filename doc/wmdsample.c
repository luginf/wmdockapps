#include "wmdockapps.h"

#include <stdlib.h>

static void draw(void)
{
    wd_draw_line(10, 10, 40, 40, (WDColor) { 0, 0, 0 });
    wd_flush();
}

int main(int argc, char* argv[])
{
    WDConfig config = {
        .name = "wmdsample",
        .size = 64,
        .inset = 4,
    };

    char err_buf[256];
    if (!wd_init(argc, argv, &config, err_buf, sizeof err_buf)) {
        fprintf(stderr, "Error: %s\n", err_buf);
        exit(EXIT_FAILURE);
    }

    draw();
    while (wd_sleep(1000)) {
        WDEvent e;
        while (wd_poll_event(&e)) {
            switch (e.type) {
                case WDE_EXPOSE:
                    draw();
                    break;
            }
        }
    }

    wd_finalize();
}
