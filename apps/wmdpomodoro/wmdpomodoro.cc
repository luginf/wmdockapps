#include <wmdockapps.hh>

#include <ctime>
#include <unordered_map>

#define AUDIO

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "tomato.xpm"
#include "ding.hh"
#pragma GCC diagnostic pop

#ifdef AUDIO
#define MA_NO_ENCODING
#define MA_NO_WAV
#define MA_NO_FLAC
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

static ma_engine ma;
#endif

enum class State {
    NotStarted, Work, Rest, LongRest,
};

struct Pomodoro {
    State    state = State::NotStarted;
    int      count = 0;
    timespec end_time;
};

static std::unordered_map<State, int> times = {
    { State::NotStarted,  0 },
    { State::Work,       25 },
    { State::Rest,        5 },
    { State::LongRest,   20 },
};

struct timespec calculate_end_time(State state)
{
    timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += times.at(state) * 60;
    return ts;
}

static Pomodoro pomodoro {};
static bool audio_ok;

void next_state()
{
    switch (pomodoro.state) {
        case State::NotStarted:
            pomodoro = { State::Work, 0, calculate_end_time(State::Work) };
            break;
        case State::Work:
            if (pomodoro.count == 2)
                pomodoro = { State::LongRest, 0, calculate_end_time(State::LongRest) };
            else
                pomodoro = { State::Rest, pomodoro.count, calculate_end_time(State::Rest) };
            break;
        case State::Rest:
            pomodoro = { State::Work, pomodoro.count + 1, calculate_end_time(State::Work) };
            break;
        case State::LongRest:
            pomodoro = { State::Work, 0, calculate_end_time(State::Work) };
            break;
    }
}

int main(int argc, char* argv[])
{
#ifdef AUDIO
    audio_ok = ma_engine_init(nullptr, &ma) == MA_SUCCESS;
    if (audio_ok) {
        if (ma_resource_manager_register_encoded_data(ma_engine_get_resource_manager(&ma), "ding", ding_mp3, ding_mp3_len) != MA_SUCCESS)
            audio_ok = false;
    }
#endif

    // initialize dock
    std::vector<wmd::CustomArg> args = {
        { 'w', "work",       "Number of minutes for each work session (default: 25 minutes)", wmd::ArgType::Integer },
        { 'r', "rest",       "Number of minutes for each rest (default: 5 minutes)", wmd::ArgType::Integer },
        { 'l', "long-rest",  "Number of minutes for each long pause (default: 20 minutes)", wmd::ArgType::Integer },
        { 'a', "automatic",  "Moves forward to the next phase automatically, without waiting for a click", wmd::ArgType::Boolean },
        { 's', "silent",     "Don't play a beep at the end of each phase", wmd::ArgType::Boolean },
    };
    wmd::WMDockApp app(argc, argv, args, "wmdpomodoro", "The Pomodoro Technique break work into intervals, typically 25 minutes in length, separated by short breaks.");

    if (auto i = app.option_i("work"); i) times.at(State::Work) = *i;
    if (auto i = app.option_i("rest"); i) times.at(State::Rest) = *i;
    if (auto i = app.option_i("long-rest"); i) times.at(State::LongRest) = *i;
    bool automatic = app.option_b("automatic");
    bool silent = app.option_b("silent");
    bool reset = false;
    bool sound_played = false;

    auto tomato = app.create_color_image(xpm_tomato);

    app.draw_image_to_mask(tomato, 42, 46);
    app.draw_panel_to_mask(3, 3, 58, 39);
    app.draw_rectangle_to_mask(6, 49, 28, 11);

    while (wmd::Frame frame = app.next_frame()) {

        frame.draw(tomato, 42, 46);

        if (reset) {
            if (frame.panel("#start", 3, 3, 58, 39, wmd::Panel::Error)) {
                pomodoro = { State::NotStarted, 0, {} };
                reset = false;
            }

            frame.text({ wmd::Panel::Error, wmd::Align::Center }, 33, 13, "CLICK TO");
            frame.text({ wmd::Panel::Error, wmd::Align::Center }, 33, 23, "RESET");

            if (frame.button("Cancel", 6, 49, 28, 11))
                reset = false;

        } else {

            if (frame.button("RESET", 6, 49, 28, 11) && pomodoro.state != State::NotStarted)
                reset = true;

            if (pomodoro.state == State::NotStarted) {
                if (frame.panel("#start", 3, 3, 58, 39, wmd::Panel::Normal))
                    next_state();
                frame.text({ wmd::Align::Center }, 33, 13, "CLICK TO");
                frame.text({ wmd::Align::Center }, 33, 23, "START");

            } else {
                timespec ts{};
                clock_gettime(CLOCK_REALTIME, &ts);
                int diff = pomodoro.end_time.tv_sec - ts.tv_sec;
                if (diff > 0) {
                    wmd::Panel panel = pomodoro.state == State::Work ? wmd::Panel::Normal : wmd::Panel::Backlight;
                    if (auto e = frame.panel("#panel", 3, 3, 58, 39, panel); e && e->button == wmd::MouseButton::Right) {
                        next_state();
                        ma_engine_play_sound(&ma, "ding", nullptr);
                    }
                    frame.text({ app.font_large(), panel }, 7, 8, "%02d", (diff / 60));
                    frame.text({ app.font_large(), panel }, 35, 8, "%02d", (diff % 60));
                    frame.draw_rectangle({}, 31, 14, 2, 3, true);
                    frame.draw_rectangle({}, 31, 20, 2, 3, true);
                    switch (pomodoro.state) {
                        case State::NotStarted: abort();
                        case State::Work:       frame.text({ panel, wmd::Align::Center }, 33, 31, "WORK %d", pomodoro.count + 1); break;
                        case State::Rest:       frame.text({ panel, wmd::Align::Center }, 33, 31, "REST %d", pomodoro.count + 1); break;
                        case State::LongRest:   frame.text({ panel, wmd::Align::Center }, 33, 31, "LONG REST"); break;
                    }

                    sound_played = false;

                } else {
#ifdef AUDIO
                    if (diff == 0 && !silent && audio_ok && !sound_played) {
                        ma_engine_play_sound(&ma, "ding", nullptr);
                        sound_played = true;
                    }
#endif

                    if (automatic) {
                        next_state();
                    } else {
                        wmd::Panel panel = wmd::Panel::Warning;
                        if (frame.panel("#start", 3, 3, 58, 39, panel))
                            next_state();
                        frame.text({ panel, wmd::Align::Center }, 33, 13, "READY TO");
                        switch (pomodoro.state) {
                            case State::NotStarted: abort();
                            case State::Work:       frame.text({ panel, wmd::Align::Center }, 33, 23, "REST"); break;
                            case State::Rest:
                            case State::LongRest:   frame.text({ panel, wmd::Align::Center }, 33, 23, "WORK"); break;
                        }
                    }
                }

            }
        }

        // render the image in the dock
        frame.render();
    }

#ifdef AUDIO
    if (audio_ok)
        ma_engine_uninit(&ma);
#endif
}