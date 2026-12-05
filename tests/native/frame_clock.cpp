#include "frame_clock.h"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#define CHECK(value) do { if (!(value)) { std::fprintf(stderr, "check failed at line %d\n", __LINE__); std::abort(); } } while (0)

int main() {
    seraphium::FrameClock clock;
    CHECK(clock.begin(3, 100) == 0);
    CHECK(clock.begin(3, 120) == 20);
    CHECK(clock.begin(2, 0) == 0);
    CHECK(clock.begin(5, 1000000) == 0);
    CHECK(clock.begin(5, 1000020) == 20);
    CHECK(clock.begin(7, 1000040) == 0);
    CHECK(clock.begin(7, 1) == 0);
    CHECK(clock.begin(7, 5) == 4);
    bool entered = false;
    {
        seraphium::DrawScope outer(entered);
        CHECK(outer.owner() && entered);
        { seraphium::DrawScope nested(entered); CHECK(!nested.owner() && entered); }
        CHECK(entered);
    }
    CHECK(!entered);
    try { seraphium::DrawScope scope(entered); throw std::runtime_error("test"); }
    catch (std::runtime_error const&) {}
    CHECK(!entered);
    std::puts("frame sessions and reentrancy passed");
}
