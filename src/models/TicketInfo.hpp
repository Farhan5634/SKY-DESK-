#pragma once

// Helpers that turn a Ticket into the texts printed on the boarding pass (screen and e-mail).

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "Models.hpp"

namespace ticketinfo {

inline std::string pad2(int v) {
    char b[8];
    std::snprintf(b, sizeof b, "%02d", v);
    return b;
}

inline std::string upper(std::string s) {
    for (auto& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

// "2026-12-01 08:00" -> tm (false if the text is not a date)
inline bool parse(const std::string& dt, std::tm& out) {
    int y = 0, m = 0, d = 0, hh = 0, mm = 0;
    if (std::sscanf(dt.c_str(), "%d-%d-%d %d:%d", &y, &m, &d, &hh, &mm) < 3) return false;
    out = std::tm{};
    out.tm_year = y - 1900;
    out.tm_mon = m - 1;
    out.tm_mday = d;
    out.tm_hour = hh;
    out.tm_min = mm;
    out.tm_isdst = -1;
    return true;
}

// Minutes between two "YYYY-MM-DD HH:MM" texts (0 if they cannot be read).
inline int minutesBetween(const std::string& from, const std::string& to) {
    std::tm a, b;
    if (!parse(from, a) || !parse(to, b)) return 0;
    const long long d = static_cast<long long>(std::difftime(std::mktime(&b), std::mktime(&a)));
    return d > 0 ? static_cast<int>(d / 60) : 0;
}

inline std::string time12(const std::tm& t) {
    const int h = t.tm_hour % 12 == 0 ? 12 : t.tm_hour % 12;
    return pad2(h) + ":" + pad2(t.tm_min) + (t.tm_hour < 12 ? " AM" : " PM");
}

// "01/12/26"
inline std::string dateText(const std::string& departure) {
    std::tm t;
    if (!parse(departure, t)) return departure;
    return pad2(t.tm_mday) + "/" + pad2(t.tm_mon + 1) + "/" + pad2((t.tm_year + 1900) % 100);
}

// "08:00 AM"
inline std::string departureTime(const std::string& departure) {
    std::tm t;
    return parse(departure, t) ? time12(t) : departure;
}

// Boarding starts 45 minutes before departure.
inline std::string boardingTime(const std::string& departure) {
    std::tm t;
    if (!parse(departure, t)) return departure;
    t.tm_min -= 45;
    std::mktime(&t);  // normalises hour/day
    return time12(t);
}

// Gate is generated from the flight (it is not stored in the database): 01 - 24.
inline std::string gate(const Ticket& t) { return pad2(1 + (t.flight.id * 7 + 3) % 24); }

// 13-digit CNIC -> "*********1234"
inline std::string maskedCnic(const std::string& cnic) {
    if (cnic.size() < 5) return cnic;
    return std::string(cnic.size() - 4, '*') + cnic.substr(cnic.size() - 4);
}

// Decorative barcode: widths (1-3) of alternating bar / space, always the same for the same seed.
inline std::vector<int> barcode(int seed, int bars = 46) {
    std::uint32_t s = static_cast<std::uint32_t>(seed) * 2654435761u + 12345u;
    std::vector<int> w;
    for (int i = 0; i < bars; ++i) {
        s = s * 1664525u + 1013904223u;
        w.push_back(1 + static_cast<int>((s >> 24) % 3));
    }
    return w;
}

}  // namespace ticketinfo
