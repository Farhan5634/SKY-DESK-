#pragma once

#include <string>
#include <utility>

#include "../models/Models.hpp"

// Email settings, read from the "email" section of config.json.
struct MailConfig {
    bool enabled = false;
    bool sendPassword = false;  // include the chosen password in the welcome e-mail (see README)
    std::string smtpUrl;       // smtps://smtp.gmail.com:465  or  smtp://host:587
    std::string username;      // sender address
    std::string password;      // Gmail App Password
    std::string fromName;      // shown as the sender name
    std::string caBundle;      // path to the CA certificate file
};

class Mailer {
public:
    explicit Mailer(MailConfig cfg) : cfg_(std::move(cfg)) {}

    // Boarding-pass style e-ticket (plain text + HTML). Returns true on success; otherwise fills `error`.
    bool sendTicket(const Ticket& t, const std::string& toEmail, const std::string& appName,
                    std::string& error) const;

    // "Welcome" e-mail after registration (contains the password when cfg.sendPassword is true).
    bool sendWelcome(const std::string& name, const std::string& toEmail, const std::string& password,
                     const std::string& appName, std::string& error) const;

    // 6-digit code used to confirm an e-mail address during registration.
    bool sendVerificationCode(const std::string& name, const std::string& toEmail, const std::string& code,
                              const std::string& appName, std::string& error) const;

    // Sent when a booking is cancelled (the seat is vacant again).
    bool sendCancellation(const Ticket& t, const std::string& toEmail, const std::string& appName,
                          std::string& error) const;

    // Lounge membership card details.
    bool sendLoungeCard(const std::string& name, const std::string& toEmail, const Membership& m,
                        const std::string& appName, std::string& error) const;

    // Sent to every passenger when the administrator changes departure / landing time.
    bool sendScheduleChange(const std::string& name, const std::string& toEmail, int bookingId, const std::string& seat,
                            const Flight& flight, const std::string& oldDeparture, const std::string& oldArrival,
                            const std::string& appName, std::string& error) const;

    // Short message to check that the e-mail settings in config.json work.
    bool sendTest(const std::string& toEmail, const std::string& appName, std::string& error) const;

private:
    bool deliver(const std::string& toEmail, const std::string& subject, const std::string& text,
                 const std::string& html, const std::string& appName, const std::string& boundaryTag,
                 std::string& error) const;

    MailConfig cfg_;
};
