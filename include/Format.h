#ifndef FORMAT_H
#define FORMAT_H

#include <string>

// Small text helpers for printing aligned tables (iomanip is not allowed).
std::string padRight(const std::string& text, int width);    // "ab" -> "ab   "
std::string padLeft(const std::string& text, int width);     // "ab" -> "   ab"
std::string centerText(const std::string& text, int width);
std::string toFixed(double value, int decimals);              // 3.14159, 2 -> "3.14"
std::string repeatChar(char c, int times);

#endif
