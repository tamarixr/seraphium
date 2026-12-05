#include "ascii_text.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
#include <windows.h>

using Converter = unsigned short* (*)(const char*, int*);
static Converter original = nullptr;
static unsigned short* optimized(const char* text, int* size) {
    if (auto* result = seraphium::asciiText(text, size)) return result;
    return original(text, size);
}
static void require(bool value, const char* message) {
    if (!value) { std::fprintf(stderr, "%s\n", message); std::exit(1); }
}
static void compare(const char* text) {
    int a = -77, b = -77;
    auto* expected = original(text, &a);
    auto* actual = optimized(text, &b);
    require(bool(expected) == bool(actual), "conversion success differs");
    require(a == b, "UTF-16 size differs");
    if (expected) require(std::memcmp(expected, actual, (a + 1) * sizeof(unsigned short)) == 0,
        "UTF-16 content differs");
    std::free(expected);
    std::free(actual);
}
static volatile unsigned long long sink = 0;
static double timing(Converter convert, const char* text, int iterations) {
    auto start = std::chrono::steady_clock::now();
    unsigned long long sum = 0;
    for (int i = 0; i < iterations; ++i) {
        auto* result = convert(text, nullptr);
        require(result != nullptr, "benchmark allocation failed");
        sum += result[0];
        std::free(result);
    }
    sink = sum;
    return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count() / iterations;
}
int wmain(int argc, wchar_t** argv) {
    // Pure adapter tests always run, including on CI without a game install.
    int size = -1;
    auto* ascii = seraphium::asciiText("12.34%", &size);
    require(ascii && size == 6 && ascii[5] == '%' && ascii[6] == 0, "ASCII adapter");
    std::free(ascii);
    require(!sf_ascii_check(nullptr, 0), "FFI null check");
    require(!sf_ascii_check(reinterpret_cast<const uint8_t*>("x"), 4097), "FFI length bound");
    uint16_t output[2] = {0xffff, 0xffff};
    require(!sf_ascii_widen(nullptr, 1, output, 2), "FFI null input");
    require(!sf_ascii_widen(reinterpret_cast<const uint8_t*>("x"), 1, output, 1), "FFI capacity bound");
    require(output[0] == 0xffff && output[1] == 0xffff, "FFI bounds preserve output");
    require(!seraphium::asciiText(nullptr, nullptr), "null input");
    require(!seraphium::asciiText("\xc3\xa9", nullptr), "Unicode must fall back");
    const std::string tooLong(4097, 'a');
    require(!seraphium::asciiText(tooLong.c_str(), nullptr), "long input must fall back");
    if (argc != 2) { std::puts("adapter passed; pass an installed libcocos2d.dll path for original comparison"); return 0; }
    // Do not load Geode's game-directory XInput proxy into this standalone test.
    wchar_t system[MAX_PATH];
    require(GetSystemDirectoryW(system, MAX_PATH) != 0, "system directory");
    const auto xinput = std::wstring(system) + L"\\XInput1_4.dll";
    require(LoadLibraryExW(xinput.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) != nullptr, "system XInput");
    auto dll = LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    require(dll != nullptr, "load installed Cocos library");
    original = reinterpret_cast<Converter>(GetProcAddress(dll, "?cc_utf8_to_utf16@cocos2d@@YAPEAGPEBDPEAH@Z"));
    require(original != nullptr, "Cocos converter export");
    compare(nullptr);
    for (int length = 0; length <= 4096; ++length) {
        std::string text(length, ' ');
        for (int i = 0; i < length; ++i) text[i] = static_cast<char>(i % 127 + 1);
        compare(text.c_str());
    }
    for (const auto* text : {"caf\xc3\xa9", "\xe4\xb8\xad", "\xf0\x9f\x98\x80",
            "\x80", "\xc0\xaf", "\xed\xa0\x80", "\xf0\x9f", "a\xff", "\xef\xbb\xbf"}) compare(text);
    compare(tooLong.c_str());
    std::puts("installed Cocos parity passed: all ASCII lengths 0..4096, Unicode, invalid UTF-8, null, oversized");
    for (int length : {6, 24, 128, 1024}) {
        const std::string text(length, '7');
        std::vector<double> baseline, fast;
        for (int trial = 0; trial < 9; ++trial) {
            if (trial % 2) {
                fast.push_back(timing(optimized, text.c_str(), 20000));
                baseline.push_back(timing(original, text.c_str(), 20000));
            } else {
                baseline.push_back(timing(original, text.c_str(), 20000));
                fast.push_back(timing(optimized, text.c_str(), 20000));
            }
        }
        std::sort(baseline.begin(), baseline.end());
        std::sort(fast.begin(), fast.end());
        std::printf("%d bytes: Cocos %.1f ns, Rust adapter %.1f ns, %.2fx\n", length, baseline[4], fast[4], baseline[4]/fast[4]);
    }
    FreeLibrary(dll);
}
