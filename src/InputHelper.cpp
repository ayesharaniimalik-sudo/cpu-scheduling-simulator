#include "InputHelper.h"
#include <iostream>

static bool streamEnded = false;

bool inputClosed() { return streamEnded; }

std::string trim(const std::string& text) {
    int start = 0;
    int end = (int)text.size() - 1;
    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n')) start++;
    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r' || text[end] == '\n')) end--;
    return text.substr(start, end - start + 1);
}

std::string toLowerCase(const std::string& text) {
    std::string result = text;
    for (unsigned int i = 0; i < result.size(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') result[i] = (char)(result[i] - 'A' + 'a');
    }
    return result;
}

bool parseNumber(const std::string& text, long long& out) {
    std::string s = trim(text);
    if (s.empty()) return false;
    int i = 0;
    bool negative = false;
    if (s[0] == '+' || s[0] == '-') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= (int)s.size()) return false;          // only a sign
    if ((int)s.size() - i > 15) return false;      // too long, would overflow
    long long value = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false; // letters, dots, spaces inside
        value = value * 10 + (s[i] - '0');
    }
    out = negative ? -value : value;
    return true;
}

bool readLine(std::string& line) {
    if (streamEnded || !std::getline(std::cin, line)) {
        streamEnded = true;
        line = "";
        return false;
    }
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    return true;
}

bool readNumber(const std::string& prompt, long long minValue, long long maxValue, long long& out) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!readLine(line)) return false;
        long long value;
        if (trim(line).empty()) {
            std::cout << "  Input cannot be empty. Please try again.\n";
        } else if (!parseNumber(line, value)) {
            std::cout << "  \"" << trim(line) << "\" is not a whole number. Please try again.\n";
        } else if (value < minValue || value > maxValue) {
            std::cout << "  Please enter a number from " << minValue << " to " << maxValue << ".\n";
        } else {
            out = value;
            return true;
        }
    }
}

bool readText(const std::string& prompt, std::string& out, bool allowEmpty) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!readLine(line)) return false;
        line = trim(line);
        if (!line.empty() || allowEmpty) {
            out = line;
            return true;
        }
        std::cout << "  Input cannot be empty. Please try again.\n";
    }
}

bool readYesNo(const std::string& prompt, bool& out) {
    std::string line;
    while (true) {
        std::cout << prompt << " (y/n): ";
        if (!readLine(line)) return false;
        std::string answer = toLowerCase(trim(line));
        if (answer == "y" || answer == "yes") { out = true; return true; }
        if (answer == "n" || answer == "no") { out = false; return true; }
        std::cout << "  Please type y or n.\n";
    }
}
