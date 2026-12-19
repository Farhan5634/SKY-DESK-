#pragma once

// Lounge plans and their facilities. Prices are in Pakistani rupees (fictional).

#include <string>
#include <vector>

namespace lounge {

struct Facility {
    std::string name;
    int price;  // value of the facility per visit
};

struct Plan {
    std::string tier;     // NORMAL / PREMIUM
    std::string title;
    std::string tagline;
    int price;            // membership price for 12 months
    std::vector<Facility> facilities;
};

inline const Plan& plan(const std::string& tier) {
    static const Plan normal{
        "NORMAL", "Silver Lounge", "Relax before you fly", 15000,
        {{"Comfortable seating area", 800},
         {"Snacks and soft drinks", 1500},
         {"Tea and coffee bar", 700},
         {"Free Wi-Fi", 600},
         {"Charging stations", 400},
         {"Newspapers and magazines", 300},
         {"Clean washrooms", 500}}};
    static const Plan premium{
        "PREMIUM", "Gold Lounge", "First-class comfort on the ground", 45000,
        {{"Gourmet buffet and a la carte dining", 4500},
         {"Premium beverage bar", 2200},
         {"Private quiet suites", 5000},
         {"Shower and freshen-up rooms", 2000},
         {"Spa and massage corner", 5500},
         {"High-speed Wi-Fi and business centre", 1800},
         {"Fast-track security and priority boarding", 3000},
         {"Chauffeur airport transfer", 8000},
         {"Kids play zone", 1200},
         {"Two complimentary guest passes", 3000}}};
    return tier == "PREMIUM" ? premium : normal;
}

inline int visitValue(const Plan& p) {
    int total = 0;
    for (const auto& f : p.facilities) total += f.price;
    return total;
}

}  // namespace lounge
