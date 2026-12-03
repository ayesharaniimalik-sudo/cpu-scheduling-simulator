#include "Format.h"
#include <cmath>

std::string repeatChar(char c, int times) {
    std::string result = "";
    for (int i = 0; i < times; i++) result += c;
    return result;
}

std::string padRight(const std::string& text, int width) {
    if ((int)text.size() >= width) return text;
    return text + repeatChar(' ', width - (int)text.size());
}

std::string padLeft(const std::string& text, int width) {
    if ((int)text.size() >= width) return text;
    return repeatChar(' ', width - (int)text.size()) + text;
}

std::string centerText(const std::string& text, int width) {
    int spaces = width - (int)text.size();
    if (spaces <= 0) return text;
    int left = spaces / 2;
    return repeatChar(' ', left) + text + repeatChar(' ', spaces - left);
}

std::string toFixed(double value, int decimals) {
    long long scale = 1;
    for (int i = 0; i < decimals; i++) scale *= 10;
    long long scaled = std::llround(value * scale);
    bool negative = scaled < 0;
    if (negative) scaled = -scaled;

    std::string result = std::to_string(scaled / scale);
    if (decimals > 0) {
        std::string fraction = std::to_string(scaled % scale);
        while ((int)fraction.size() < decimals) fraction = "0" + fraction;
        result += "." + fraction;
    }
    return negative ? "-" + result : result;
}
