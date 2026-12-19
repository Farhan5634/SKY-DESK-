#pragma once

// Reads config.json into plain structs.

#include <fstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "mail/Mailer.hpp"
#include "payment/Easypaisa.hpp"

struct DbConfig {
    std::string host = "127.0.0.1";
    unsigned port = 3306;
    std::string user;
    std::string password;
    std::string name;
};

struct AdminConfig {
    std::string username = "admin";
    std::string password = "CHANGE_ME_ADMIN_PASSWORD";
};

struct Config {
    DbConfig db;
    AdminConfig admin;
    PaymentConfig pay;
    MailConfig mail;
    std::string appName = "SkyDesk";
    std::string font = "assets/font.otf";
    std::string background = "assets/background.jpg";
    std::string fontBold = "assets/font_bold.otf";
    std::string introFolder = "assets/intro";       // frames of the start-up video (frame_0001.jpg, ... , fps.txt)
};

inline Config loadConfig(const std::string& path) {
    using nlohmann::json;
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open " + path + " (it must be next to skydesk.exe).");

    json root = json::parse(in, nullptr, false);
    if (root.is_discarded()) throw std::runtime_error(path + " is not valid JSON (check commas and quotes).");

    auto str = [](const json& o, const char* key, const std::string& def) {
        const auto it = o.find(key);
        return (it != o.end() && it->is_string()) ? it->get<std::string>() : def;
    };
    auto num = [](const json& o, const char* key, int def) {
        const auto it = o.find(key);
        return (it != o.end() && it->is_number_integer()) ? it->get<int>() : def;
    };
    auto flag = [](const json& o, const char* key, bool def) {
        const auto it = o.find(key);
        return (it != o.end() && it->is_boolean()) ? it->get<bool>() : def;
    };
    auto section = [&root](const char* key) {
        const auto it = root.find(key);
        return (it != root.end() && it->is_object()) ? *it : json::object();
    };

    Config c;

    const json db = section("database");
    c.db.host = str(db, "host", c.db.host);
    c.db.port = static_cast<unsigned>(num(db, "port", 3306));
    c.db.user = str(db, "user", "");
    c.db.password = str(db, "password", "");
    c.db.name = str(db, "name", "");

    const json pay = section("payment");
    c.pay.mode = str(pay, "mode", "mock");
    const auto ep = pay.find("easypaisa");
    if (ep != pay.end() && ep->is_object()) {
        c.pay.easypaisa.url = str(*ep, "url", "");
        c.pay.easypaisa.storeId = str(*ep, "storeId", "");
        c.pay.easypaisa.credentials = str(*ep, "credentials", "");
        c.pay.easypaisa.hashKey = str(*ep, "hashKey", "");
        c.pay.easypaisa.caBundle = str(*ep, "caBundle", "");
    }

    const json mail = section("email");
    c.mail.enabled = flag(mail, "enabled", false);
    c.mail.smtpUrl = str(mail, "smtpUrl", "");
    c.mail.username = str(mail, "username", "");
    c.mail.password = str(mail, "password", "");
    c.mail.fromName = str(mail, "fromName", "");
    c.mail.caBundle = str(mail, "caBundle", "");
    c.mail.sendPassword = flag(mail, "sendPasswordOnRegister", false);

    const json admin = section("admin");
    c.admin.username = str(admin, "username", c.admin.username);
    c.admin.password = str(admin, "password", c.admin.password);

    const json ui = section("ui");
    c.appName = str(ui, "appName", c.appName);
    c.font = str(ui, "font", c.font);
    c.background = str(ui, "background", c.background);
    c.fontBold = str(ui, "fontBold", c.fontBold);
    c.introFolder = str(ui, "introFolder", c.introFolder);

    return c;
}
