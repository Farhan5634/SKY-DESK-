#include <algorithm>
#include <random>

#include "../models/Cities.hpp"
#include "App.hpp"
#include "Format.hpp"
#include "Theme.hpp"
#include "WindowUtil.hpp"

namespace th = theme;
using util::money;

// ------------------------------------------------------------------ button dispatcher

void App::onClick(const std::string& id) {
    // ---- start screen: the three sections
    if (id == "home_admin") {
        if (adminMode_) openAdminHome();
        else go(Screen::AdminLogin);
    } else if (id == "home_booking") {
        if (user_) go(Screen::SearchHome);
        else {
            afterLogin_ = Screen::SearchHome;
            go(Screen::Login);
        }
    } else if (id == "home_lounge") {
        if (user_) openLounge();
        else {
            afterLogin_ = Screen::LoungeHome;
            go(Screen::Login);
        }
    } else if (id == "notices_clear") {
        if (user_) db_.clearNotices(user_->id);
        notices_.clear();
        go(Screen::Home);
    } else if (id == "to_home") {
        go(Screen::Home);
    } else if (id == "logout") {
        user_.reset();
        adminMode_ = false;
        notices_.clear();
        go(Screen::Home);
    }
    // ---- account
    else if (id == "login") doLogin();
    else if (id == "to_register") go(Screen::Register);
    else if (id == "register") doRegister();
    else if (id == "to_login") go(Screen::Login);
    else if (id == "verify") doVerify();
    else if (id == "resend_code") resendCode();
    else if (id == "verify_back") {
        pending_ = Pending{};
        go(Screen::Register);
    }
    // ---- settings
    else if (id == "to_settings") {
        settingsBack_ = screen_ == Screen::Settings ? settingsBack_ : screen_;
        go(Screen::Settings);
    } else if (id == "settings_back") {
        go(settingsBack_);
    } else if (id.rfind("mode:", 0) == 0) {
        const std::string m = id.substr(5);
        applyDisplayMode(m == "maximized" ? DisplayMode::Maximized : m == "fullscreen" ? DisplayMode::Fullscreen : DisplayMode::Windowed);
        go(Screen::Settings);
    } else if (id == "toggle_sound") {
        sfx_.setEnabled(!sfx_.enabled());
        saveSettings();
        go(Screen::Settings);
        sfx_.play("click", 50.f);
    } else if (id == "test_email") {
        doTestEmail();
    }
    // ---- booking: choose section, search
    else if (id == "kind_local" || id == "kind_intl") {
        kind_ = id == "kind_local" ? Kind::Local : Kind::International;
        go(Screen::Search);
    } else if (id == "back_searchhome" || id == "to_searchhome") {
        go(Screen::SearchHome);
    } else if (id == "search") {
        doSearch(val(0), val(1), val(2));
    } else if (id.rfind("route:", 0) == 0) {
        const auto p2 = id.find(':', 6);
        const std::string a = id.substr(6, p2 - 6), b = id.substr(p2 + 1);
        if (boxes_.size() >= 2) {
            boxes_[0].setValue(a);
            boxes_[1].setValue(b);
        }
        doSearch(a, b, val(2));
    } else if (id == "back_search") {
        go(Screen::Search);
    } else if (id.rfind("flight:", 0) == 0) {
        selected_ = flights_.at(static_cast<size_t>(std::stoi(id.substr(7))));
        selectedSeat_.clear();
        openSeats();
    } else if (id == "taken") {
        setStatus("That seat is already taken.", true);
    } else if (id.rfind("seat:", 0) == 0) {
        selectedSeat_ = id.substr(5);
        go(Screen::Seats);
    } else if (id == "seat_continue") {
        if (selectedSeat_.empty()) setStatus("Please choose a seat first.", true);
        else go(Screen::Passenger);
    } else if (id == "to_flights") {
        go(Screen::Flights);
    } else if (id == "to_seats") {
        go(Screen::Seats);
    } else if (id == "to_payment") {
        const std::string name = util::trim(val(0)), cnic = val(1), phone = val(2);
        if (name.size() < 2) setStatus("Please enter the passenger name.", true);
        else if (!util::allDigits(cnic) || cnic.size() != 13) setStatus("CNIC must be exactly 13 digits.", true);
        else if (!util::allDigits(phone) || phone.size() != 11 || phone.compare(0, 2, "03") != 0)
            setStatus("Phone must look like 03XXXXXXXXX.", true);
        else {
            passenger_ = {name, cnic, phone};
            go(Screen::Payment);
        }
    } else if (id == "to_passenger") {
        go(Screen::Passenger);
    } else if (id == "pay") {
        doPay();
    }
    // ---- tickets
    else if (id == "email_ticket") {
        if (!cfg_.mail.enabled) setStatus("Email is turned off in config.json (email.enabled).", true);
        else sendTicketEmail(ticket_);
    } else if (id == "crew_ticket") {
        openCrew(ticket_);
    } else if (id == "crew_back") {
        go(Screen::Ticket);
    } else if (id == "my_bookings") {
        myPage_ = 0;
        openMyBookings();
    } else if (id == "my_prev") {
        myPage_ = std::max(0, myPage_ - 1);
        openMyBookings();
    } else if (id == "my_next") {
        ++myPage_;
        openMyBookings();
    } else if (id.rfind("ticket:", 0) == 0) {
        selTicket_ = std::stoi(id.substr(7));
        go(Screen::MyBookings);
    } else if (id == "view_ticket") {
        if (selTicket_ < 0) setStatus("Select a booking first.", true);
        else {
            ticket_ = myTickets_.at(static_cast<size_t>(selTicket_));
            go(Screen::Ticket);
        }
    }
    // ---- cancellation
    else if (id == "cancel_section") {
        cancelPage_ = 0;
        openCancel();
    } else if (id == "cancel_prev") {
        cancelPage_ = std::max(0, cancelPage_ - 1);
        openCancel();
    } else if (id == "cancel_next") {
        ++cancelPage_;
        openCancel();
    } else if (id.rfind("cancel_pick:", 0) == 0) {
        cancelTarget_ = cancelList_.at(static_cast<size_t>(std::stoi(id.substr(12))));
        cancelFrom_ = Screen::Cancel;
        go(Screen::CancelConfirm);
    } else if (id == "cancel_this") {
        cancelTarget_ = ticket_;
        cancelFrom_ = Screen::Ticket;
        go(Screen::CancelConfirm);
    } else if (id == "cancel_keep") {
        go(cancelFrom_);
    } else if (id == "cancel_confirm") {
        doCancel();
    }
    // ---- lounge
    else if (id.rfind("lounge_pick:", 0) == 0) {
        if (membership_) {
            setStatus("You already have an active membership until " + membership_->validUntil + ".", true);
        } else {
            loungeTier_ = id.substr(12);
            go(Screen::LoungeBuy);
        }
    } else if (id == "lounge_pay") {
        doLoungePay();
    } else if (id == "lounge_back") {
        openLounge();
    } else if (id == "lounge_card") {
        go(Screen::LoungeCard);
    } else if (id == "lounge_email") {
        sendLoungeEmail();
    }
    // ---- administrator
    else if (id == "adm_login") doAdminLogin();
    else if (id == "adm_home") openAdminHome();
    else if (id == "adm_tickets") {
        adminPage_ = 0;
        openAdminTickets();
    } else if (id == "adm_prev") {
        adminPage_ = std::max(0, adminPage_ - 1);
        openAdminTickets();
    } else if (id == "adm_next") {
        ++adminPage_;
        openAdminTickets();
    } else if (id.rfind("adm_ticket:", 0) == 0) {
        openAdminFlight(adminTickets_.at(static_cast<size_t>(std::stoi(id.substr(11)))).flight.id);
    } else if (id == "adm_flight_back") {
        openAdminFlight(adminFlight_.id);
    } else if (id.rfind("adm_change:", 0) == 0) {
        pickSlot_ = std::stoi(id.substr(11));
        staffPage_ = 0;
        openStaff(StaffMode::Pick, slotRole(pickSlot_));
    } else if (id == "adm_resched") {
        go(Screen::AdminReschedule);
    } else if (id == "adm_save") {
        doReschedule();
    } else if (id == "adm_toggle") {
        if (db_.setFlightActive(adminFlight_.id, !adminFlight_.active)) {
            const bool nowActive = !adminFlight_.active;
            openAdminFlight(adminFlight_.id);
            success(std::string("Flight ") + adminFlight_.code + (nowActive ? " is active again." : " is now hidden from search."));
        } else {
            setStatus(db_.lastError(), true);
        }
    } else if (id == "adm_staff") {
        staffPage_ = 0;
        openStaff(StaffMode::View, "");
    } else if (id.rfind("staff_f:", 0) == 0) {
        staffPage_ = 0;
        const std::string r = id.substr(8);
        openStaff(StaffMode::View, r == "ALL" ? "" : r);
    } else if (id == "staff_prev") {
        staffPage_ = std::max(0, staffPage_ - 1);
        openStaff(staffMode_, staffRole_);
    } else if (id == "staff_next") {
        ++staffPage_;
        openStaff(staffMode_, staffRole_);
    } else if (id.rfind("staff_pick:", 0) == 0) {
        const Staff& s = staffList_.at(static_cast<size_t>(std::stoi(id.substr(11))));
        if (db_.setCrew(adminFlight_.id, pickSlot_, s.id)) {
            const std::string msg = s.name + " is now " + slotTitle(pickSlot_) + " on " + adminFlight_.code + ".";
            openAdminFlight(adminFlight_.id);
            success(msg);
        } else {
            setStatus(db_.lastError(), true);
        }
    }
}

void App::enterAfterLogin() {
    loadNotices();
    if (afterLogin_ == Screen::LoungeHome) openLounge();
    else go(afterLogin_ == Screen::Login ? Screen::Home : afterLogin_);
}

void App::loadNotices() {
    notices_.clear();
    if (user_) notices_ = db_.unreadNotices(user_->id, 3);
}

// ------------------------------------------------------------------ account

void App::doLogin() {
    const std::string email = util::trim(val(0)), pass = val(1);
    if (email.empty() || pass.empty()) {
        setStatus("Enter your email and password.", true);
        return;
    }
    auto u = db_.login(email, pass);
    if (!u) {
        setStatus(db_.lastError().empty() ? "Invalid email or password. New here? Click Register." : db_.lastError(), true);
        return;
    }
    user_ = *u;
    enterAfterLogin();
}

void App::doRegister() {
    const std::string name = util::trim(val(0)), email = util::trim(val(1)), pass = val(2);
    if (name.size() < 2) {
        setStatus("Please enter your full name.", true);
        return;
    }
    if (!util::validEmail(email)) {
        setStatus("Enter a valid email address (for example name@gmail.com).", true);
        return;
    }
    if (pass.size() < 6) {
        setStatus("Password must be at least 6 characters.", true);
        return;
    }
    // one account per email: refuse early, before any code is sent
    if (db_.emailRegistered(email)) {
        setStatus("That email is already registered. Please log in instead.", true);
        return;
    }
    if (!db_.lastError().empty()) {
        setStatus(db_.lastError(), true);
        return;
    }

    pending_ = Pending{};
    pending_.active = true;
    pending_.name = name;
    pending_.email = email;
    pending_.password = pass;

    if (!cfg_.mail.enabled) {  // e-mail is switched off, so there is no way to send a code
        finishRegistration();
        return;
    }
    go(Screen::Verify);
    sendVerificationCode();
}

// Sends a fresh 6-digit code (valid 10 minutes, 5 tries) to the address typed during registration.
void App::sendVerificationCode() {
    std::random_device rd;
    pending_.code = std::to_string(std::uniform_int_distribution<int>(100000, 999999)(rd));
    pending_.expires = std::chrono::steady_clock::now() + std::chrono::minutes(10);
    pending_.lastSent = std::chrono::steady_clock::now();
    pending_.attempts = 0;
    sendMailAsync(
        [mc = cfg_.mail, app = cfg_.appName, name = pending_.name, email = pending_.email,
         code = pending_.code](std::string& err) { return Mailer(mc).sendVerificationCode(name, email, code, app, err); },
        "Sending a verification code to " + pending_.email + " ...",
        "Code sent to " + pending_.email + ". Enter it below (check Spam too).", "Could not send the verification code.");
}

void App::resendCode() {
    if (!pending_.active) return;
    const auto since =
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - pending_.lastSent).count();
    if (since < 30) {
        setStatus("Please wait " + std::to_string(30 - since) + " more seconds before asking for a new code.", true);
        return;
    }
    sendVerificationCode();
}

void App::doVerify() {
    if (!pending_.active) {
        go(Screen::Register);
        return;
    }
    const std::string entered = util::trim(val(0));
    if (entered.empty()) {
        setStatus("Enter the 6-digit code from your email.", true);
        return;
    }
    if (std::chrono::steady_clock::now() > pending_.expires) {
        setStatus("This code has expired. Click Resend code.", true);
        return;
    }
    if (pending_.attempts >= 5) {
        setStatus("Too many wrong tries. Click Resend code to get a new one.", true);
        return;
    }
    if (entered != pending_.code) {
        ++pending_.attempts;
        setStatus("Wrong code. " + std::to_string(5 - pending_.attempts) + " tries left.", true);
        return;
    }
    finishRegistration();  // address confirmed
}

// Creates the account (called after the code was confirmed) and e-mails the welcome message.
void App::finishRegistration() {
    const Pending p = pending_;
    if (!db_.registerUser(p.name, p.email, p.password)) {
        setStatus(db_.lastError(), true);
        return;
    }
    pending_ = Pending{};

    go(Screen::Login);
    if (boxes_.size() > 1) {  // pre-fill the email, cursor goes to the password box
        boxes_[0].setValue(p.email);
        boxes_[0].setFocus(false);
        boxes_[1].setFocus(true);
    }
    if (cfg_.mail.enabled) {
        sendMailAsync(
            [mc = cfg_.mail, app = cfg_.appName, name = p.name, email = p.email, pass = p.password](std::string& err) {
                return Mailer(mc).sendWelcome(name, email, pass, app, err);
            },
            "Email confirmed. Sending your welcome message to " + p.email + " ...",
            "Account created and email confirmed. A welcome message was sent to " + p.email + ". Please log in.",
            "Account created, but the welcome email could not be sent.");
    } else {
        success("Account created. Please log in.");
    }
}

// ------------------------------------------------------------------ search / pay / cancel

void App::doSearch(const std::string& fromText, const std::string& toText, const std::string& dateText) {
    // accepts "lhe", "Lahore", "Rawalpindi" or "New York" and turns it into the airport code
    const std::string from = cities::resolve(fromText), to = cities::resolve(toText), date = util::trim(dateText);
    if (from.empty() || to.empty()) {
        setStatus("Enter both airport codes or city names (see the list on the right).", true);
        return;
    }
    if (from == to) {
        setStatus("From and To must be different cities.", true);
        return;
    }
    if (!date.empty() && !util::validDate(date)) {
        setStatus("Date must look like 2026-12-05 (or leave it empty).", true);
        return;
    }
    const bool fromLocal = cities::isLocal(from), toLocal = cities::isLocal(to);
    if (kind_ == Kind::Local && !(fromLocal && toLocal)) {
        setStatus("Local flights run between two cities in Pakistan. For other countries use the International section.", true);
        return;
    }
    if (kind_ == Kind::International) {
        if (fromLocal && toLocal) {
            setStatus("Both cities are in Pakistan - please use the Local flights section.", true);
            return;
        }
        if (cities::isInternational(from) && cities::isInternational(to)) {
            setStatus("International flights run between Pakistan and another country. Choose a Pakistani city as From or To.", true);
            return;
        }
    }
    routeFrom_ = from;
    routeTo_ = to;
    flights_ = db_.searchFlights(from, to, date);
    const std::string err = db_.lastError();
    go(Screen::Flights);
    if (!err.empty()) setStatus(err, true);
}

void App::doPay() {
    const std::string mobile = val(0);
    if (!util::allDigits(mobile) || mobile.size() != 11 || mobile.compare(0, 2, "03") != 0) {
        setStatus("Enter a valid Easypaisa number (03XXXXXXXXX).", true);
        return;
    }

    // 1) Reserve the seat (status PENDING). The UNIQUE key prevents double booking.
    const int bookingId = db_.createBooking(user_->id, selected_, selectedSeat_, passenger_);
    if (bookingId < 0) {
        const std::string err = db_.lastError();
        selectedSeat_.clear();
        openSeats();
        setStatus(err, true);
        return;
    }

    // 2) Charge. NOTE: this call blocks the window while waiting for the network.
    PaymentRequest req;
    req.orderId = "AIR" + std::to_string(bookingId);
    req.amount = selected_.price;
    req.mobile = mobile;
    req.email = user_->email;
    const PaymentResult res = gateway_->pay(req);

    // 3) Mark as paid only after confirmed success; otherwise release the seat.
    if (res.success) {
        if (!db_.markPaid(bookingId, res.transactionId, gateway_->name(), selected_.price)) {
            setStatus("Paid, but saving failed: " + db_.lastError() + "  (quote booking #" + std::to_string(bookingId) + " to support)",
                      true);
            return;
        }
        const auto t = db_.getTicket(bookingId);
        if (t) ticket_ = *t;
        db_.crewFor(selected_.id);  // the crew is assigned automatically as soon as a flight has a booking
        go(Screen::Ticket);
        sfx_.play("success", 55.f);
        if (t && cfg_.mail.enabled) sendTicketEmail(ticket_);  // ticket details go to the customer's email
    } else {
        db_.cancelBooking(bookingId, user_->id);
        setStatus("Payment failed: " + res.message, true);
    }
}

void App::doCancel() {
    const Ticket t = cancelTarget_;
    if (!db_.cancelBooking(t.bookingId, user_->id)) {
        setStatus(db_.lastError(), true);
        return;
    }
    // the seat is free again for everybody (bookings.seat_no is set to NULL)
    const std::string msg = "Booking #" + std::to_string(t.bookingId) + " cancelled. Seat " + t.seat + " on " + t.flight.code +
                            " is vacant again.";
    cancelPage_ = 0;
    openCancel();
    if (cfg_.mail.enabled && user_) {
        const std::string to = user_->email;
        sendMailAsync([mc = cfg_.mail, app = cfg_.appName, t, to](std::string& err) { return Mailer(mc).sendCancellation(t, to, app, err); },
                      msg + " Sending a confirmation email ...", msg + " A confirmation email was sent to " + to + ".",
                      msg + " (The confirmation email could not be sent.)");
    } else {
        success(msg);
    }
}

// ------------------------------------------------------------------ email

void App::sendMailAsync(std::function<bool(std::string&)> job, const std::string& sending, const std::string& ok,
                        const std::string& failPrefix) {
    auto st = std::make_shared<MailState>();
    st->state = 1;
    st->okText = ok;
    st->failPrefix = failPrefix;
    mail_ = st;
    shownMail_ = 1;
    setStatus(sending, false);

    // Everything the thread needs is copied, so it stays valid even if the user changes screen.
    std::thread([st, job = std::move(job)]() {
        std::string err;
        const bool good = job(err);
        {
            std::lock_guard<std::mutex> lock(st->m);
            st->error = err;
        }
        st->state = good ? 2 : 3;
    }).detach();
}

void App::sendTicketEmail(const Ticket& t) {
    if (!user_) return;
    const std::string to = user_->email;
    sendMailAsync([mc = cfg_.mail, app = cfg_.appName, t, to](std::string& err) { return Mailer(mc).sendTicket(t, to, app, err); },
                  "Sending your e-ticket to " + to + " ...", "E-ticket sent to " + to + ". Check your inbox.",
                  "Booking saved, but the email could not be sent.");
}

void App::doTestEmail() {
    if (!cfg_.mail.enabled) {
        setStatus("Email is turned off in config.json (email.enabled).", true);
        return;
    }
    const std::string to = cfg_.mail.username;
    sendMailAsync([mc = cfg_.mail, app = cfg_.appName, to](std::string& err) { return Mailer(mc).sendTest(to, app, err); },
                  "Sending a test email to " + to + " ...", "Test email sent to " + to + ". Check that inbox (and Spam).",
                  "Test email failed.");
}

void App::pollMail() {
    const int s = mail_->state;
    if (s == shownMail_) return;
    shownMail_ = s;
    if (s == 2) {
        success(mail_->okText);
    } else if (s == 3) {
        std::string err;
        {
            std::lock_guard<std::mutex> lock(mail_->m);
            err = mail_->error;
        }
        setStatus(mail_->failPrefix + " " + err, true);
    }
}
