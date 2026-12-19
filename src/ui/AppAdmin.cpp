#include <algorithm>

#include "../models/Cities.hpp"
#include "../models/TicketInfo.hpp"
#include "App.hpp"
#include "Format.hpp"
#include "Theme.hpp"

namespace th = theme;
using util::money;

// ------------------------------------------------------------------ admin login + dashboard

void App::buildAdminLogin() {
    addPanel(300, 90, 400, 320);
    addLabel("Admin login", 400, 108, 30, th::white, 280, true);
    addLabel("Authorised staff only.", 350, 148, 14, th::muted, 300);
    addBox("Username", 350, 180, 300, false, 30);
    addBox("Password", 350, 235, 300, true, 30);
    addButton("adm_login", "Login", 350, 305, 140, 45, sf::Color(205, 125, 45));
    addButton("to_home", "Back", 510, 305, 140, 45, th::gray);
    enterId_ = "adm_login";
}

void App::doAdminLogin() {
    if (util::trim(val(0)) == cfg_.admin.username && val(1) == cfg_.admin.password) {
        adminMode_ = true;
        user_.reset();  // an administrator session is separate from a customer session
        notices_.clear();
        openAdminHome();
        sfx_.play("success", 50.f);
    } else {
        setStatus("Wrong username or password.", true);
    }
}

void App::openAdminHome() {
    stats_ = db_.stats();
    const std::string err = db_.lastError();
    go(Screen::AdminHome);
    if (!err.empty()) setStatus(err, true);
}

void App::buildAdminHome() {
    const sf::Color orange(235, 145, 60);
    addLabel("Admin dashboard", 40, 62, 30, th::white, 500, true);

    struct Stat {
        int value;
        const char* label;
        sf::Color color;
    };
    const Stat stats[4] = {{stats_.bookings, "Booked tickets", th::blue},
                           {stats_.flightsBooked, "Flights with bookings", orange},
                           {stats_.staff, "Staff members", th::green},
                           {stats_.customers, "Customers", th::gold}};
    for (int i = 0; i < 4; ++i) {
        const float x = 40.f + static_cast<float>(i) * 230.f;
        addShadow(x, 112, 210, 92, 8.f);
        addRound(x, 112, 210, 92, 8.f, th::cardFill, sf::Color(stats[i].color.r, stats[i].color.g, stats[i].color.b, 150), 1.f);
        addAccentSide(x, 112, 92, stats[i].color);
        addLabel(std::to_string(stats[i].value), x + 22, 122, 34, th::white, 170, true);
        addLabel(stats[i].label, x + 22, 170, 14, th::muted, 175);
    }

    addCard("adm_tickets", 40, 232, 440, 220);
    addAccentTop(40, 232, 440, th::blue);
    addRect(70, 270, 74, 50, th::paper);  // small ticket icon
    addRect(70, 270, 74, 12, th::navy);
    addCircle(70, 300, 7, sf::Color(13, 28, 60));
    addCircle(144, 300, 7, sf::Color(13, 28, 60));
    addRect(80, 292, 36, 5, sf::Color(150, 160, 190));
    addLabel("Booked tickets", 165, 272, 24, th::white, 290, true);
    addLabel(wrapText("See every booked ticket by route. Open a flight to change its crew or its departure and landing times.", 15, 390, 3), 65,
             345, 15, th::muted);
    addLabel("Open  \xE2\x86\x92", 65, 415, 17, th::sky, 120, true);

    addCard("adm_staff", 520, 232, 440, 220);
    addAccentTop(520, 232, 440, th::green);
    for (int i = 0; i < 3; ++i) {  // three people
        const float cx = 560.f + static_cast<float>(i) * 34.f;
        addCircle(cx, 285, 12, th::green);
        addPoly({{cx - 15, 322}, {cx - 10, 301}, {cx + 10, 301}, {cx + 15, 322}}, th::green);
    }
    addLabel("Staff list", 670, 272, 24, th::white, 280, true);
    addLabel(wrapText("Pilots, first officers and cabin crew with their experience and licence numbers.", 15, 390, 3), 545, 345, 15, th::muted);
    addLabel("Open  \xE2\x86\x92", 545, 415, 17, th::green, 120, true);
}

// ------------------------------------------------------------------ booked tickets (routes only)

void App::openAdminTickets() {
    adminTickets_ = db_.allTickets(adminPage_ * 8, 9);
    std::string err = db_.lastError();
    if (adminTickets_.empty() && adminPage_ > 0 && err.empty()) {
        adminPage_ = 0;
        adminTickets_ = db_.allTickets(0, 9);
        err = db_.lastError();
    }
    adminMore_ = adminTickets_.size() > 8;
    if (adminMore_) adminTickets_.resize(8);
    go(Screen::AdminTickets);
    if (!err.empty()) setStatus(err, true);
}

void App::buildAdminTickets() {
    addPanel(20, 55, 960, 585);
    addLabel("Booked tickets", 35, 62, 24, th::white, 400, true);
    addLabel("Routes only - passenger details are not shown. Click a ticket to manage its flight.", 35, 96, 14, th::muted, 900);
    if (adminTickets_.empty()) addLabel("There are no booked tickets yet.", 35, 140, 20, th::muted, 600);
    for (size_t i = 0; i < adminTickets_.size(); ++i) {
        const Ticket& t = adminTickets_[i];
        const float y = 122.f + static_cast<float>(i) * 56.f;
        addCard("adm_ticket:" + std::to_string(i), 35, y, 930, 50, sf::Color(16, 34, 70, 225));
        addLabel("#" + std::to_string(t.bookingId) + "   " + t.flight.code + "   " + cities::label(t.flight.origin) + "  \xE2\x86\x92  " +
                     cities::label(t.flight.destination),
                 50, y + 6, 15, th::white, 700, true);
        addLabel(t.status, 850, y + 6, 14, t.status == "PAID" ? sf::Color(110, 230, 150) : th::gold, 100, true);
        addLabel(t.flight.departure + "  \xE2\x86\x92  " + util::timeOnly(t.flight.arrival) + "   |   seat " + t.seat, 50, y + 29, 13, th::muted, 880);
    }
    addButton("adm_home", "Back", 35, 585, 120, 45, th::gray);
    if (adminPage_ > 0) addButton("adm_prev", "< Previous", 175, 585, 130, 45, th::gray);
    if (adminMore_) addButton("adm_next", "Next >", 315, 585, 110, 45, th::gray);
}

// ------------------------------------------------------------------ one flight: crew + times

void App::openAdminFlight(int flightId) {
    const auto f = db_.getFlight(flightId);
    if (!f) {
        setStatus(db_.lastError(), true);
        return;
    }
    adminFlight_ = *f;
    adminCrew_ = db_.crewFor(flightId);
    std::string err = db_.lastError();
    adminBooked_ = static_cast<int>(db_.passengersOfFlight(flightId).size());
    go(Screen::AdminFlight);
    if (!err.empty()) setStatus(err, true);
}

void App::buildAdminFlight() {
    const Flight& f = adminFlight_;
    addPanel(20, 55, 960, 585);
    addLabel(f.code + "   " + cities::label(f.origin) + "  \xE2\x86\x92  " + cities::label(f.destination), 35, 62, 22, th::white, 900, true);
    addLabel("Departure " + f.departure + "   |   Arrival " + f.arrival + "   |   " + std::string(f.active ? "ACTIVE" : "HIDDEN FROM SEARCH") +
                 "   |   Booked passengers: " + std::to_string(adminBooked_),
             35, 94, 14, th::sky, 900);
    addLabel("Crew (assigned automatically - change any position)", 35, 126, 16, th::white, 700, true);

    for (int slot = 1; slot <= 6; ++slot) {
        const CrewMember* c = nullptr;
        for (const auto& m : adminCrew_)
            if (m.slot == slot) c = &m;
        const float y = 152.f + static_cast<float>(slot - 1) * 54.f;
        addRound(35, y, 930, 48, 7.f, sf::Color(16, 34, 70, 238), sf::Color(120, 180, 255, 60), 1.f);
        addLabel(slotTitle(slot), 50, y + 5, 12, slot <= 2 ? th::gold : th::sky, 150, true);
        if (c) {
            addLabel(c->staff.name, 50, y + 22, 16, th::white, 260, true);
            addLabel(c->staff.rank + "   |   " + std::to_string(c->staff.years) + " yrs   |   " + c->staff.license + "   |   " + c->staff.nationality, 330,
                     y + 16, 14, th::muted, 490);
        } else {
            addLabel("not assigned", 50, y + 22, 16, th::muted, 260);
        }
        addButton("adm_change:" + std::to_string(slot), "Change", 850, y + 7, 100, 34, th::slate);
    }
    addButton("adm_resched", "Change times", 35, 500, 200, 46, th::blue);
    addButton("adm_toggle", f.active ? "Hide flight" : "Activate flight", 250, 500, 200, 46, f.active ? th::gray : th::green);
    addLabel("Changing the times notifies every passenger by email and in the app.", 470, 514, 13, th::muted, 480);
    addButton("adm_tickets", "Back", 35, 585, 120, 45, th::gray);
}

void App::buildAdminReschedule() {
    const Flight& f = adminFlight_;
    addPanel(210, 70, 580, 430);
    addLabel("Change departure and landing time", 240, 82, 26, th::white, 520, true);
    addLabel(f.code + "   " + cities::label(f.origin) + "  \xE2\x86\x92  " + cities::label(f.destination), 240, 122, 15, th::sky, 520);
    addLabel("Current: departure " + f.departure + "   arrival " + f.arrival, 240, 146, 14, th::muted, 520);
    addLabel("New departure time", 240, 184, 13, th::muted, 300);
    addBox("YYYY-MM-DD HH:MM", 240, 204, 300, false, 16);
    addLabel("New landing (arrival) time", 240, 262, 13, th::muted, 300);
    addBox("YYYY-MM-DD HH:MM", 240, 282, 300, false, 16);
    boxes_[0].setValue(f.departure);
    boxes_[1].setValue(f.arrival);
    addLabel(wrapText("All passengers with a booking on this flight get an email and an in-app notification with the new times.", 14, 520, 3), 240, 346,
             14, th::muted);
    addButton("adm_flight_back", "Cancel", 240, 430, 140, 45, th::gray);
    addButton("adm_save", "Save and notify", 400, 430, 220, 45, th::green);
    enterId_ = "adm_save";
}

void App::doReschedule() {
    const std::string dep = util::trim(val(0)), arr = util::trim(val(1));
    if (!util::validDateTime(dep) || !util::validDateTime(arr)) {
        setStatus("Times must look like 2026-12-05 14:30.", true);
        return;
    }
    if (arr <= dep) {
        setStatus("The landing time must be after the departure time.", true);
        return;
    }
    const Flight old = adminFlight_;
    if (dep == old.departure && arr == old.arrival) {
        setStatus("Those are already the current times.", true);
        return;
    }
    if (!db_.rescheduleFlight(old.id, dep, arr)) {
        setStatus(db_.lastError(), true);
        return;
    }
    Flight updated = old;
    updated.departure = dep;
    updated.arrival = arr;

    const std::vector<Recipient> people = db_.passengersOfFlight(old.id);
    for (const auto& r : people) {
        db_.addNotice(r.userId, "Flight " + old.code + " (" + old.origin + " -> " + old.destination + ") was rescheduled. New departure " + dep +
                                    ", arrival " + arr + ". Booking #" + std::to_string(r.bookingId) + " (seat " + r.seat + ") remains valid.");
    }

    openAdminFlight(old.id);
    const std::string base = "Times changed for " + old.code + ". " + std::to_string(people.size()) + " passenger(s) notified in the app";
    if (cfg_.mail.enabled && !people.empty()) {
        sendMailAsync(
            [mc = cfg_.mail, app = cfg_.appName, people, updated, oldDep = old.departure, oldArr = old.arrival](std::string& err) {
                int failed = 0;
                std::string first;
                for (const auto& r : people) {
                    std::string e;
                    if (!Mailer(mc).sendScheduleChange(r.name, r.email, r.bookingId, r.seat, updated, oldDep, oldArr, app, e)) {
                        ++failed;
                        if (first.empty()) first = e;
                    }
                }
                if (failed) err = std::to_string(failed) + " of " + std::to_string(people.size()) + " emails failed. " + first;
                return failed == 0;
            },
            base + ". Sending emails ...", base + " and by email.", base + ", but");
    } else {
        success(base + (people.empty() ? " (no bookings on this flight)." : "."));
    }
}

// ------------------------------------------------------------------ staff list / crew picker

void App::openStaff(StaffMode mode, const std::string& role) {
    staffMode_ = mode;
    staffRole_ = role;
    staffList_ = db_.staffList(role, staffPage_ * 8, 9);
    std::string err = db_.lastError();
    if (staffList_.empty() && staffPage_ > 0 && err.empty()) {
        staffPage_ = 0;
        staffList_ = db_.staffList(role, 0, 9);
        err = db_.lastError();
    }
    staffMore_ = staffList_.size() > 8;
    if (staffMore_) staffList_.resize(8);
    go(Screen::AdminStaff);
    if (!err.empty()) setStatus(err, true);
}

void App::buildAdminStaff() {
    const bool pick = staffMode_ == StaffMode::Pick;
    addPanel(20, 55, 960, 585);
    if (pick) {
        addLabel("Choose the " + slotTitle(pickSlot_) + " for " + adminFlight_.code, 35, 62, 22, th::white, 900, true);
        addLabel("Click a staff member to assign them to this flight.", 35, 96, 14, th::muted, 900);
    } else {
        addLabel("Staff list", 35, 62, 24, th::white, 300, true);
        const struct {
            const char* id;
            const char* text;
            float x, w;
            const char* role;
        } filters[4] = {{"staff_f:ALL", "All", 470, 70, ""},
                        {"staff_f:PILOT", "Pilots", 548, 90, "PILOT"},
                        {"staff_f:COPILOT", "First officers", 646, 130, "COPILOT"},
                        {"staff_f:CREW", "Cabin crew", 784, 110, "CREW"}};
        for (const auto& f : filters) addButton(f.id, f.text, f.x, 62, f.w, 32, staffRole_ == f.role ? th::blue : th::gray);
        addLabel("Fictional staff of " + cfg_.appName + " Airlines.", 35, 96, 14, th::muted, 600);
    }
    if (staffList_.empty()) addLabel("No staff found. Run database/skydesk_schema.sql in MySQL Workbench.", 35, 140, 18, th::muted, 880);
    for (size_t i = 0; i < staffList_.size(); ++i) {
        const Staff& s = staffList_[i];
        const float y = 122.f + static_cast<float>(i) * 56.f;
        if (pick) addCard("staff_pick:" + std::to_string(i), 35, y, 930, 50, sf::Color(16, 34, 70, 225));
        else addRect(35, y, 930, 50, sf::Color(16, 34, 70, 225), sf::Color(120, 180, 255, 60), 1.f);
        const std::string tag = s.role == "PILOT" ? "Captain" : (s.role == "COPILOT" ? "First officer" : "Cabin crew");
        addLabel(s.name, 50, y + 6, 15, th::white, 520, true);
        addLabel(tag, 800, y + 6, 14, s.role == "PILOT" ? th::gold : (s.role == "COPILOT" ? th::sky : th::green), 150, true);
        addLabel(s.rank + "   |   " + std::to_string(s.years) + " years   |   " + s.license + "   |   " + s.nationality, 50, y + 29, 13, th::muted, 900);
    }
    addButton(pick ? "adm_flight_back" : "adm_home", "Back", 35, 585, 120, 45, th::gray);
    if (staffPage_ > 0) addButton("staff_prev", "< Previous", 175, 585, 130, 45, th::gray);
    if (staffMore_) addButton("staff_next", "Next >", 315, 585, 110, 45, th::gray);
}
