#include <algorithm>
#include <cmath>
#include <utility>

#include "../models/Cities.hpp"
#include "../models/TicketInfo.hpp"
#include "App.hpp"
#include "Format.hpp"
#include "Theme.hpp"

namespace th = theme;
using util::money;

// ------------------------------------------------------------------ one screen at a time

void App::go(Screen s) {
    const bool changed = built_ && s != screen_;
    screen_ = s;
    built_ = true;
    labels_.clear();
    buttons_.clear();
    boxes_.clear();
    panels_.clear();
    deco_.clear();
    status_.reset();
    enterId_.clear();
    routeMap_.active = false;
    if (changed) {  // transition: soft whoosh + the fade-in handled in draw()
        sfx_.play("swoosh", 55.f);
        screenClock_.restart();
    }

    buildTopBar();

    switch (s) {
        case Screen::Home: buildHome(); break;
        case Screen::Login: buildLogin(); break;

        case Screen::Register:
            addPanel(300, 70, 400, 380);
            addLabel("Create account", 400, 90, 30, th::white, 300, true);
            addBox("Full name", 350, 150, 300, false, 40);
            addBox("Email (we send a code to confirm it)", 350, 205, 300, false, 60);
            addBox("Password (min 6 characters)", 350, 260, 300, true, 40);
            addLabel(wrapText(cfg_.mail.enabled ? "A 6-digit verification code will be emailed to this address to confirm it."
                                                : "Use a real email address - each email can have only one account.",
                              14, 300, 3),
                     350, 318, 14, th::muted);
            addButton("register", "Send code", 350, 385, 140, 45, th::green);
            addButton("to_login", "Back", 510, 385, 140, 45, th::gray);
            enterId_ = "register";
            break;

        case Screen::Verify:
            addPanel(280, 70, 440, 400);
            addLabel("Verify your email", 310, 88, 28, th::white, 380, true);
            addLabel(wrapText("We sent a 6-digit code to " + pending_.email +
                                  ". Enter it below to confirm this address. The code is valid for 10 minutes. "
                                  "If it does not arrive, check the Spam folder.",
                              15, 380, 5),
                     310, 135, 15, th::muted);
            addBox("6-digit code", 310, 235, 380, false, 6);
            addButton("verify", "Verify", 310, 300, 180, 46, th::green);
            addButton("resend_code", "Resend code", 510, 300, 180, 46, th::gray);
            addButton("verify_back", "Change email", 310, 362, 380, 38, th::slate);
            enterId_ = "verify";
            break;

        case Screen::SearchHome: buildSearchHome(); break;
        case Screen::Search: buildSearch(); break;
        case Screen::Flights: buildFlights(); break;
        case Screen::Seats: buildSeats(); break;

        case Screen::Passenger:
            addPanel(250, 70, 500, 350);
            addLabel("Passenger details  (seat " + selectedSeat_ + ")", 280, 90, 26, th::white, 440, true);
            addBox("Full name (as on CNIC)", 350, 160, 300, false, 40);
            addBox("CNIC (13 digits, no dashes)", 350, 215, 300, false, 13);
            addBox("Phone (03XXXXXXXXX)", 350, 270, 300, false, 11);
            addButton("to_seats", "Back", 350, 340, 140, 45, th::gray);
            addButton("to_payment", "Continue", 510, 340, 140, 45, th::blue);
            enterId_ = "to_payment";
            break;

        case Screen::Payment:
            addPanel(250, 70, 500, 440);
            addLabel("Payment", 280, 80, 30, th::white, 440, true);
            {
                const std::pair<const char*, std::string> rows[5] = {
                    {"Flight", selected_.code + "   " + cities::nameOf(selected_.origin) + " \xE2\x86\x92 " + cities::nameOf(selected_.destination)},
                    {"Departure", selected_.departure},
                    {"Passenger", passenger_.name},
                    {"Seat", selectedSeat_},
                    {"Amount", money(selected_.price)}};
                for (int i = 0; i < 5; ++i) {
                    const float ry = 128.f + 32.f * static_cast<float>(i);
                    addLabel(rows[i].first, 280, ry, 17, th::muted, 110);
                    addLabel(rows[i].second, 395, ry, 18, i == 4 ? th::white : sf::Color(225, 232, 248), 330, i == 4);
                }
            }
            addBox("Easypaisa mobile account (03XXXXXXXXX)", 300, 308, 400, false, 11);
            if (cfg_.mail.enabled && user_)
                addLabel("Your e-ticket will be emailed to " + user_->email, 280, 360, 16, th::muted, 440);
            if (cfg_.pay.mode != "easypaisa") {
                addLabel("TEST MODE: no real money is charged.", 280, 384, 16, th::muted, 440);
                addLabel("A number ending in 00 simulates a failure.", 280, 404, 16, th::muted, 440);
            }
            addButton("to_passenger", "Back", 300, 440, 140, 45, th::gray);
            addButton("pay", "Pay " + money(selected_.price), 460, 440, 240, 45, th::green);
            enterId_ = "pay";
            break;

        case Screen::Ticket: buildTicket(); break;
        case Screen::Crew: buildCrew(); break;
        case Screen::MyBookings: buildMyBookings(); break;
        case Screen::Cancel: buildCancel(); break;
        case Screen::CancelConfirm: buildCancelConfirm(); break;
        case Screen::LoungeHome: buildLoungeHome(); break;
        case Screen::LoungeBuy: buildLoungeBuy(); break;
        case Screen::LoungeCard: buildLoungeCard(); break;
        case Screen::AdminLogin: buildAdminLogin(); break;
        case Screen::AdminHome: buildAdminHome(); break;
        case Screen::AdminTickets: buildAdminTickets(); break;
        case Screen::AdminFlight: buildAdminFlight(); break;
        case Screen::AdminReschedule: buildAdminReschedule(); break;
        case Screen::AdminStaff: buildAdminStaff(); break;
        case Screen::Settings: buildSettings(); break;
    }

    if (!boxes_.empty()) boxes_[0].setFocus(true);
}

// ------------------------------------------------------------------ top bar (logo, progress steps, buttons)

void App::buildTopBar() {
    addCircle(42, 28, 12, sf::Color::Transparent, th::sky, 2.f);  // small globe logo
    addCircle(42, 28, 12, sf::Color::Transparent, th::sky, 1.5f, 0.45f);
    addRect(30, 27, 24, 2, th::sky);
    addRect(41, 16, 2, 24, th::sky);
    addLabel(cfg_.appName, 64, 9, 30, th::sky, 0.f, true);
    const sf::FloatRect nb = labels_.back().bounds();
    const float subX = nb.position.x + nb.size.x + 14.f;
    addLabel("Airline Booking System", subX, 27, 14, th::muted, std::max(60.f, 395.f - subX));

    int step = -1;
    switch (screen_) {
        case Screen::Search: step = 0; break;
        case Screen::Flights: step = 1; break;
        case Screen::Seats: step = 2; break;
        case Screen::Passenger: step = 3; break;
        case Screen::Payment: step = 4; break;
        case Screen::Ticket:
        case Screen::Crew: step = 5; break;
        default: break;
    }
    if (step >= 0) {  // booking progress: Route - Flight - Seat - Details - Pay - Ticket
        static const char* names[] = {"Route", "Flight", "Seat", "Details", "Pay", "Ticket"};
        for (int i = 0; i < 6; ++i) {
            const float cx = 420.f + 52.f * static_cast<float>(i), cy = 20.f;
            if (i < 5) addRect(cx + 11.f, cy - 1.f, 30.f, 2.f, i < step ? th::green : sf::Color(80, 90, 120));
            addCircle(cx, cy, 9.f, i < step ? th::green : (i == step ? th::blue : sf::Color(40, 50, 80)),
                      i == step ? th::white : sf::Color(90, 100, 135), i == step ? 2.f : 1.f);
            const ui::Label numProbe(boldOk_ ? fontBold_ : font_, std::to_string(i + 1), 11, sf::Vector2f(0.f, 0.f), th::white);
            addLabel(std::to_string(i + 1), cx - numProbe.bounds().size.x / 2.f, cy - 8.f, 11, th::white, 0.f, true);
            const std::string n = names[i];
            const ui::Label nameProbe(font_, n, 11, sf::Vector2f(0.f, 0.f), th::white);
            addLabel(n, cx - nameProbe.bounds().size.x / 2.f, 33.f, 11, i <= step ? th::white : th::muted);
        }
    } else if (user_ || adminMode_) {
        addLabel(adminMode_ ? "Administrator" : "Welcome, " + (user_ ? user_->name : std::string()), 400, 20, 18, th::muted, 280);
    }

    addButton("to_settings", "Settings", 700, 10, 90, 36, th::slate);
    if (screen_ != Screen::Home) addButton("to_home", "Home", 800, 10, 80, 36, th::slate);
    if (user_ || adminMode_) addButton("logout", "Logout", 890, 10, 90, 36, th::red);
}

// ------------------------------------------------------------------ home: the three sections

// (the icons on the home screen are drawn from simple shapes, so no picture files are needed)

void App::buildHome() {
    addLabel(user_ ? "Welcome back, " + user_->name : "Welcome to " + cfg_.appName, 40, 62, 30, th::white, 700, true);

    const float y = 140.f, w = 280.f, h = 350.f;
    struct CardInfo {
        const char* id;
        float x;
        sf::Color accent;
        const char* title;
        const char* text;
    };
    const CardInfo cards[3] = {
        {"home_admin", 40.f, sf::Color(235, 145, 60), "Admin",
         "Manage booked tickets, assign the flight crew and change departure and landing times."},
        {"home_booking", 360.f, th::blue, "Ticket Booking",
         "Search local and international flights, choose your seat, pay and get your boarding pass."},
        {"home_lounge", 680.f, th::gold, "Lounge Membership",
         "Relax before you fly. Choose a Normal or Premium lounge and get your membership card by email."},
    };
    for (const auto& c : cards) {
        addCard(c.id, c.x, y, w, h, th::cardFill, sf::Color(c.accent.r, c.accent.g, c.accent.b, 150));
        addAccentTop(c.x, y, w, c.accent);
        addLabel(c.title, c.x + 20, y + 190, 24, th::white, 240, true);
        addLabel(wrapText(c.text, 15, 240, 4), c.x + 20, y + 232, 15, th::muted);
        addLabel("Open  \xE2\x86\x92", c.x + 20, y + 316, 17, c.accent, 120, true);
    }

    // icon 1: shield with a keyhole (admin)
    {
        const float cx = 40 + w / 2, cy = y + 100;
        const sf::Color a(235, 145, 60);
        addPoly({{cx, cy - 58}, {cx + 50, cy - 38}, {cx + 50, cy + 6}, {cx, cy + 56}, {cx - 50, cy + 6}, {cx - 50, cy - 38}}, a);
        addPoly({{cx, cy - 48}, {cx + 41, cy - 32}, {cx + 41, cy + 3}, {cx, cy + 46}, {cx - 41, cy + 3}, {cx - 41, cy - 32}},
                sf::Color(255, 190, 120));
        addCircle(cx, cy - 10, 10, sf::Color(70, 40, 10));
        addPoly({{cx - 5, cy - 4}, {cx + 5, cy - 4}, {cx + 9, cy + 22}, {cx - 9, cy + 22}}, sf::Color(70, 40, 10));
    }
    // icon 2: ticket with a barcode (booking)
    {
        const float cx = 360 + w / 2, cy = y + 100;
        addRect(cx - 82, cy - 46, 164, 92, th::paper);
        addRect(cx - 82, cy - 46, 164, 20, th::navy);
        addCircle(cx - 82, cy + 8, 11, sf::Color(13, 28, 60));
        addCircle(cx + 82, cy + 8, 11, sf::Color(13, 28, 60));
        for (float yy = cy - 22; yy < cy + 42; yy += 10) addRect(cx + 34, yy, 2, 6, sf::Color(150, 160, 190));
        addRect(cx - 64, cy - 14, 70, 8, th::navy);
        addRect(cx - 64, cy + 2, 52, 6, sf::Color(150, 160, 190));
        addRect(cx - 64, cy + 16, 62, 6, sf::Color(150, 160, 190));
        for (int i = 0; i < 9; ++i) addRect(cx + 44 + static_cast<float>(i) * 3.4f, cy - 16, (i % 2) ? 1.2f : 2.4f, 52, sf::Color(30, 30, 40));
        addLabel("SKYDESK", cx - 74, cy - 43, 12, th::white, 90, true);
    }
    // icon 3: sofa + cup (lounge)
    {
        const float cx = 680 + w / 2, cy = y + 100;
        const sf::Color g = th::gold, d(170, 130, 40);
        addRect(cx - 68, cy - 38, 136, 50, g);
        addRect(cx - 80, cy + 2, 160, 36, d);
        addRect(cx - 94, cy - 16, 26, 56, g);
        addRect(cx + 68, cy - 16, 26, 56, g);
        addRect(cx - 58, cy + 38, 8, 12, d);
        addRect(cx + 50, cy + 38, 8, 12, d);
        addRect(cx - 2, cy - 38, 3, 40, d);
        addCircle(cx + 100, cy - 50, 14, sf::Color(255, 255, 255, 0), g, 3.f);
        addRect(cx + 94, cy - 48, 12, 14, g);
        addRect(cx - 8, cy - 62, 2, 10, sf::Color(255, 255, 255, 140));
    }

    if (!notices_.empty()) {
        addPanel(40, 505, 920, 100);
        addLabel("Notifications", 55, 510, 17, th::gold, 200, true);
        for (size_t i = 0; i < notices_.size() && i < 3; ++i)
            addLabel(notices_[i].when + "   " + notices_[i].message, 55, 536.f + 22.f * static_cast<float>(i), 14, th::white, 720);
        addButton("notices_clear", "Mark as read", 800, 520, 140, 40, th::slate);
    }
    addLabel("\xC2\xA9 2026 " + cfg_.appName + " Airlines   |   Safe, smart and simple flying", 270, 626, 13, th::muted, 500);
}

// ------------------------------------------------------------------ login

void App::buildLogin() {
    addPanel(300, 80, 400, 330);
    addLabel("Login", 440, 100, 30, th::white, 200, true);
    addBox("Email", 350, 170, 300, false, 60);
    addBox("Password", 350, 225, 300, true, 40);
    addButton("login", "Login", 350, 290, 140, 45, th::blue);
    addButton("to_register", "Register", 510, 290, 140, 45, th::gray);
    addLabel("New here? Create an account with Register.", 350, 350, 14, th::muted, 300);
    enterId_ = "login";
}

// ------------------------------------------------------------------ booking: local / international

void App::buildSearchHome() {
    addLabel("Book a flight", 40, 62, 30, th::white, 500, true);
    addLabel("Choose where you want to fly", 40, 100, 16, th::muted, 500);

    // icon 1: map pin; icon 2: globe
    addCard("kind_local", 40, 140, 430, 270);
    addAccentTop(40, 140, 430, th::blue);
    {
        const float cx = 105, cy = 215;
        addCircle(cx, cy - 6, 32, th::blue);
        addCircle(cx, cy - 6, 13, th::white);
        addPoly({{cx - 26, cy + 14}, {cx + 26, cy + 14}, {cx, cy + 52}}, th::blue);
    }
    addLabel("Local flights", 160, 178, 28, th::white, 290, true);
    addLabel("Within Pakistan", 160, 214, 16, th::sky, 290);
    addLabel(wrapText("Fly between 29 cities - from Karachi and Lahore to Skardu, Gilgit and Gwadar. See the city codes and the route on a map.",
                      15, 390, 4),
             65, 282, 15, th::muted);
    addLabel("Search local flights  \xE2\x86\x92", 65, 366, 17, th::sky, 300, true);

    addCard("kind_intl", 530, 140, 430, 270);
    addAccentTop(530, 140, 430, th::gold);
    {
        const float cx = 595, cy = 212;
        addCircle(cx, cy, 40, sf::Color(255, 255, 255, 0), th::gold, 3.f);
        addCircle(cx, cy, 40, sf::Color(255, 255, 255, 0), th::gold, 2.f, 0.45f);
        addRect(cx - 40, cy - 1, 80, 2, th::gold);
        addRect(cx - 34, cy - 20, 68, 2, th::gold);
        addRect(cx - 34, cy + 18, 68, 2, th::gold);
        addRect(cx - 1, cy - 40, 2, 80, th::gold);
    }
    addLabel("International", 650, 178, 28, th::white, 290, true);
    addLabel("Gulf, Europe, Asia, Americas, Australia", 650, 214, 16, th::gold, 290);
    addLabel(wrapText("Saudi Arabia, Dubai, Qatar, Oman, UAE, Iran, China, USA, UK, Germany, Australia, Canada, Italy and Japan.",
                      15, 390, 4),
             555, 282, 15, th::muted);
    addLabel("Search international flights  \xE2\x86\x92", 555, 366, 17, th::gold, 380, true);

    addPanel(40, 430, 920, 90);
    addLabel("Your bookings", 60, 438, 17, th::white, 300, true);
    addButton("my_bookings", "My bookings", 60, 466, 220, 42, th::gray);
    addButton("cancel_section", "Cancel ticket", 295, 466, 220, 42, th::darkRed);
    addLabel("View your tickets, crew details and boarding passes - or cancel a seat.", 540, 478, 14, th::muted, 400);
}

void App::buildSearch() {
    const bool local = kind_ == Kind::Local;
    const sf::Color accent = local ? th::sky : th::gold;
    addPanel(30, 70, 370, 360);
    addLabel(local ? "Local flights" : "International flights", 50, 80, 26, th::white, 330, true);
    addLabel(local ? "Within Pakistan" : "To and from Pakistan", 50, 112, 14, accent, 330);
    addBox(local ? "From (code or city, e.g. LHE)" : "From (e.g. LHE or Dubai)", 50, 140, 330, false, 30);
    addBox(local ? "To (code or city, e.g. ISB)" : "To (e.g. DXB or London)", 50, 195, 330, false, 30);
    addBox("Date (YYYY-MM-DD, optional)", 50, 250, 330, false, 10);
    addButton("search", "Search flights", 50, 308, 330, 44, th::blue);
    addButton("back_searchhome", "Back", 50, 362, 330, 34, th::slate);
    enterId_ = "search";

    // ---- popular routes (one click fills the boxes and searches)
    addPanel(30, 440, 370, 150);
    addLabel("Popular routes", 45, 448, 16, th::white, 300, true);
    const char* routes[2][6][2] = {
        {{"LHE", "ISB"}, {"KHI", "LHE"}, {"ISB", "KHI"}, {"LHE", "KHI"}, {"ISB", "PEW"}, {"KHI", "UET"}},
        {{"LHE", "DXB"}, {"KHI", "DXB"}, {"ISB", "JED"}, {"ISB", "LHR"}, {"LHE", "DOH"}, {"KHI", "JFK"}}};
    for (int i = 0; i < 6; ++i)
        addButton(std::string("route:") + routes[local ? 0 : 1][i][0] + ":" + routes[local ? 0 : 1][i][1],
                  std::string(routes[local ? 0 : 1][i][0]) + " \xE2\x86\x92 " + routes[local ? 0 : 1][i][1],
                  45.f + static_cast<float>(i % 3) * 116.f, 478.f + static_cast<float>(i / 3) * 46.f, 108, 38, th::gray);
    addLabel("One click fills the boxes and searches.", 45, 570, 12, th::muted, 330);

    // ---- route codes: every airport of this section, bright = flights available
    struct Entry {
        std::string code, name, country;
        bool on;
    };
    const std::vector<std::string> withFlights = db_.airportCodes();
    auto hasFlights = [&](const std::string& c) {
        return std::find(withFlights.begin(), withFlights.end(), c) != withFlights.end();
    };
    std::vector<Entry> list;
    for (const auto& c : cities::kCities)
        if (c.local == local) list.push_back({c.code, c.name, c.country, hasFlights(c.code)});
    std::sort(list.begin(), list.end(), [&](const Entry& a, const Entry& b) {
        return local ? a.name < b.name : (a.country != b.country ? a.country < b.country : a.name < b.name);
    });

    const size_t cols = 3, rows = (list.size() + cols - 1) / cols;
    addPanel(420, 70, 560, 84.f + static_cast<float>(rows) * 22.f + 14.f);
    addLabel("Route codes", 435, 78, 20, th::white, 300, true);
    addLabel("Type the code or the city name", 435, 104, 14, th::muted, 250);
    addLabel("Bright = flights available", 700, 104, 14, th::muted, 260);
    for (size_t i = 0; i < list.size(); ++i) {
        const float x = 435.f + static_cast<float>(i / rows) * 183.f;
        const float y = 132.f + static_cast<float>(i % rows) * 22.f;
        const Entry& e = list[i];
        addLabel(e.code, x, y, 14, e.on ? accent : sf::Color(95, 120, 165), 0.f, true);
        addLabel(local ? e.name : e.name + " (" + e.country + ")", x + 46.f, y, 14, e.on ? th::white : th::muted, 126.f);
    }
    addLabel(local ? "Tip: you can type a city name, for example Lahore or Rawalpindi."
                   : "Tip: flights run between Pakistan and the cities listed above.",
             435, 78.f + 84.f + static_cast<float>(rows) * 22.f + 20.f, 13, th::muted, 540);
}

void App::buildFlights() {
    addPanel(20, 55, 530, 585);
    addLabel("Available flights", 35, 62, 22, th::white, 330, true);
    addLabel(cities::label(routeFrom_) + "  \xE2\x86\x92  " + cities::label(routeTo_), 35, 90, 14, th::sky, 500);
    if (flights_.empty()) {
        addLabel("No flights found for that search.", 35, 130, 20, th::muted, 500);
        addLabel(wrapText("Try another date or another route. Flights are available from 23 November 2026 to 31 December 2027.", 15, 490, 3),
                 35, 165, 15, th::muted);
    }
    const size_t n = std::min<size_t>(flights_.size(), 8);
    for (size_t i = 0; i < n; ++i) {
        const Flight& f = flights_[i];
        const float y = 118.f + static_cast<float>(i) * 56.f;
        addCard("flight:" + std::to_string(i), 35, y, 500, 50, sf::Color(16, 34, 70, 225));
        addLabel(f.code + "   " + cities::nameOf(f.origin) + "  \xE2\x86\x92  " + cities::nameOf(f.destination), 48, y + 6, 15, th::white, 330, true);
        addLabel(money(f.price), 395, y + 6, 15, th::gold, 130, true);
        const int mins = ticketinfo::minutesBetween(f.departure, f.arrival);
        addLabel(f.departure + "  \xE2\x86\x92  " + util::timeOnly(f.arrival) + (mins ? "   |   " + util::duration(mins) : ""), 48, y + 28, 13,
                 th::muted, 480);
    }
    addButton("back_search", "Back", 35, 585, 120, 45, th::gray);

    // ---- route map + route facts (right)
    prepareRouteMap(routeFrom_, routeTo_);
    addPanel(560, 62, 420, 312);
    addLabel("Route map", 575, 68, 16, th::white, 200, true);
    const cities::City* a = cities::find(routeFrom_);
    const cities::City* b = cities::find(routeTo_);
    if (routeMap_.active) {
        addLabel(routeFrom_, routeMap_.from.x - 12.f, routeMap_.from.y + 9.f, 12, sf::Color(130, 240, 170), 0.f, true);
        addLabel(routeTo_, routeMap_.to.x - 12.f, routeMap_.to.y + 9.f, 12, th::gold, 0.f, true);
    } else {
        addLabel("Map pictures not found in assets/.", 575, 120, 14, th::muted, 380);
    }
    addPanel(560, 384, 420, 150);
    if (a && b) {
        const double km = cities::distanceKm(*a, *b);
        const int minutes = static_cast<int>(km / (a->local && b->local ? 720.0 : 800.0) * 60.0 + 40.0);
        addLabel(cities::nameOf(routeFrom_) + "  \xE2\x86\x92  " + cities::nameOf(routeTo_), 575, 392, 18, th::white, 390, true);
        addLabel("Distance: " + std::to_string(static_cast<long>(km + 0.5)) + " km", 575, 424, 15, th::muted, 390);
        addLabel("Approx. flight time: " + util::duration(minutes), 575, 446, 15, th::muted, 390);
        addLabel(std::string("Type: ") + (a->local && b->local ? "Local flight" : "International flight") + "   |   Flights found: " +
                     std::to_string(flights_.size()),
                 575, 468, 15, th::muted, 390);
        addLabel("Click a flight on the left to choose your seat.", 575, 500, 13, th::sky, 390);
    }
}

void App::buildSeats() {
    addPanel(20, 55, 960, 585);
    addLabel(selected_.code + "   " + cities::nameOf(selected_.origin) + " \xE2\x86\x92 " + cities::nameOf(selected_.destination) + "   " +
                 selected_.departure + "   |   " + money(selected_.price) + "   |   Choose your seat",
             30, 65, 20, th::white, 930, true);
    const int seats = std::min(selected_.totalSeats, 60);
    for (int i = 0; i < seats; ++i) {
        const int row = i / 6, col = i % 6;
        const std::string label = std::to_string(row + 1) + "ABCDEF"[col];
        const bool taken = booked_.count(label) > 0;
        const bool chosen = (label == selectedSeat_);
        const float x = 300.f + static_cast<float>(col) * 60.f + (col >= 3 ? 40.f : 0.f);
        const float y = 105.f + static_cast<float>(row) * 42.f;
        addButton(taken ? std::string("taken") : "seat:" + label, label, x, y, 52, 34,
                  taken ? th::red : (chosen ? th::green : th::gray));
    }
    addLabel("Gray = free", 760, 140, 18, th::muted, 200);
    addLabel("Red = taken", 760, 170, 18, th::muted, 200);
    addLabel("Green = yours", 760, 200, 18, th::muted, 200);
    if (!selectedSeat_.empty()) addLabel("Selected: " + selectedSeat_, 760, 250, 20, th::white, 200, true);
    addButton("to_flights", "Back", 50, 585, 120, 45, th::gray);
    addButton("seat_continue", "Continue", 830, 585, 140, 45, th::blue);
}

// Boarding pass in the style of the reference picture, with our airline name.
void App::buildTicket() {
    const Ticket& t = ticket_;
    const float ox = 27.f, oy = 98.f;  // top-left corner of the pass (945 x 304 units)
    const sf::Color grey(112, 124, 154), light(190, 205, 240), ink = th::navy, white = th::white;
    const bool cancelled = t.status == "CANCELLED";

    // label whose vertical CENTRE is at (x, cy) relative to the pass
    auto L = [&](const std::string& s, float x, float cy, unsigned size, sf::Color c, bool bold, float maxW) {
        addLabel(s, ox + x, oy + cy - static_cast<float>(size) * 0.62f, size, c, maxW, bold);
    };

    addLabel(t.status == "PAID" ? "Booking confirmed - your e-ticket" : "E-ticket", 30, 62, 20,
             t.status == "PAID" ? sf::Color(110, 230, 150) : th::white, 700, true);

    // ---- card, shadow, picture, bars
    addRect(ox + 4, oy + 5, 945, 304, sf::Color(0, 0, 0, 90));
    addRect(ox, oy, 945, 304, th::paper);
    if (artOk_) deco_.push_back(std::make_shared<ui::FlyingArt>(artTex_, sf::FloatRect({ox + 262, oy + 40}, {402.f, 242.f}), animClock_));
    addRect(ox, oy, 668, 38, th::navy);
    addPoly({{ox + 270, oy}, {ox + 281, oy}, {ox + 263, oy + 38}, {ox + 252, oy + 38}}, th::paper);
    addRect(ox, oy + 285, 945, 19, th::navy);
    for (float y = oy + 4; y < oy + 281; y += 14.f) addRect(ox + 667, y, 2, 8, sf::Color(70, 80, 120));  // perforation

    // ---- logo + airline name
    addCircle(ox + 30, oy + 19, 11, sf::Color::Transparent, white, 2.f);
    addCircle(ox + 30, oy + 19, 11, sf::Color::Transparent, white, 1.5f, 0.45f);
    addRect(ox + 19, oy + 18, 22, 2, white);
    addRect(ox + 29, oy + 8, 2, 22, white);
    L(ticketinfo::upper(cfg_.appName) + " AIRLINES", 52, 19, 17, white, true, 196);

    // ---- left barcode (vertical)
    {
        const auto w = ticketinfo::barcode(t.bookingId, 40);
        int total = 0;
        for (int v : w) total += v;
        const float unit = 180.f / static_cast<float>(total);
        float y = oy + 85;
        for (size_t i = 0; i < w.size(); ++i) {
            const float h = static_cast<float>(w[i]) * unit;
            if (i % 2 == 0) addRect(ox + 33, y, 42, h, sf::Color(17, 17, 17));
            y += h;
        }
    }

    // ---- left part: passenger, date, boarding time
    L("Passenger Name", 98, 91, 11, grey, false, 180);
    L(ticketinfo::upper(t.passenger.name), 98, 108, 17, ink, true, 180);
    L("Date", 98, 134, 11, grey, false, 95);
    L(ticketinfo::dateText(t.flight.departure), 98, 150, 16, ink, true, 96);
    L("Boarding Time", 202, 134, 11, grey, false, 82);
    L(ticketinfo::boardingTime(t.flight.departure), 202, 150, 16, ink, true, 82);

    // ---- navy panel: flight / gate / seat, from -> to
    addRect(ox + 98, oy + 168, 185, 97, th::navy);
    L("Flight", 113, 183, 11, light, false, 62);
    L(t.flight.code, 113, 199, 17, white, true, 62);
    L("Gate", 183, 183, 11, light, false, 42);
    L(ticketinfo::gate(t), 183, 199, 17, white, true, 42);
    L("Seat", 233, 183, 11, light, false, 46);
    L(t.seat, 233, 199, 17, white, true, 46);
    L("From", 113, 224, 11, light, false, 55);
    L(t.flight.origin, 113, 242, 19, white, true, 55);
    addArrow(ox + 172, oy + 242, 34, white);
    L("To", 236, 224, 11, light, false, 44);
    L(t.flight.destination, 236, 242, 19, white, true, 44);

    // ---- right stub
    addRect(ox + 710, oy + 14, 190, 40, th::paper, th::navy, 2.f);
    L("BOARDING PASS", 722, 34, 15, ink, true, 168);
    L("Passenger Name", 710, 77, 11, grey, false, 190);
    L(ticketinfo::upper(t.passenger.name), 710, 93, 15, ink, true, 190);
    addRect(ox + 710, oy + 118, 192, 50, th::navy);
    L("Flight", 722, 129, 10, light, false, 62);
    L(t.flight.code, 722, 148, 16, white, true, 64);
    L("Gate", 798, 129, 10, light, false, 40);
    L(ticketinfo::gate(t), 798, 148, 16, white, true, 40);
    L("Seat", 852, 129, 10, light, false, 40);
    L(t.seat, 852, 148, 16, white, true, 40);
    L("From", 710, 186, 11, grey, false, 60);
    L(t.flight.origin, 710, 203, 18, ink, true, 60);
    addArrow(ox + 772, oy + 203, 34, ink);
    L("To", 872, 186, 11, grey, false, 30);
    L(t.flight.destination, 872, 203, 18, ink, true, 40);
    {
        const auto w = ticketinfo::barcode(t.bookingId + 7, 46);
        int total = 0;
        for (int v : w) total += v;
        const float unit = 192.f / static_cast<float>(total);
        float x = ox + 710;
        for (size_t i = 0; i < w.size(); ++i) {
            const float wd = static_cast<float>(w[i]) * unit;
            if (i % 2 == 0) addRect(x, oy + 224, wd, 48, sf::Color(17, 17, 17));
            x += wd;
        }
    }

    if (cancelled) {
        addRect(ox + 292, oy + 122, 340, 84, sf::Color(255, 255, 255, 225), sf::Color(200, 40, 40), 4.f);
        L("CANCELLED", 312, 164, 42, sf::Color(200, 40, 40), true, 300);
    }

    // ---- summary under the pass
    addPanel(27, 410, 945, 78);
    addLabel("Booking #" + std::to_string(t.bookingId) + "   |   Status: " + t.status +
                 "   |   Payment ref: " + (t.paymentRef.empty() ? std::string("-") : t.paymentRef) +
                 "   |   Paid: " + money(t.amount),
             42, 419, 17, th::white, 915);
    addLabel(cities::label(t.flight.origin) + " \xE2\x86\x92 " + cities::label(t.flight.destination) + "   Departs " +
                 t.flight.departure + "   Arrives " + t.flight.arrival + "   CNIC " +
                 ticketinfo::maskedCnic(t.passenger.cnic),
             42, 450, 16, th::muted, 915);

    if (t.status == "PAID") {
        addButton("email_ticket", "Email ticket", 27, 500, 177, 45, th::green);
        addButton("crew_ticket", "Crew details", 219, 500, 177, 45, th::blue);
        addButton("cancel_this", "Cancel ticket", 411, 500, 177, 45, th::darkRed);
    }
    addButton("my_bookings", "My bookings", 603, 500, 177, 45, th::gray);
    addButton("to_searchhome", "New booking", 795, 500, 177, 45, th::slate);
}

// ------------------------------------------------------------------ my bookings / cancellation

void App::buildMyBookings() {
    addPanel(20, 55, 960, 585);
    addLabel("My bookings (click one to select)", 30, 62, 22, th::white, 600, true);
    if (myTickets_.empty()) addLabel("You have no bookings yet.", 30, 110, 20, th::muted, 600);
    for (size_t i = 0; i < myTickets_.size(); ++i) {
        const Ticket& t = myTickets_[i];
        addButton("ticket:" + std::to_string(i),
                  "#" + std::to_string(t.bookingId) + "   " + t.flight.code + "   " + t.flight.origin + " \xE2\x86\x92 " +
                      t.flight.destination + "   " + t.flight.departure + "   seat " + t.seat + "   [" + t.status + "]",
                  50, 100.f + static_cast<float>(i) * 50.f, 900, 42, static_cast<int>(i) == selTicket_ ? th::blue : th::gray);
    }
    addButton("to_searchhome", "Back", 50, 585, 120, 45, th::gray);
    if (myPage_ > 0) addButton("my_prev", "< Newer", 190, 585, 110, 45, th::gray);
    if (myMore_) addButton("my_next", "Older >", 310, 585, 110, 45, th::gray);
    addButton("view_ticket", "View ticket", 600, 585, 170, 45, th::blue);
    addButton("cancel_section", "Cancel tickets", 790, 585, 170, 45, th::darkRed);
}

void App::buildCancel() {
    addPanel(20, 55, 960, 585);
    addLabel("Cancel a ticket", 30, 62, 24, th::white, 600, true);
    addLabel("Pick the booking you want to cancel. Its seat becomes vacant again straight away, and you get a confirmation email.", 30,
             98, 15, th::muted, 920);
    if (cancelList_.empty()) addLabel("You have no active bookings to cancel.", 30, 145, 20, th::muted, 900);
    for (size_t i = 0; i < cancelList_.size(); ++i) {
        const Ticket& t = cancelList_[i];
        addButton("cancel_pick:" + std::to_string(i),
                  "#" + std::to_string(t.bookingId) + "   " + t.flight.code + "   " + t.flight.origin + " \xE2\x86\x92 " +
                      t.flight.destination + "   " + t.flight.departure + "   seat " + t.seat + "   " + money(t.amount) +
                      "   [" + t.status + "]",
                  50, 130.f + static_cast<float>(i) * 50.f, 900, 42, th::gray);
    }
    addButton("to_searchhome", "Back", 50, 585, 120, 45, th::gray);
    if (cancelPage_ > 0) addButton("cancel_prev", "< Previous", 190, 585, 130, 45, th::gray);
    if (cancelMore_) addButton("cancel_next", "Next >", 330, 585, 110, 45, th::gray);
}

void App::buildCancelConfirm() {
    const Ticket& t = cancelTarget_;
    addPanel(250, 65, 500, 450);
    addLabel("Confirm cancellation", 280, 78, 28, sf::Color(255, 130, 130), 440, true);
    const std::pair<const char*, std::string> rows[7] = {
        {"Booking", "#" + std::to_string(t.bookingId)},
        {"Flight", t.flight.code},
        {"Route", cities::label(t.flight.origin) + " \xE2\x86\x92 " + cities::label(t.flight.destination)},
        {"Departure", t.flight.departure},
        {"Passenger", t.passenger.name},
        {"Seat", t.seat + "  (will become vacant)"},
        {"Paid", money(t.amount)},
    };
    for (int i = 0; i < 7; ++i) {
        const float ry = 130.f + static_cast<float>(i) * 32.f;
        addLabel(rows[i].first, 280, ry, 16, th::muted, 100);
        addLabel(rows[i].second, 390, ry, 17, th::white, 330, i == 6);
    }
    addLabel(wrapText("Cancelling releases the seat immediately so another passenger can book it. Your payment is marked as "
                      "refunded in the system and a confirmation email is sent to you. This cannot be undone.",
                      15, 440, 4),
             280, 365, 15, th::muted);
    addButton("cancel_keep", "Keep booking", 280, 450, 200, 48, th::gray);
    addButton("cancel_confirm", "Confirm cancellation", 500, 450, 220, 48, th::red);
}

// ------------------------------------------------------------------ settings

void App::buildSettings() {
    addPanel(200, 70, 600, 430);
    addLabel("Settings", 230, 80, 30, th::white, 500, true);
    addLabel("Window mode", 230, 124, 20, th::muted, 300);
    const auto btn = [&](const std::string& id, const std::string& text, float x, DisplayMode m) {
        addButton(id, text, x, 154, 175, 42, mode_ == m ? th::blue : th::gray);
    };
    btn("mode:windowed", "Windowed", 230, DisplayMode::Windowed);
    btn("mode:maximized", "Fit to screen", 420, DisplayMode::Maximized);
    btn("mode:fullscreen", "Fullscreen", 610, DisplayMode::Fullscreen);
    addLabel(std::string("Current: ") + (mode_ == DisplayMode::Maximized ? "Fit to screen (maximized)"
                                          : mode_ == DisplayMode::Fullscreen ? "Fullscreen" : "Windowed"),
             230, 204, 15, th::sky, 540);
    addLabel(wrapText("The interface keeps its proportions and stays sharp at any size; the background photo is only cropped, "
                      "never stretched. F11 switches fullscreen. The program starts fitted to your screen.",
                      14, 540, 3),
             230, 230, 14, th::muted);

    addLabel("Sound effects", 230, 300, 20, th::muted, 300);
    addButton("toggle_sound", sfx_.enabled() ? "Sound: ON" : "Sound: OFF", 230, 330, 170, 40, sfx_.enabled() ? th::green : th::gray);
    addLabel("Soft sounds when you change section, click and finish an action.", 415, 341, 13, th::muted, 360);

    addLabel("Email", 230, 388, 20, th::muted, 300);
    addButton("test_email", "Send test email", 230, 418, 200, 40, th::gray);
    addLabel(wrapText(cfg_.mail.enabled ? "Sends a message to " + cfg_.mail.username + " to check the email settings."
                                        : "Email is turned off in config.json (email.enabled).",
                      13, 320, 2),
             445, 421, 13, th::muted);
    addButton("settings_back", "Back", 660, 450, 120, 38, th::gray);
}

// ------------------------------------------------------------------ list loaders

void App::openSeats() {
    booked_ = db_.bookedSeats(selected_.id);
    const std::string err = db_.lastError();
    go(Screen::Seats);
    if (!err.empty()) setStatus(err, true);
}

void App::openMyBookings() {
    myTickets_ = db_.userTickets(user_->id, false, myPage_ * 8, 9);
    std::string err = db_.lastError();
    if (myTickets_.empty() && myPage_ > 0 && err.empty()) {  // page vanished: go back to the first one
        myPage_ = 0;
        myTickets_ = db_.userTickets(user_->id, false, 0, 9);
        err = db_.lastError();
    }
    myMore_ = myTickets_.size() > 8;
    if (myMore_) myTickets_.resize(8);
    selTicket_ = -1;
    go(Screen::MyBookings);
    if (!err.empty()) setStatus(err, true);
}

void App::openCancel() {
    cancelList_ = db_.userTickets(user_->id, true, cancelPage_ * 8, 9);
    std::string err = db_.lastError();
    if (cancelList_.empty() && cancelPage_ > 0 && err.empty()) {
        cancelPage_ = 0;
        cancelList_ = db_.userTickets(user_->id, true, 0, 9);
        err = db_.lastError();
    }
    cancelMore_ = cancelList_.size() > 8;
    if (cancelMore_) cancelList_.resize(8);
    go(Screen::Cancel);
    if (!err.empty()) setStatus(err, true);
}
