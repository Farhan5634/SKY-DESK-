#include <algorithm>
#include <ctime>
#include <random>

#include "../models/Cities.hpp"
#include "../models/Lounge.hpp"
#include "../models/TicketInfo.hpp"
#include "App.hpp"
#include "Format.hpp"
#include "Theme.hpp"

namespace th = theme;
using util::money;

namespace {

std::string makeCardNumber(const std::string& tier) {
    std::random_device rd;
    std::string s = tier == "PREMIUM" ? "SDP" : "SDN";
    for (int g = 0; g < 3; ++g) {
        s += '-';
        for (int i = 0; i < 4; ++i) s += static_cast<char>('0' + rd() % 10);
    }
    return s;
}

}  // namespace

// ------------------------------------------------------------------ lounge membership

void App::openLounge() {
    membership_ = db_.activeMembership(user_->id);
    const std::string err = db_.lastError();
    go(Screen::LoungeHome);
    if (!err.empty()) setStatus(err, true);
}

void App::buildLoungeHome() {
    addLabel("Lounge membership", 30, 60, 26, th::white, 420, true);
    addLabel("Two lounges, two experiences - choose the one that suits your journey.", 30, 94, 15, th::muted, 600);

    if (membership_) {
        addPanel(560, 56, 410, 52);
        addLabel("Active: " + lounge::plan(membership_->tier).title + " until " + membership_->validUntil, 572, 72, 14, th::sky, 250, true);
        addButton("lounge_card", "View card", 830, 64, 130, 36, th::blue);
    }

    const float top = 114.f, h = 438.f, w = 455.f;
    const char* tiers[2] = {"NORMAL", "PREMIUM"};
    for (int c = 0; c < 2; ++c) {
        const std::string tier = tiers[c];
        const lounge::Plan& p = lounge::plan(tier);
        const bool gold = c == 1;
        const sf::Color accent = gold ? th::gold : th::silver;
        const float x = c == 0 ? 30.f : 515.f;
        addShadow(x, top, w, h, 10.f);
        addRound(x, top, w, h, 10.f, sf::Color(10, 24, 52, 228), sf::Color(accent.r, accent.g, accent.b, 150), 1.f);
        addAccentTop(x, top, w, accent);
        addLabel(p.title, x + 20, top + 12, 26, th::white, 300, true);
        addLabel(gold ? "PREMIUM" : "NORMAL", x + 340, top + 18, 14, accent, 100, true);
        addLabel(p.tagline, x + 20, top + 44, 14, accent, 410);
        addLabel(money(p.price), x + 20, top + 64, 28, th::gold, 250, true);
        addLabel("per year  |  unlimited visits", x + 20, top + 100, 13, th::muted, 410);
        addLabel("Facilities  (value per visit)", x + 20, top + 122, 15, th::white, 410, true);
        for (size_t i = 0; i < p.facilities.size(); ++i) {
            const float y = top + 148.f + static_cast<float>(i) * 21.f;
            if (i % 2 == 0) addRect(x + 12, y, w - 24, 20, sf::Color(255, 255, 255, 14));
            addLabel(p.facilities[i].name, x + 20, y + 2, 14, th::white, 320);
            addLabel(money(p.facilities[i].price), x + 345, y + 2, 14, th::gold, 100, true);
        }
        addLabel("Total value per visit: " + money(lounge::visitValue(p)), x + 20,
                 top + 148.f + static_cast<float>(p.facilities.size()) * 21.f + 6.f, 13, th::muted, 410);
        addButton(std::string("lounge_pick:") + tiers[c], "Choose " + p.title + "  -  " + money(p.price), x + 20, top + h - 54, w - 40, 42,
                  gold ? sf::Color(170, 130, 40) : th::blue);
    }
}

void App::buildLoungeBuy() {
    const lounge::Plan& p = lounge::plan(loungeTier_);
    const bool gold = loungeTier_ == "PREMIUM";
    addPanel(250, 70, 500, 450);
    addLabel("Join the " + p.title, 280, 82, 28, th::white, 440, true);
    addLabel(p.tagline, 280, 120, 15, gold ? th::gold : th::silver, 440);
    addLabel(money(p.price), 280, 150, 36, th::gold, 300, true);
    addLabel("for 12 months  |  unlimited visits", 280, 198, 14, th::muted, 440);
    addLabel(wrapText(std::to_string(p.facilities.size()) + " facilities including " + p.facilities[0].name + ", " +
                          p.facilities[1].name + " and " + p.facilities[2].name + ". Total value per visit: " +
                          money(lounge::visitValue(p)) + ".",
                      14, 440, 3),
             280, 226, 14, th::white);
    addBox("Easypaisa mobile account (03XXXXXXXXX)", 300, 316, 400, false, 11);
    addLabel(cfg_.mail.enabled && user_ ? "Your membership card will be emailed to " + user_->email
                                        : "Your membership card is shown on the next screen.",
             280, 372, 14, th::muted, 440);
    if (cfg_.pay.mode != "easypaisa") addLabel("TEST MODE: no real money is charged.", 280, 394, 14, th::muted, 440);
    addButton("lounge_back", "Back", 300, 450, 140, 45, th::gray);
    addButton("lounge_pay", "Pay " + money(p.price), 460, 450, 240, 45, th::green);
    enterId_ = "lounge_pay";
}

void App::buildLoungeCard() {
    if (!membership_) return;
    const Membership& m = *membership_;
    const lounge::Plan& p = lounge::plan(m.tier);
    const bool gold = m.tier == "PREMIUM";
    const sf::Color accent = gold ? th::gold : th::silver;
    const sf::Color base = gold ? sf::Color(44, 36, 16) : th::navy;
    const float x = 240, y = 95, w = 520, h = 300;
    const std::string holder = user_ ? user_->name : std::string();

    addLabel("Your lounge membership card", 240, 62, 20, th::white, 520, true);
    addRect(x + 5, y + 7, w, h, sf::Color(0, 0, 0, 100));
    addRect(x, y, w, h, base, accent, 2.f);
    addPoly({{x + 330, y}, {x + w, y}, {x + w, y + 190}}, sf::Color(accent.r, accent.g, accent.b, 38));
    addPoly({{x + 400, y + h}, {x + w, y + h}, {x + w, y + 120}}, sf::Color(accent.r, accent.g, accent.b, 28));
    addRect(x, y, 10, h, accent);

    // logo, airline name and tier
    addCircle(x + 48, y + 38, 14, sf::Color::Transparent, accent, 2.f);
    addCircle(x + 48, y + 38, 14, sf::Color::Transparent, accent, 1.5f, 0.45f);
    addRect(x + 34, y + 37, 28, 2, accent);
    addLabel(ticketinfo::upper(cfg_.appName) + " LOUNGE", x + 72, y + 26, 18, accent, 250, true);
    addLabel(gold ? "PREMIUM" : "NORMAL", x + w - 150, y + 28, 16, accent, 130, true);

    // chip + number
    addRect(x + 34, y + 92, 56, 42, th::gold, sf::Color(150, 110, 30), 1.f);
    for (int i = 0; i < 3; ++i) addRect(x + 34, y + 102 + static_cast<float>(i) * 11, 56, 1, sf::Color(150, 110, 30));
    addRect(x + 58, y + 92, 1, 42, sf::Color(150, 110, 30));
    addLabel(m.card, x + 34, y + 156, 28, th::white, 460, true);

    addLabel("MEMBER", x + 34, y + 214, 11, th::muted, 100);
    addLabel(ticketinfo::upper(holder), x + 34, y + 230, 18, th::white, 270, true);
    addLabel("VALID UNTIL", x + 340, y + 214, 11, th::muted, 120);
    addLabel(m.validUntil, x + 340, y + 230, 18, th::white, 150, true);
    addLabel(p.title + "  |  unlimited visits", x + 34, y + 268, 13, accent, 420);

    addLabel(wrapText("Includes: " + p.facilities[0].name + ", " + p.facilities[1].name + ", " + p.facilities[2].name + " and more.", 14, 520, 2),
             240, 410, 14, th::muted);
    addButton("lounge_email", "Email card", 240, 460, 200, 46, th::green);
    addButton("lounge_back", "Lounge home", 460, 460, 200, 46, th::gray);
}

void App::doLoungePay() {
    const std::string mobile = val(0);
    if (!util::allDigits(mobile) || mobile.size() != 11 || mobile.compare(0, 2, "03") != 0) {
        setStatus("Enter a valid Easypaisa number (03XXXXXXXXX).", true);
        return;
    }
    const lounge::Plan& p = lounge::plan(loungeTier_);

    PaymentRequest req;
    req.orderId = "LNG" + std::to_string(user_->id) + "-" + std::to_string(std::time(nullptr));
    req.amount = p.price;
    req.mobile = mobile;
    req.email = user_->email;
    const PaymentResult res = gateway_->pay(req);
    if (!res.success) {
        setStatus("Payment failed: " + res.message, true);
        return;
    }

    Membership m;
    bool saved = false;
    for (int attempt = 0; attempt < 8 && !saved; ++attempt) {
        saved = db_.createMembership(user_->id, loungeTier_, p.price, makeCardNumber(loungeTier_), m);
        if (!saved && db_.lastError() != "duplicate card number") break;
    }
    if (!saved) {
        setStatus("Paid, but saving the membership failed: " + db_.lastError(), true);
        return;
    }
    membership_ = m;
    go(Screen::LoungeCard);
    sfx_.play("success", 55.f);
    if (cfg_.mail.enabled) sendLoungeEmail();
}

void App::sendLoungeEmail() {
    if (!user_ || !membership_) return;
    if (!cfg_.mail.enabled) {
        setStatus("Email is turned off in config.json (email.enabled).", true);
        return;
    }
    const std::string to = user_->email, name = user_->name;
    const Membership m = *membership_;
    sendMailAsync([mc = cfg_.mail, app = cfg_.appName, name, to, m](std::string& err) { return Mailer(mc).sendLoungeCard(name, to, m, app, err); },
                  "Sending your membership card to " + to + " ...", "Membership card sent to " + to + ". Check your inbox.",
                  "Membership saved, but the email could not be sent.");
}

// ------------------------------------------------------------------ flight crew (fictional staff)

void App::openCrew(const Ticket& t) {
    crewFlight_ = t.flight;
    crew_ = db_.crewFor(t.flight.id);
    const std::string err = db_.lastError();
    go(Screen::Crew);
    if (!err.empty()) setStatus(err, true);
}

void App::buildCrew() {
    addPanel(20, 55, 960, 585);
    addLabel("Flight crew  -  " + crewFlight_.code + "   " + cities::nameOf(crewFlight_.origin) + " \xE2\x86\x92 " + cities::nameOf(crewFlight_.destination),
             35, 62, 22, th::white, 900, true);
    addLabel("Departure " + crewFlight_.departure + "   |   The crew members shown here are fictional.", 35, 92, 13, th::muted, 900);

    auto bySlot = [&](int slot) -> const CrewMember* {
        for (const auto& c : crew_)
            if (c.slot == slot) return &c;
        return nullptr;
    };
    auto avatar = [&](float cx, float cy, float r, const std::string& name, sf::Color color, unsigned size) {
        addCircle(cx, cy, r, color);
        addCircle(cx, cy, r, sf::Color::Transparent, sf::Color(255, 255, 255, 120), 2.f);
        const std::string ini = util::initials(name);
        const ui::Label probe(fontBold_, ini, size, sf::Vector2f(0.f, 0.f), th::white);
        addLabel(ini, cx - probe.bounds().size.x / 2.f, cy - static_cast<float>(size) * 0.62f, size, th::white, 0.f, true);
    };

    if (crew_.size() < 6) {
        addLabel("No crew data found. Run database/skydesk_schema.sql in MySQL Workbench.", 35, 130, 18, th::muted, 900);
    } else {
        // captain and first officer
        for (int slot = 1; slot <= 2; ++slot) {
            const CrewMember* c = bySlot(slot);
            if (!c) continue;
            const float x = slot == 1 ? 40.f : 520.f, y = 125.f;
            const sf::Color accent = slot == 1 ? th::gold : th::sky;
            addShadow(x, y, 440, 150, 8.f);
            addRound(x, y, 440, 150, 8.f, sf::Color(16, 34, 70, 238), sf::Color(accent.r, accent.g, accent.b, 160), 1.f);
            addAccentSide(x, y, 150, accent);
            avatar(x + 62, y + 75, 38, c->staff.name, slot == 1 ? sf::Color(170, 130, 40) : th::blue, 26);
            addLabel(slotTitle(slot), x + 118, y + 12, 13, accent, 300, true);
            addLabel(c->staff.name, x + 118, y + 32, 20, th::white, 310, true);
            addLabel(c->staff.rank, x + 118, y + 62, 15, th::muted, 310);
            addLabel("Experience: " + std::to_string(c->staff.years) + " years", x + 118, y + 88, 14, th::white, 310);
            addLabel("Licence: " + c->staff.license, x + 118, y + 108, 13, th::muted, 310);
            addLabel("Nationality: " + c->staff.nationality, x + 118, y + 126, 13, th::muted, 310);
        }
        addLabel("Cabin crew", 40, 292, 18, th::white, 300, true);
        for (int slot = 3; slot <= 6; ++slot) {
            const CrewMember* c = bySlot(slot);
            if (!c) continue;
            const int idx = slot - 3;
            const float x = idx % 2 == 0 ? 40.f : 520.f, y = 322.f + static_cast<float>(idx / 2) * 118.f;
            addShadow(x, y, 440, 106, 8.f);
            addRound(x, y, 440, 106, 8.f, sf::Color(16, 34, 70, 238), sf::Color(120, 180, 255, 70), 1.f);
            avatar(x + 46, y + 53, 28, c->staff.name, slot == 3 ? sf::Color(60, 140, 120) : sf::Color(70, 90, 150), 19);
            addLabel(slotTitle(slot), x + 92, y + 9, 12, slot == 3 ? th::gold : th::sky, 330, true);
            addLabel(c->staff.name, x + 92, y + 26, 17, th::white, 335, true);
            addLabel(c->staff.rank + "   |   " + std::to_string(c->staff.years) + " years", x + 92, y + 54, 14, th::muted, 335);
            addLabel(c->staff.license + "   |   " + c->staff.nationality, x + 92, y + 78, 12, th::muted, 335);
        }
    }
    addButton("crew_back", "Back to ticket", 35, 585, 170, 45, th::gray);
}
