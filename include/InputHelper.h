#ifndef INPUT_HELPER_H
#define INPUT_HELPER_H

#include <string>

// ---------------------------------------------------------------------------
// Safe console input. Every read is a whole line, so letters, empty input or
// extra characters never break cin. All functions return false only when the
// input stream has ended (for example Ctrl+Z / Ctrl+D), so the program can
// save and close instead of looping forever.
// ---------------------------------------------------------------------------
std::string trim(const std::string& text);
std::string toLowerCase(const std::string& text);

// Converts text to a whole number. Rejects empty text, letters, decimals and
// numbers that are too long. Example: " 42 " -> 42, "4a" -> false.
bool parseNumber(const std::string& text, long long& out);

bool readLine(std::string& line);
bool readNumber(const std::string& prompt, long long minValue, long long maxValue, long long& out);
bool readText(const std::string& prompt, std::string& out, bool allowEmpty);
bool readYesNo(const std::string& prompt, bool& out);
bool inputClosed();

#endif
