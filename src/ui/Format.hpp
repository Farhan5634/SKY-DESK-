#pragma once

// Small text helpers used by several screens.

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>

namespace util {

inline bool allDigits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
}

inline std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// "2026-12-01 09:00" -> "09:00"
inline std::string timeOnly(const std::string& dt) { return dt.size() >= 16 ? dt.substr(11, 5) : dt; }

// 15000 -> "Rs 15,000"
inline std::string money(double v) {
    long long n = static_cast<long long>(v + 0.5);
    std::string d = std::to_string(n), out;
    for (size_t i = 0; i < d.size(); ++i) {
        if (i && (d.size() - i) % 3 == 0) out += ',';
        out += d[i];
    }
    return "Rs " + out;
}

// 155 -> "2h 35m"
inline std::string duration(int minutes) {
    return std::to_string(minutes / 60) + "h " + (minutes % 60 < 10 ? "0" : "") + std::to_string(minutes % 60) + "m";
}

inline bool validEmail(const std::string& e) {
    if (e.size() < 5 || e.size() > 100) return false;
    for (unsigned char c : e)
        if (!(std::isalnum(c) || c == '.' || c == '-' || c == '_' || c == '+' || c == '@')) return false;
    const auto at = e.find('@');
    if (at == std::string::npos || at == 0 || e.find('@', at + 1) != std::string::npos) return false;
    const std::string domain = e.substr(at + 1);
    const auto dot = domain.rfind('.');
    return dot != std::string::npos && dot > 0 && domain.size() - dot - 1 >= 2;
}

// YYYY-MM-DD
inline bool validDate(const std::string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    if (!allDigits(d.substr(0, 4)) || !allDigits(d.substr(5, 2)) || !allDigits(d.substr(8, 2))) return false;
    const int m = std::stoi(d.substr(5, 2)), day = std::stoi(d.substr(8, 2));
    return m >= 1 && m <= 12 && day >= 1 && day <= 31;
}

// YYYY-MM-DD HH:MM
inline bool validDateTime(const std::string& s) {
    if (s.size() != 16 || s[10] != ' ' || s[13] != ':') return false;
    if (!validDate(s.substr(0, 10)) || !allDigits(s.substr(11, 2)) || !allDigits(s.substr(14, 2))) return false;
    return std::stoi(s.substr(11, 2)) < 24 && std::stoi(s.substr(14, 2)) < 60;
}

// "Capt. Imran Qureshi" -> "IQ"
inline std::string initials(const std::string& name) {
    std::istringstream in(name);
    std::string w, out;
    while (in >> w) {
        if (w == "Capt." || w == "Dr." || w.empty()) continue;
        out += static_cast<char>(std::toupper(static_cast<unsigned char>(w[0])));
        if (out.size() == 2) break;
    }
    return out.empty() ? "?" : out;
}

}  // namespace util
