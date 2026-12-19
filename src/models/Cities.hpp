#pragma once

// Airports used by SkyDesk: 29 Pakistani cities (local flights) and 32 international airports.
// To add one, add a line to kCities (code, city, country code, latitude, longitude, is it in Pakistan?).

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

namespace cities {

struct City {
    const char* code;     // 3-letter IATA airport code, upper case
    const char* name;     // city name shown to customers
    const char* country;  // ISO country code
    double lat, lon;      // degrees (used by the route map)
    bool local;           // true = in Pakistan
};

inline constexpr City kCities[] = {
    {"KHI", "Karachi", "PK", 24.9065, 67.1608, true},
    {"LHE", "Lahore", "PK", 31.5216, 74.4036, true},
    {"ISB", "Islamabad", "PK", 33.5607, 72.8495, true},
    {"PEW", "Peshawar", "PK", 33.9939, 71.5146, true},
    {"UET", "Quetta", "PK", 30.2514, 66.9378, true},
    {"MUX", "Multan", "PK", 30.2032, 71.4191, true},
    {"LYP", "Faisalabad", "PK", 31.365, 72.9948, true},
    {"SKT", "Sialkot", "PK", 32.5356, 74.3639, true},
    {"HDD", "Hyderabad", "PK", 25.3181, 68.3661, true},
    {"SKZ", "Sukkur", "PK", 27.722, 68.7918, true},
    {"BHV", "Bahawalpur", "PK", 29.3481, 71.718, true},
    {"RYK", "Rahim Yar Khan", "PK", 28.384, 70.2796, true},
    {"DEA", "Dera Ghazi Khan", "PK", 29.961, 70.4856, true},
    {"DSK", "Dera Ismail Khan", "PK", 31.9094, 70.8967, true},
    {"GWD", "Gwadar", "PK", 25.2333, 62.3294, true},
    {"TUK", "Turbat", "PK", 25.9864, 63.0301, true},
    {"PSI", "Pasni", "PK", 25.29, 63.345, true},
    {"PJG", "Panjgur", "PK", 26.9546, 64.1325, true},
    {"KDD", "Khuzdar", "PK", 27.7906, 66.6475, true},
    {"DBA", "Dalbandin", "PK", 28.883, 64.3994, true},
    {"PZH", "Zhob", "PK", 31.3583, 69.4636, true},
    {"GIL", "Gilgit", "PK", 35.9189, 74.3336, true},
    {"KDU", "Skardu", "PK", 35.3355, 75.536, true},
    {"CJL", "Chitral", "PK", 35.8866, 71.8006, true},
    {"MFG", "Muzaffarabad", "PK", 34.3379, 73.4967, true},
    {"BNP", "Bannu", "PK", 32.9719, 70.5278, true},
    {"WNS", "Nawabshah", "PK", 26.2194, 68.39, true},
    {"MJD", "Moenjodaro", "PK", 27.3358, 68.143, true},
    {"JAG", "Jacobabad", "PK", 28.284, 68.4497, true},
    {"RUH", "Riyadh", "SA", 24.9576, 46.6988, false},
    {"JED", "Jeddah", "SA", 21.6796, 39.1565, false},
    {"DMM", "Dammam", "SA", 26.4712, 49.7979, false},
    {"MED", "Medina", "SA", 24.5534, 39.7051, false},
    {"DXB", "Dubai", "AE", 25.2532, 55.3657, false},
    {"AUH", "Abu Dhabi", "AE", 24.433, 54.6511, false},
    {"SHJ", "Sharjah", "AE", 25.3286, 55.5172, false},
    {"DOH", "Doha", "QA", 25.2731, 51.6081, false},
    {"MCT", "Muscat", "OM", 23.5933, 58.2844, false},
    {"IKA", "Tehran", "IR", 35.4161, 51.1522, false},
    {"MHD", "Mashhad", "IR", 36.2352, 59.641, false},
    {"PEK", "Beijing", "CN", 40.0799, 116.6031, false},
    {"PVG", "Shanghai", "CN", 31.1443, 121.8083, false},
    {"CAN", "Guangzhou", "CN", 23.3924, 113.2988, false},
    {"URC", "Urumqi", "CN", 43.9071, 87.4742, false},
    {"JFK", "New York", "US", 40.6413, -73.7781, false},
    {"LAX", "Los Angeles", "US", 33.9416, -118.4085, false},
    {"ORD", "Chicago", "US", 41.9742, -87.9073, false},
    {"LHR", "London", "GB", 51.47, -0.4543, false},
    {"MAN", "Manchester", "GB", 53.3537, -2.275, false},
    {"BHX", "Birmingham", "GB", 52.4539, -1.748, false},
    {"FRA", "Frankfurt", "DE", 50.0379, 8.5622, false},
    {"MUC", "Munich", "DE", 48.3538, 11.7861, false},
    {"BER", "Berlin", "DE", 52.3667, 13.5033, false},
    {"SYD", "Sydney", "AU", -33.9399, 151.1753, false},
    {"MEL", "Melbourne", "AU", -37.669, 144.841, false},
    {"YYZ", "Toronto", "CA", 43.6777, -79.6248, false},
    {"YVR", "Vancouver", "CA", 49.1951, -123.1779, false},
    {"FCO", "Rome", "IT", 41.8003, 12.2389, false},
    {"MXP", "Milan", "IT", 45.6306, 8.7281, false},
    {"NRT", "Tokyo", "JP", 35.772, 140.3929, false},
    {"KIX", "Osaka", "JP", 34.432, 135.2304, false},
};

// Other spellings people type -> the airport that serves them.
struct Alias {
    const char* code;
    const char* text;
};
inline constexpr Alias kAliases[] = {
    {"ISB", "Rawalpindi"}, {"ISB", "Pindi"},     {"WNS", "Benazirabad"}, {"MJD", "Larkana"},
    {"KDU", "Baltistan"},  {"NRT", "Narita"},    {"LHR", "Heathrow"},    {"JFK", "NYC"},
    {"DXB", "Dubai City"}, {"PEK", "Peking"},    {"IKA", "Teheran"},     {"YYZ", "Toronto Pearson"},
};

namespace detail {

inline std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

inline std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

inline std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

}  // namespace detail

inline const City* find(const std::string& code) {
    const std::string c = detail::upper(code);
    for (const auto& city : kCities)
        if (c == city.code) return &city;
    return nullptr;
}

inline bool isLocal(const std::string& code) {
    const City* c = find(code);
    return c && c->local;
}

inline bool isInternational(const std::string& code) {
    const City* c = find(code);
    return c && !c->local;
}

// "LHE" -> "Lahore". Unknown code -> the code itself.
inline std::string nameOf(const std::string& code) {
    const City* c = find(code);
    return c ? c->name : code;
}

// "LHE" -> "Lahore (LHE)". Unknown code -> the code itself.
inline std::string label(const std::string& code) {
    const City* c = find(code);
    return c ? std::string(c->name) + " (" + c->code + ")" : code;
}

// Customer typed "lhe", "LHE", "Lahore", "Rawalpindi" or "New York"  ->  airport code.
// Unknown 3-letter text is treated as a code (so new airports in the database still work).
// Anything else returns "" (empty = not understood).
inline std::string resolve(const std::string& input) {
    const std::string in = detail::trim(input);
    if (in.empty()) return {};
    const std::string up = detail::upper(in), low = detail::lower(in);
    for (const auto& city : kCities)
        if (up == city.code || low == detail::lower(city.name)) return city.code;
    for (const auto& a : kAliases)
        if (low == detail::lower(a.text)) return a.code;
    if (in.size() == 3 && std::all_of(in.begin(), in.end(), [](unsigned char c) { return std::isalpha(c) != 0; }))
        return up;
    return {};
}

// Great-circle distance in kilometres.
inline double distanceKm(const City& a, const City& b) {
    const double rad = 3.14159265358979323846 / 180.0;
    const double la1 = a.lat * rad, la2 = b.lat * rad, dLa = la2 - la1, dLo = (b.lon - a.lon) * rad;
    const double h = std::sin(dLa / 2) * std::sin(dLa / 2) + std::cos(la1) * std::cos(la2) * std::sin(dLo / 2) * std::sin(dLo / 2);
    return 6371.0 * 2.0 * std::asin(std::sqrt(h));
}

}  // namespace cities
