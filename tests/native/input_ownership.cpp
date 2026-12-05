#include "input_ownership.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do { if (!(v)) std::abort(); } while (0)
int main() {
    seraphium::KeyOwnership keys;
    keys.forward(32, true);
    CHECK(keys.forwarded(32));
    keys.capture(121);
    CHECK(keys.captured(121));
    CHECK(!keys.release(121, true));
    CHECK(keys.release(121, false));
    CHECK(!keys.release(121, false));
    keys.capture(121);
    keys.forward(121, true);
    keys.fresh(121);
    CHECK(!keys.captured(121) && !keys.forwarded(121));
    CHECK(!keys.release(32, false));
    keys.forward(32, false);
    CHECK(!keys.forwarded(32));
    keys.capture(-1);
    CHECK(!keys.captured(-1));
    seraphium::TouchOwnership touches;
    CHECK(touches.empty());
    for (int i = 0; i < 16; ++i) CHECK(touches.begin(i));
    CHECK(!touches.begin(17));
    CHECK(touches.begin(3));
    touches.end(3);
    CHECK(!touches.owns(3) && touches.owns(15));
    CHECK(touches.remaining() == 1);
    CHECK(touches.begin(17));
    for (int i = 0; i < 18; ++i) touches.end(i);
    CHECK(touches.empty());
    std::puts("input ownership preserves paired releases and multiple touches");
}
