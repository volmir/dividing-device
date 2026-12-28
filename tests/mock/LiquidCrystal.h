#pragma once
#include <cassert>
#include <cstring>
struct LiquidCrystal {
    LiquidCrystal(int, int, int, int, int, int) {}
    void begin(int columns, int rows) { assert(columns == 16 && rows == 2); }
    void setCursor(int x, int y) { assert(x == 0 && y >= 0 && y < 2); }
    void print(const char *s) { assert(std::strlen(s) == 16); }
};
