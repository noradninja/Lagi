#pragma once

namespace lagi::platform {
struct ClockControl {
    const char* name;
    int target;
    int (*read)();
    int (*write)(int);
};

class ClockSession {
    struct State {
        int before = 0;
        int granted = 0;
        bool changed = false;
    };
    State state[4]{};
    bool active = false;

public:
    // Order is ARM, GPU, bus, GPU crossbar. Capture the whole profile
    // before issuing any requests, including when a plugin is installed.
    template<class Log>
    void start(const ClockControl (&controls)[4], Log log) {
        if (active) return;
        active = true;
        for (int i = 0; i < 4; ++i)
            state[i] = {controls[i].read(), 0, false};
        for (int i = 0; i < 4; ++i) {
            auto& s = state[i];
            const auto& c = controls[i];
            if (s.before <= 0 || s.before >= c.target) {
                log("[Clocks] %s before=%d target=%d skipped\n", c.name, s.before, c.target);
                continue;
            }
            auto request = [&](int mhz) {
                int result = c.write(mhz);
                s.granted = c.read();
                log("[Clocks] %s before=%d request=%d result=%d readback=%d\n",
                    c.name, s.before, mhz, result, s.granted);
                if (s.granted <= 0 || s.granted < s.before) {
                    // Never retain an unverified change or a downgrade.
                    int rollback = c.write(s.before);
                    s.granted = c.read();
                    log("[Clocks] %s rollback=%d result=%d readback=%d\n",
                        c.name, s.before, rollback, s.granted);
                }
                s.changed = s.granted > 0 && s.granted != s.before;
            };
            request(c.target);
            if (i == 0 && s.granted > 0 && s.granted < 444 && s.before <= 444)
                request(444);
        }
        log("[Clocks] active MHz arm=%d gpu=%d bus=%d xbar=%d\n",
            controls[0].read(), controls[1].read(), controls[2].read(), controls[3].read());
    }

    template<class Log>
    void stop(const ClockControl (&controls)[4], Log log) {
        if (!active) return;
        active = false;
        for (int i = 3; i >= 0; --i) {
            const auto& s = state[i];
            if (!s.changed) continue;
            const auto& c = controls[i];
            int current = c.read();
            if (current != s.granted) {
                log("[Clocks] %s restore skipped current=%d granted=%d\n",
                    c.name, current, s.granted);
                continue;
            }
            int result = c.write(s.before);
            log("[Clocks] %s restore=%d result=%d readback=%d\n",
                c.name, s.before, result, c.read());
        }
        log("[Clocks] exit MHz arm=%d gpu=%d bus=%d xbar=%d\n",
            controls[0].read(), controls[1].read(), controls[2].read(), controls[3].read());
    }
};
}
