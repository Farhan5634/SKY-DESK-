#include "Mailer.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <sstream>

#include <random>

#include "../models/Cities.hpp"
#include "../models/Lounge.hpp"
#include "../models/TicketInfo.hpp"

namespace {

struct Upload {
    std::string data;
    size_t pos = 0;
};

size_t readCb(char* ptr, size_t size, size_t nmemb, void* userp) {
    auto* u = static_cast<Upload*>(userp);
    const size_t room = size * nmemb, left = u->data.size() - u->pos;
    const size_t n = std::min(room, left);
    std::memcpy(ptr, u->data.data() + u->pos, n);
    u->pos += n;
    return n;
}

// Remove CR/LF so user-typed text can never inject extra mail headers.
std::string oneLine(std::string s) {
    s.erase(std::remove_if(s.begin(), s.end(), [](char c) { return c == '\r' || c == '\n'; }), s.end());
    return s;
}

std::string html(const std::string& s) {
    std::string o;
    for (char c : s) {
        switch (c) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            default: o += c;
        }
    }
    return o;
}

std::string money(double v) {
    std::ostringstream o;
    o << "Rs " << std::fixed << std::setprecision(0) << v;
    return o.str();
}

std::string rfc2822Now() {
    std::time_t t = std::time(nullptr);
    std::tm g{};
#ifdef _WIN32
    gmtime_s(&g, &t);
#else
    gmtime_r(&t, &g);
#endif
    char buf[64];
    std::strftime(buf, sizeof buf, "%a, %d %b %Y %H:%M:%S +0000", &g);
    return buf;
}

// MIME base64, 76 characters per line: avoids over-long lines and 8-bit text, both of which spam filters dislike.
std::string base64Lines(const std::string& in) {
    static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out, line;
    size_t i = 0;
    while (i < in.size()) {
        const unsigned a = static_cast<unsigned char>(in[i]);
        const unsigned b = i + 1 < in.size() ? static_cast<unsigned char>(in[i + 1]) : 0;
        const unsigned c = i + 2 < in.size() ? static_cast<unsigned char>(in[i + 2]) : 0;
        const unsigned n = (a << 16) | (b << 8) | c;
        line += tbl[(n >> 18) & 63];
        line += tbl[(n >> 12) & 63];
        line += i + 1 < in.size() ? tbl[(n >> 6) & 63] : '=';
        line += i + 2 < in.size() ? tbl[n & 63] : '=';
        i += 3;
        if (line.size() >= 76) {
            out += line + "\r\n";
            line.clear();
        }
    }
    if (!line.empty()) out += line + "\r\n";
    return out;
}

std::string randomHex(int n) {
    std::random_device rd;
    static const char* h = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < n; ++i) s += h[rd() % 16];
    return s;
}

std::string stripSpaces(std::string s) {  // Google shows App Passwords as "abcd efgh ijkl mnop"
    s.erase(std::remove_if(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c) != 0; }), s.end());
    return s;
}

// Plain-language explanation for the most common e-mail problems.
std::string describeCurlError(CURLcode rc, const char* detail) {
    std::string d = detail ? oneLine(detail) : "";
    if (d.size() > 70) d = d.substr(0, 70) + "...";
    const std::string tail = d.empty() ? "" : "  [" + d + "]";
    switch (rc) {
        case CURLE_LOGIN_DENIED:
            return "Email failed: the mail server refused the login. In config.json -> email use the sender's full Gmail "
                   "address and a 16-character App Password (Google Account > Security > App passwords)." + tail;
        case CURLE_COULDNT_RESOLVE_HOST:
        case CURLE_COULDNT_CONNECT:
            return "Email failed: cannot reach the mail server. Check your internet connection." + tail;
        case CURLE_OPERATION_TIMEDOUT:
            return "Email failed: the mail server did not answer in time. Try again." + tail;
        case CURLE_PEER_FAILED_VERIFICATION:
        case CURLE_SSL_CACERT_BADFILE:
        case CURLE_SSL_CONNECT_ERROR:
            return "Email failed: secure connection problem. Check that email.caBundle in config.json is an existing file." + tail;
        default:
            return std::string("Email failed: ") + curl_easy_strerror(rc) + tail;
    }
}

const char* kNavy = "#1b317c";
const char* kPaper = "#f8fbfe";

// Small "label over value" cell used on the boarding pass.
std::string cell(const std::string& label, const std::string& value, bool onNavy, const char* extra = "") {
    const char* lc = onNavy ? "#b9c8f0" : "#7a86a6";
    const char* vc = onNavy ? "#ffffff" : kNavy;
    return std::string("<td style=\"padding:6px 14px 6px 0;vertical-align:top;") + extra + "\">\r\n" +
           "<div style=\"font-size:11px;color:" + lc + ";\">" + html(label) + "</div>\r\n" +
           "<div style=\"font-size:18px;font-weight:bold;color:" + vc + ";\">" + html(value) + "</div>\r\n</td>\r\n";
}

// Barcode made of table cells (works in every e-mail program, needs no image).
std::string barcodeHtml(int seed) {
    std::string o = "<table cellpadding=\"0\" cellspacing=\"0\" style=\"border-collapse:collapse;\"><tr>\r\n";
    const auto w = ticketinfo::barcode(seed, 46);
    for (size_t i = 0; i < w.size(); ++i) {
        o += "<td width=\"" + std::to_string(w[i]) + "\" bgcolor=\"" + (i % 2 == 0 ? "#111111" : kPaper) +
             "\" style=\"width:" + std::to_string(w[i]) + "px;height:44px;font-size:0;line-height:0;\">&nbsp;</td>\r\n";
    }
    return o + "</tr></table>\r\n";
}

std::string pageStart(const std::string& appName, const std::string& tag) {
    return std::string("<html><body style=\"margin:0;background:#e9eefb;font-family:Segoe UI,Arial,sans-serif;\">\r\n") +
           "<table width=\"100%\" cellpadding=\"0\" cellspacing=\"0\"><tr><td align=\"center\" style=\"padding:22px 10px;\">\r\n" +
           "<table width=\"620\" cellpadding=\"0\" cellspacing=\"0\" style=\"background:" + kPaper +
           ";border:1px solid #cfd8ee;border-collapse:collapse;\">\r\n" +
           "<tr><td style=\"background:" + kNavy + ";color:#ffffff;padding:14px 20px;font-size:21px;font-weight:bold;\">" +
           html(ticketinfo::upper(appName)) + " AIRLINES</td>\r\n" +
           "<td align=\"right\" style=\"background:" + kNavy +
           ";color:#ffffff;padding:14px 20px;font-size:13px;letter-spacing:2px;\">" + html(tag) + "</td></tr>\r\n";
}

const char* kPageEnd = "</table>\r\n</td></tr></table>\r\n</body></html>\r\n";

}  // namespace

// ---------------------------------------------------------------- shared SMTP delivery

bool Mailer::deliver(const std::string& toEmail, const std::string& subject, const std::string& text,
                     const std::string& htmlBody, const std::string& appName, const std::string& boundaryTag,
                     std::string& error) const {
    if (!cfg_.enabled) {
        error = "Email is disabled in config.json.";
        return false;
    }
    const std::string user = stripSpaces(cfg_.username), pass = stripSpaces(cfg_.password);
    if (user.empty() || pass.empty() || cfg_.smtpUrl.empty()) {
        error = "Email settings are incomplete in config.json (email.username / password / smtpUrl).";
        return false;
    }
    if (pass == "YOUR_GMAIL_APP_PASSWORD" || user.find("your.sender") != std::string::npos) {
        error = "config.json still has the sample email settings: put your Gmail address and App Password in the email section.";
        return false;
    }
    if (toEmail.find('@') == std::string::npos) {
        error = "Customer email address is invalid.";
        return false;
    }

    const std::string to = oneLine(toEmail);
    const std::string from = oneLine(cfg_.fromName.empty() ? appName : cfg_.fromName);
    const std::string boundary = "=_skydesk_" + boundaryTag + "_boundary";

    std::string display = from;
    display.erase(std::remove(display.begin(), display.end(), '"'), display.end());
    const auto at = user.find('@');
    const std::string domain = at == std::string::npos ? "skydesk.local" : user.substr(at + 1);

    Upload up;
    up.data = "Date: " + rfc2822Now() + "\r\n" +
              "From: \"" + display + "\" <" + user + ">\r\n" +
              "To: <" + to + ">\r\n" +
              "Reply-To: <" + user + ">\r\n" +
              "Subject: " + oneLine(subject) + "\r\n" +
              "Message-ID: <" + randomHex(16) + "." + randomHex(8) + "@" + domain + ">\r\n" +
              "MIME-Version: 1.0\r\n" +
              "X-Mailer: " + oneLine(appName) + "\r\n" +
              "Content-Type: multipart/alternative; boundary=\"" + boundary + "\"\r\n\r\n" +
              "--" + boundary + "\r\n" +
              "Content-Type: text/plain; charset=UTF-8\r\n" +
              "Content-Transfer-Encoding: base64\r\n\r\n" + base64Lines(text) + "\r\n" +
              "--" + boundary + "\r\n" +
              "Content-Type: text/html; charset=UTF-8\r\n" +
              "Content-Transfer-Encoding: base64\r\n\r\n" + base64Lines(htmlBody) + "\r\n" +
              "--" + boundary + "--\r\n";

    CURL* c = curl_easy_init();
    if (!c) {
        error = "Could not initialise libcurl.";
        return false;
    }

    curl_slist* rcpt = curl_slist_append(nullptr, ("<" + to + ">").c_str());
    const std::string mailFrom = "<" + user + ">";
    char errbuf[CURL_ERROR_SIZE] = {0};

    curl_easy_setopt(c, CURLOPT_URL, cfg_.smtpUrl.c_str());
    curl_easy_setopt(c, CURLOPT_USERNAME, user.c_str());
    curl_easy_setopt(c, CURLOPT_PASSWORD, pass.c_str());
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(c, CURLOPT_MAIL_FROM, mailFrom.c_str());
    curl_easy_setopt(c, CURLOPT_MAIL_RCPT, rcpt);
    curl_easy_setopt(c, CURLOPT_READFUNCTION, readCb);
    curl_easy_setopt(c, CURLOPT_READDATA, &up);
    curl_easy_setopt(c, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);  // required when libcurl is used from a worker thread
    // smtp://host:587 needs STARTTLS; smtps://host:465 is TLS from the start
    if (cfg_.smtpUrl.rfind("smtp://", 0) == 0) curl_easy_setopt(c, CURLOPT_USE_SSL, static_cast<long>(CURLUSESSL_ALL));
    if (!cfg_.caBundle.empty()) curl_easy_setopt(c, CURLOPT_CAINFO, cfg_.caBundle.c_str());

    const CURLcode rc = curl_easy_perform(c);
    if (rc != CURLE_OK) error = describeCurlError(rc, errbuf);

    curl_slist_free_all(rcpt);
    curl_easy_cleanup(c);
    return rc == CURLE_OK;
}

// ---------------------------------------------------------------- e-ticket (boarding pass)

bool Mailer::sendTicket(const Ticket& t, const std::string& toEmail, const std::string& appName,
                        std::string& error) const {
    const std::string route = cities::label(t.flight.origin) + " -> " + cities::label(t.flight.destination);
    const std::string gate = ticketinfo::gate(t);
    const std::string boarding = ticketinfo::boardingTime(t.flight.departure);
    const std::string date = ticketinfo::dateText(t.flight.departure);
    const std::string ref = t.paymentRef.empty() ? "-" : t.paymentRef;

    // ---- plain text
    std::ostringstream text;
    text << "Dear " << t.passenger.name << ",\r\n\r\n"
         << "Your " << appName << " booking is confirmed. Here is your boarding pass.\r\n\r\n"
         << "Booking ID    : " << t.bookingId << "\r\n"
         << "Passenger     : " << t.passenger.name << "\r\n"
         << "CNIC          : " << ticketinfo::maskedCnic(t.passenger.cnic) << "\r\n"
         << "Flight        : " << t.flight.code << "\r\n"
         << "Route         : " << route << "\r\n"
         << "Date          : " << date << "\r\n"
         << "Departure     : " << t.flight.departure << "\r\n"
         << "Arrival       : " << t.flight.arrival << "\r\n"
         << "Boarding time : " << boarding << "\r\n"
         << "Gate          : " << gate << "\r\n"
         << "Seat          : " << t.seat << "\r\n"
         << "Status        : " << t.status << "\r\n"
         << "Payment ref   : " << ref << "\r\n"
         << "Amount paid   : " << money(t.amount) << "\r\n\r\n"
         << "Please carry your original CNIC to the airport and arrive 2 hours before departure.\r\n\r\n"
         << "Thank you for flying with " << appName << ".\r\n";

    // ---- HTML boarding pass
    std::string page = pageStart(appName, "BOARDING PASS");
    page += "<tr><td colspan=\"2\" style=\"padding:20px 20px 6px 20px;\">\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Passenger Name", ticketinfo::upper(t.passenger.name), false);
    page += "</tr></table>\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Date", date, false, "padding-right:34px;");
    page += cell("Boarding Time", boarding, false, "padding-right:34px;");
    page += cell("Departure", ticketinfo::departureTime(t.flight.departure), false);
    page += "</tr></table>\r\n";

    page += "<table cellpadding=\"0\" cellspacing=\"0\" width=\"100%\" style=\"margin-top:12px;background:";
    page += kNavy;
    page += ";\"><tr><td style=\"padding:12px 18px;\">\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Flight", t.flight.code, true, "padding-right:30px;");
    page += cell("Gate", gate, true, "padding-right:30px;");
    page += cell("Seat", t.seat, true);
    page += "</tr></table>\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("From", t.flight.origin + " - " + cities::nameOf(t.flight.origin), true, "padding-right:20px;");
    page += "<td style=\"color:#ffffff;font-size:26px;padding-right:20px;\">&#10132;</td>\r\n";
    page += cell("To", t.flight.destination + " - " + cities::nameOf(t.flight.destination), true);
    page += "</tr></table>\r\n</td></tr></table>\r\n";

    page += "<table cellpadding=\"0\" cellspacing=\"0\" style=\"margin-top:14px;\"><tr>\r\n";
    page += cell("Booking ID", "#" + std::to_string(t.bookingId), false, "padding-right:28px;");
    page += cell("Status", t.status, false, "padding-right:28px;");
    page += cell("Amount paid", money(t.amount), false);
    page += "</tr></table>\r\n";
    page += "<div style=\"font-size:12px;color:#7a86a6;margin-top:4px;\">Payment ref: " + html(ref) + " &nbsp;|&nbsp; CNIC: " +
            html(ticketinfo::maskedCnic(t.passenger.cnic)) + "</div>\r\n";
    page += "<div style=\"margin-top:16px;\">\r\n" + barcodeHtml(t.bookingId) + "</div>\r\n";
    page += "</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 20px;font-size:12px;\">Please carry your original CNIC and arrive 2 hours "
            "before departure. Thank you for flying with " + html(appName) + ".</td></tr>\r\n";
    page += kPageEnd;

    return deliver(toEmail, appName + " E-Ticket - Booking #" + std::to_string(t.bookingId) + " (" + t.flight.code + ")",
                   text.str(), page, appName, "t" + std::to_string(t.bookingId), error);
}

// ---------------------------------------------------------------- welcome e-mail

bool Mailer::sendWelcome(const std::string& name, const std::string& toEmail, const std::string& password,
                         const std::string& appName, std::string& error) const {
    std::ostringstream text;
    text << "Dear " << name << ",\r\n\r\n"
         << "Welcome to " << appName << "! Your account has been created.\r\n\r\n"
         << "Login email : " << toEmail << "\r\n";
    if (cfg_.sendPassword) text << "Password    : " << password << "\r\n";
    text << "\r\n";
    if (cfg_.sendPassword)
        text << "Please keep this e-mail private and do not share your password with anyone.\r\n\r\n";
    text << "You can now search flights, book seats and receive your boarding pass by e-mail.\r\n\r\n"
         << "Thank you for choosing " << appName << ".\r\n";

    std::string page = pageStart(appName, "WELCOME");
    page += "<tr><td colspan=\"2\" style=\"padding:22px 22px 8px 22px;color:#1b317c;font-size:16px;\">\r\n";
    page += "Dear <b>" + html(name) + "</b>,<br><br>Welcome aboard! Your account has been created.\r\n</td></tr>\r\n";
    page += "<tr><td colspan=\"2\" style=\"padding:6px 22px 14px 22px;\">\r\n";
    page += std::string("<table cellpadding=\"0\" cellspacing=\"0\" width=\"100%\" style=\"background:") + kNavy +
            ";\"><tr><td style=\"padding:12px 18px;\">\r\n<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Login email", toEmail, true, "padding-right:34px;");
    if (cfg_.sendPassword) page += cell("Password", password, true);
    page += "</tr></table>\r\n</td></tr></table>\r\n";
    if (cfg_.sendPassword)
        page += "<div style=\"font-size:12px;color:#a03a3a;margin-top:8px;\">Keep this e-mail private and do not share "
                "your password with anyone.</div>\r\n";
    page += "</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 22px;font-size:12px;\">Search flights, pick your seat and get your boarding pass "
            "by e-mail. Thank you for choosing " + html(appName) + ".</td></tr>\r\n";
    page += kPageEnd;

    return deliver(toEmail, "Welcome to " + appName + " - your account is ready", text.str(), page, appName,
                   "w" + std::to_string(std::time(nullptr)), error);
}

// ---------------------------------------------------------------- verification code

bool Mailer::sendVerificationCode(const std::string& name, const std::string& toEmail, const std::string& code,
                                  const std::string& appName, std::string& error) const {
    std::ostringstream text;
    text << "Dear " << name << ",\r\n\r\n"
         << "Your " << appName << " verification code is:  " << code << "\r\n\r\n"
         << "Enter it in the program to confirm this email address. The code is valid for 10 minutes.\r\n"
         << "If you did not try to create an account, you can ignore this email.\r\n";

    std::string page = pageStart(appName, "VERIFICATION");
    page += "<tr><td colspan=\"2\" style=\"padding:22px 22px 6px 22px;color:#1b317c;font-size:16px;\">\r\n";
    page += "Dear <b>" + html(name) + "</b>,<br><br>Use this code to confirm your email address:\r\n</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" align=\"center\" style=\"padding:10px 22px 18px 22px;\"><div style=\"display:inline-block;background:") +
            kNavy + ";color:#ffffff;font-size:36px;font-weight:bold;letter-spacing:10px;padding:14px 26px;\">" + html(code) +
            "</div></td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 22px;font-size:12px;\">The code is valid for 10 minutes. If you did not try to "
            "create an account, ignore this email.</td></tr>\r\n";
    page += kPageEnd;

    return deliver(toEmail, code + " is your " + appName + " verification code", text.str(), page, appName,
                   "v" + std::to_string(std::time(nullptr)), error);
}

// ---------------------------------------------------------------- test message

bool Mailer::sendTest(const std::string& toEmail, const std::string& appName, std::string& error) const {
    const std::string text = "This is a test message from " + appName + ".\r\nIf you can read it, e-mail sending works.\r\n";
    std::string page = pageStart(appName, "TEST");
    page += "<tr><td colspan=\"2\" style=\"padding:22px;color:#1b317c;font-size:16px;\">E-mail sending works. "
            "Verification codes, welcome messages and e-tickets will reach your customers.</td></tr>\r\n";
    page += kPageEnd;
    return deliver(toEmail, appName + " test email", text, page, appName, "x" + std::to_string(std::time(nullptr)), error);
}

// ---------------------------------------------------------------- cancellation

bool Mailer::sendCancellation(const Ticket& t, const std::string& toEmail, const std::string& appName,
                              std::string& error) const {
    const std::string route = cities::label(t.flight.origin) + " -> " + cities::label(t.flight.destination);
    std::ostringstream text;
    text << "Dear " << t.passenger.name << ",\r\n\r\n"
         << "Your booking has been cancelled and the seat is available again.\r\n\r\n"
         << "Booking ID : " << t.bookingId << "\r\n"
         << "Flight     : " << t.flight.code << "\r\n"
         << "Route      : " << route << "\r\n"
         << "Departure  : " << t.flight.departure << "\r\n"
         << "Seat       : " << t.seat << " (released)\r\n"
         << "Amount     : " << money(t.amount) << "\r\n\r\n"
         << "Your payment is recorded as refunded in our system.\r\n\r\n"
         << "Thank you for choosing " << appName << ". We hope to see you on board soon.\r\n";

    std::string page = pageStart(appName, "CANCELLATION");
    page += "<tr><td colspan=\"2\" style=\"padding:20px 22px 6px 22px;color:#1b317c;font-size:16px;\">\r\n";
    page += "Dear <b>" + html(t.passenger.name) + "</b>,<br><br>Your booking has been <b style=\"color:#b03030;\">cancelled</b>. "
            "The seat is available again.\r\n</td></tr>\r\n";
    page += "<tr><td colspan=\"2\" style=\"padding:6px 22px 14px 22px;\">\r\n";
    page += std::string("<table cellpadding=\"0\" cellspacing=\"0\" width=\"100%\" style=\"background:") + kNavy +
            ";\"><tr><td style=\"padding:12px 18px;\">\r\n<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Booking", "#" + std::to_string(t.bookingId), true, "padding-right:28px;");
    page += cell("Flight", t.flight.code, true, "padding-right:28px;");
    page += cell("Seat released", t.seat, true);
    page += "</tr></table>\r\n<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Route", route, true, "padding-right:28px;");
    page += cell("Departure", t.flight.departure, true);
    page += "</tr></table>\r\n</td></tr></table>\r\n";
    page += "<div style=\"font-size:12px;color:#7a86a6;margin-top:8px;\">Amount " + html(money(t.amount)) +
            " is recorded as refunded in our system.</div>\r\n</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 22px;font-size:12px;\">Thank you for choosing " + html(appName) +
            ". We hope to see you on board soon.</td></tr>\r\n";
    page += kPageEnd;
    return deliver(toEmail, appName + " booking cancelled - #" + std::to_string(t.bookingId) + " (" + t.flight.code + ")",
                   text.str(), page, appName, "c" + std::to_string(t.bookingId) + "_" + std::to_string(std::time(nullptr)), error);
}

// ---------------------------------------------------------------- lounge membership card

bool Mailer::sendLoungeCard(const std::string& name, const std::string& toEmail, const Membership& m,
                            const std::string& appName, std::string& error) const {
    const lounge::Plan& p = lounge::plan(m.tier);
    std::ostringstream text;
    text << "Dear " << name << ",\r\n\r\n"
         << "Welcome to the " << appName << " " << p.title << "! Your membership card:\r\n\r\n"
         << "Card number : " << m.card << "\r\n"
         << "Member      : " << name << "\r\n"
         << "Lounge      : " << p.title << " (" << (m.tier == "PREMIUM" ? "Premium" : "Normal") << ")\r\n"
         << "Valid from  : " << m.validFrom << "\r\n"
         << "Valid until : " << m.validUntil << "\r\n"
         << "Paid        : " << money(m.price) << "\r\n\r\n"
         << "Facilities:\r\n";
    for (const auto& f : p.facilities) text << "  - " << f.name << " (" << money(f.price) << " per visit)\r\n";
    text << "\r\nShow this card (or the card number) at the lounge entrance. Unlimited visits until the card expires.\r\n";

    const bool gold = m.tier == "PREMIUM";
    const char* accent = gold ? "#d8b04a" : "#c4cfe6";
    std::string page = pageStart(appName, "LOUNGE MEMBERSHIP");
    page += "<tr><td colspan=\"2\" style=\"padding:20px 22px 6px 22px;color:#1b317c;font-size:16px;\">\r\n";
    page += "Dear <b>" + html(name) + "</b>,<br><br>Welcome to the <b>" + html(p.title) + "</b>. Here is your membership card.\r\n</td></tr>\r\n";
    page += "<tr><td colspan=\"2\" align=\"center\" style=\"padding:6px 22px 14px 22px;\">\r\n";
    page += std::string("<table cellpadding=\"0\" cellspacing=\"0\" width=\"440\" style=\"background:") + kNavy +
            ";border-radius:12px;border-left:8px solid " + accent + ";\"><tr><td style=\"padding:16px 20px;\">\r\n";
    page += std::string("<div style=\"color:") + accent + ";font-size:12px;letter-spacing:3px;\">" + html(ticketinfo::upper(appName)) +
            " LOUNGE &middot; " + (gold ? "PREMIUM" : "NORMAL") + "</div>\r\n";
    page += "<div style=\"color:#ffffff;font-size:22px;letter-spacing:3px;font-weight:bold;margin:16px 0;\">" + html(m.card) + "</div>\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("Member", ticketinfo::upper(name), true, "padding-right:30px;");
    page += cell("Valid until", m.validUntil, true);
    page += "</tr></table>\r\n</td></tr></table>\r\n</td></tr>\r\n";
    page += "<tr><td colspan=\"2\" style=\"padding:4px 22px 14px 22px;color:#1b317c;font-size:14px;\"><b>Your facilities</b><br>\r\n";
    for (const auto& f : p.facilities) page += html(f.name) + " &mdash; " + html(money(f.price)) + " per visit<br>\r\n";
    page += "</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 22px;font-size:12px;\">Show this card at the lounge entrance. Unlimited visits until " +
            html(m.validUntil) + ".</td></tr>\r\n";
    page += kPageEnd;
    return deliver(toEmail, appName + " lounge membership card - " + p.title, text.str(), page, appName,
                   "l" + std::to_string(m.id) + "_" + std::to_string(std::time(nullptr)), error);
}

// ---------------------------------------------------------------- schedule change

bool Mailer::sendScheduleChange(const std::string& name, const std::string& toEmail, int bookingId, const std::string& seat,
                                const Flight& f, const std::string& oldDep, const std::string& oldArr,
                                const std::string& appName, std::string& error) const {
    const std::string route = cities::label(f.origin) + " -> " + cities::label(f.destination);
    std::ostringstream text;
    text << "Dear " << name << ",\r\n\r\n"
         << "The schedule of your flight has changed.\r\n\r\n"
         << "Booking ID : " << bookingId << " (seat " << seat << ")\r\n"
         << "Flight     : " << f.code << "  " << route << "\r\n"
         << "Old times  : departure " << oldDep << ", arrival " << oldArr << "\r\n"
         << "New times  : departure " << f.departure << ", arrival " << f.arrival << "\r\n\r\n"
         << "Your booking and seat remain valid. Please plan to arrive 2 hours before the NEW departure time.\r\n"
         << "If the new time does not suit you, you can cancel the booking in the program.\r\n\r\n"
         << "We apologise for the inconvenience.\r\n" << appName << "\r\n";

    std::string page = pageStart(appName, "SCHEDULE CHANGE");
    page += "<tr><td colspan=\"2\" style=\"padding:20px 22px 6px 22px;color:#1b317c;font-size:16px;\">\r\n";
    page += "Dear <b>" + html(name) + "</b>,<br><br>The schedule of your flight <b>" + html(f.code) + "</b> (" + html(route) +
            ") has changed.\r\n</td></tr>\r\n";
    page += "<tr><td colspan=\"2\" style=\"padding:6px 22px 10px 22px;\">\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\" width=\"100%\" style=\"background:#fdf1f1;border-left:6px solid #b03030;margin-bottom:8px;\"><tr><td style=\"padding:10px 16px;\">\r\n";
    page += "<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n" + cell("Old departure", oldDep, false, "padding-right:28px;") + cell("Old arrival", oldArr, false) + "</tr></table>\r\n</td></tr></table>\r\n";
    page += std::string("<table cellpadding=\"0\" cellspacing=\"0\" width=\"100%\" style=\"background:") + kNavy +
            ";\"><tr><td style=\"padding:10px 16px;\">\r\n<table cellpadding=\"0\" cellspacing=\"0\"><tr>\r\n";
    page += cell("New departure", f.departure, true, "padding-right:28px;") + cell("New arrival", f.arrival, true);
    page += "</tr></table>\r\n</td></tr></table>\r\n";
    page += "<div style=\"font-size:12px;color:#7a86a6;margin-top:8px;\">Booking #" + std::to_string(bookingId) + " &middot; seat " + html(seat) +
            " remains valid. Please arrive 2 hours before the new departure time.</div>\r\n</td></tr>\r\n";
    page += std::string("<tr><td colspan=\"2\" style=\"background:") + kNavy +
            ";color:#dfe6fb;padding:11px 22px;font-size:12px;\">We apologise for the inconvenience. If the new time does not suit "
            "you, you can cancel the booking in the program.</td></tr>\r\n";
    page += kPageEnd;
    return deliver(toEmail, appName + " flight " + f.code + " - new departure time", text.str(), page, appName,
                   "s" + std::to_string(bookingId) + "_" + std::to_string(std::time(nullptr)), error);
}
