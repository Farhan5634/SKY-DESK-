#include "Database.hpp"

#include <mysql.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <random>
#include <sstream>

namespace {

// ------------------------------------------------------------ SHA-256 (for password hashes)
inline uint32_t rotr(uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

std::string sha256hex(const std::string& msg) {
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    std::string m = msg;
    const uint64_t bits = static_cast<uint64_t>(msg.size()) * 8;
    m.push_back(static_cast<char>(0x80));
    while (m.size() % 64 != 56) m.push_back('\0');
    for (int i = 7; i >= 0; --i) m.push_back(static_cast<char>((bits >> (i * 8)) & 0xff));

    for (size_t off = 0; off < m.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            const auto* p = reinterpret_cast<const unsigned char*>(m.data()) + off + i * 4;
            w[i] = (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
        }
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const uint32_t ch = (e & f) ^ (~e & g);
            const uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            const uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::ostringstream o;
    for (uint32_t v : h) o << std::hex << std::setw(8) << std::setfill('0') << v;
    return o.str();
}

// Salted, repeated SHA-256 -> 64 hex characters (fits users.password_hash CHAR(64)).
std::string hashPassword(const std::string& salt, const std::string& password) {
    std::string h = sha256hex(salt + password);
    for (int i = 0; i < 10000; ++i) h = sha256hex(h + salt + password);
    return h;
}

std::string randomSalt() {  // 16 hex characters -> users.salt CHAR(16)
    std::random_device rd;
    std::mt19937_64 gen((static_cast<uint64_t>(rd()) << 32) ^ rd());
    std::ostringstream o;
    o << std::hex << std::setw(16) << std::setfill('0') << gen();
    return o.str();
}

std::string normEmail(std::string s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    s = s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// The same mailbox written differently must count as ONE account:
//   John.Doe+x@gmail.com  ==  johndoe@gmail.com   (Gmail ignores dots and "+tags")
std::string canonicalEmail(const std::string& email) {
    std::string e = normEmail(email);
    const auto at = e.find('@');
    if (at == std::string::npos) return e;
    std::string local = e.substr(0, at), domain = e.substr(at + 1);
    if (domain == "gmail.com" || domain == "googlemail.com") {
        const auto plus = local.find('+');
        if (plus != std::string::npos) local.erase(plus);
        local.erase(std::remove(local.begin(), local.end(), '.'), local.end());
        domain = "gmail.com";
    }
    return local + "@" + domain;
}

std::string money2(double v) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(2) << v;
    return o.str();
}

int toInt(const std::string& s) { return static_cast<int>(std::strtol(s.c_str(), nullptr, 10)); }
double toDouble(const std::string& s) { return std::strtod(s.c_str(), nullptr); }

// Column list used by every ticket query (see Database::ticketFromRow)
const char* kTicketSelect =
    "SELECT b.id, b.status, COALESCE(b.seat_no,'-'), b.passenger_name, b.cnic, b.phone, b.amount, "
    "f.id, f.flight_code, f.origin, f.destination, "
    "DATE_FORMAT(f.departure,'%Y-%m-%d %H:%i'), DATE_FORMAT(f.arrival,'%Y-%m-%d %H:%i'), f.price, f.total_seats, "
    "COALESCE((SELECT p.transaction_ref FROM payments p WHERE p.booking_id=b.id "
    "AND p.status IN ('SUCCESS','REFUNDED') ORDER BY p.id DESC LIMIT 1),'') "
    "FROM bookings b JOIN flights f ON f.id=b.flight_id ";

}  // namespace

// ------------------------------------------------------------------ connection + helpers

Database::~Database() {
    if (conn_) mysql_close(conn_);
}

bool Database::connect(const std::string& host, const std::string& user, const std::string& password,
                       const std::string& dbName, unsigned port) {
    last_.clear();
    if (conn_) {
        mysql_close(conn_);
        conn_ = nullptr;
    }
    conn_ = mysql_init(nullptr);
    // A database on THIS computer needs no TLS. Newer MariaDB client libraries ask for TLS by default, which fails
    // against the portable MariaDB (it has no certificate): "SSL is required, but the server does not support it".
    // A database on another computer keeps the library's normal secure behaviour.
    if (conn_ && (host == "127.0.0.1" || host == "localhost" || host == "::1")) {
        const unsigned char off = 0;
        mysql_options(conn_, MYSQL_OPT_SSL_ENFORCE, &off);
        mysql_options(conn_, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &off);
    }
    if (!conn_ || !mysql_real_connect(conn_, host.c_str(), user.c_str(), password.c_str(), dbName.c_str(), port,
                                      nullptr, 0)) {
        last_ = std::string("Database connection failed: ") + (conn_ ? mysql_error(conn_) : "out of memory") +
                "  (is MySQL running? check config.json -> database)";
        if (conn_) mysql_close(conn_);
        conn_ = nullptr;
        return false;
    }
    mysql_set_character_set(conn_, "utf8mb4");
    return true;
}

void Database::fail(const std::string& what) {
    last_ = what + ": " + (conn_ ? mysql_error(conn_) : "not connected");
}

std::string Database::esc(const std::string& s) const {
    std::string out(s.size() * 2 + 1, '\0');
    const auto n = mysql_real_escape_string(conn_, &out[0], s.c_str(), static_cast<unsigned long>(s.size()));
    out.resize(n);
    return out;
}

bool Database::exec(const std::string& sql) {
    if (!conn_) {
        last_ = "Not connected to the database. Check config.json and that MySQL is running.";
        return false;
    }
    if (mysql_query(conn_, sql.c_str()) != 0) {
        fail("Database error");
        return false;
    }
    affected_ = mysql_affected_rows(conn_);
    return true;
}

bool Database::select(const std::string& sql, Rows& out) {
    out.clear();
    if (!exec(sql)) return false;
    MYSQL_RES* res = mysql_store_result(conn_);
    if (!res) {
        fail("Database error");
        return false;
    }
    const unsigned cols = mysql_num_fields(res);
    while (MYSQL_ROW row = mysql_fetch_row(res)) {
        std::vector<std::string> r;
        r.reserve(cols);
        for (unsigned i = 0; i < cols; ++i) r.emplace_back(row[i] ? row[i] : "");
        out.push_back(std::move(r));
    }
    mysql_free_result(res);
    return true;
}

// ------------------------------------------------------------------ users

std::optional<User> Database::login(const std::string& email, const std::string& password) {
    last_.clear();
    Rows rows;
    const std::string typed = normEmail(email), canon = canonicalEmail(email);
    if (!select("SELECT id, name, email, salt, password_hash, is_admin FROM users WHERE email IN ('" + esc(typed) +
                    "','" + esc(canon) + "') ORDER BY (email='" + esc(typed) + "') DESC LIMIT 1",
                rows))
        return std::nullopt;
    if (rows.empty()) return std::nullopt;  // unknown email: not a database error
    const auto& r = rows[0];
    if (hashPassword(r[3], password) != r[4]) return std::nullopt;  // wrong password
    User u;
    u.id = toInt(r[0]);
    u.name = r[1];
    u.email = r[2];
    u.isAdmin = (r[5] == "1");
    return u;
}

bool Database::emailRegistered(const std::string& email) {
    last_.clear();
    Rows rows;
    if (!select("SELECT id FROM users WHERE email IN ('" + esc(normEmail(email)) + "','" + esc(canonicalEmail(email)) +
                    "') LIMIT 1",
                rows))
        return false;
    return !rows.empty();
}

bool Database::registerUser(const std::string& name, const std::string& email, const std::string& password) {
    last_.clear();
    if (!conn_) {
        last_ = "Not connected to the database. Check config.json and that MySQL is running.";
        return false;
    }
    const std::string typed = normEmail(email), canon = canonicalEmail(email);
    Rows existing;
    if (!select("SELECT id FROM users WHERE email IN ('" + esc(typed) + "','" + esc(canon) + "') LIMIT 1", existing))
        return false;
    if (!existing.empty()) {
        last_ = "That email is already registered. Please log in instead.";
        return false;
    }
    const std::string salt = randomSalt();
    const std::string sql = "INSERT INTO users (name, email, salt, password_hash) VALUES ('" + esc(name) + "','" +
                            esc(canon) + "','" + salt + "','" + hashPassword(salt, password) + "')";
    if (mysql_query(conn_, sql.c_str()) != 0) {
        if (mysql_errno(conn_) == 1062) last_ = "That email is already registered. Please log in instead.";
        else fail("Could not create the account");
        return false;
    }
    return true;
}

// ------------------------------------------------------------------ flights

std::vector<Flight> Database::searchFlights(const std::string& from, const std::string& to, const std::string& date) {
    last_.clear();
    std::string sql =
        "SELECT id, flight_code, origin, destination, DATE_FORMAT(departure,'%Y-%m-%d %H:%i'), "
        "DATE_FORMAT(arrival,'%Y-%m-%d %H:%i'), price, total_seats FROM flights WHERE origin='" +
        esc(from) + "' AND destination='" + esc(to) + "' AND active=1 AND departure > NOW()";
    if (!date.empty()) sql += " AND DATE(departure)='" + esc(date) + "'";
    sql += " ORDER BY departure LIMIT 8";

    std::vector<Flight> out;
    Rows rows;
    if (!select(sql, rows)) return out;
    for (const auto& r : rows) {
        Flight f;
        f.id = toInt(r[0]);
        f.code = r[1];
        f.origin = r[2];
        f.destination = r[3];
        f.departure = r[4];
        f.arrival = r[5];
        f.price = toDouble(r[6]);
        f.totalSeats = toInt(r[7]);
        out.push_back(std::move(f));
    }
    return out;
}

std::vector<std::string> Database::airportCodes() {
    last_.clear();
    std::vector<std::string> out;
    Rows rows;
    if (!select("SELECT origin AS c FROM flights UNION SELECT destination FROM flights ORDER BY c", rows)) return out;
    for (const auto& r : rows) out.push_back(r[0]);
    return out;
}

bool Database::addFlight(const Flight& f) {
    last_.clear();
    return exec("INSERT INTO flights (flight_code, origin, destination, departure, arrival, price, total_seats) "
                "VALUES ('" + esc(f.code) + "','" + esc(f.origin) + "','" + esc(f.destination) + "','" +
                esc(f.departure) + "','" + esc(f.arrival) + "'," + money2(f.price) + "," +
                std::to_string(f.totalSeats) + ")");
}

// ------------------------------------------------------------------ bookings

std::set<std::string> Database::bookedSeats(int flightId) {
    last_.clear();
    std::set<std::string> out;
    Rows rows;
    if (!select("SELECT seat_no FROM bookings WHERE flight_id=" + std::to_string(flightId) +
                    " AND seat_no IS NOT NULL AND status<>'CANCELLED'",
                rows))
        return out;
    for (const auto& r : rows) out.insert(r[0]);
    return out;
}

int Database::createBooking(int userId, const Flight& f, const std::string& seat, const Passenger& p) {
    last_.clear();
    if (!conn_) {
        last_ = "Not connected to the database. Check config.json and that MySQL is running.";
        return -1;
    }
    const std::string sql =
        "INSERT INTO bookings (user_id, flight_id, seat_no, passenger_name, cnic, phone, amount, status) VALUES (" +
        std::to_string(userId) + "," + std::to_string(f.id) + ",'" + esc(seat) + "','" + esc(p.name) + "','" +
        esc(p.cnic) + "','" + esc(p.phone) + "'," + money2(f.price) + ",'PENDING')";
    if (mysql_query(conn_, sql.c_str()) != 0) {
        if (mysql_errno(conn_) == 1062) last_ = "Seat " + seat + " was just taken by someone else. Please choose another seat.";
        else fail("Could not reserve the seat");
        return -1;
    }
    return static_cast<int>(mysql_insert_id(conn_));
}

bool Database::markPaid(int bookingId, const std::string& transactionRef, const std::string& method, double amount) {
    last_.clear();
    const std::string id = std::to_string(bookingId);
    if (!exec("START TRANSACTION")) return false;

    if (!exec("UPDATE bookings SET status='PAID' WHERE id=" + id + " AND status='PENDING'")) {
        exec("ROLLBACK");
        return false;
    }
    if (affected_ != 1) {
        exec("ROLLBACK");
        last_ = "Booking #" + id + " is no longer pending.";
        return false;
    }
    if (!exec("INSERT INTO payments (booking_id, method, transaction_ref, amount, status) VALUES (" + id + ",'" +
              esc(method.substr(0, 20)) + "','" + esc(transactionRef.substr(0, 64)) + "'," + money2(amount) +
              ",'SUCCESS')")) {
        const std::string err = last_;
        exec("ROLLBACK");
        last_ = err;
        return false;
    }
    return exec("COMMIT");
}

bool Database::cancelBooking(int bookingId, int userId) {
    last_.clear();
    const std::string id = std::to_string(bookingId);
    if (!exec("START TRANSACTION")) return false;

    // seat_no = NULL frees the seat (the UNIQUE key ignores NULLs)
    if (!exec("UPDATE bookings b JOIN flights f ON f.id=b.flight_id SET b.status='CANCELLED', b.seat_no=NULL "
              "WHERE b.id=" + id + " AND b.user_id=" + std::to_string(userId) +
              " AND b.status<>'CANCELLED' AND f.departure > NOW()")) {
        const std::string err = last_;
        exec("ROLLBACK");
        last_ = err;
        return false;
    }
    if (affected_ != 1) {
        exec("ROLLBACK");
        last_ = "Cannot cancel: booking not found, already cancelled, or the flight has already departed.";
        return false;
    }
    // Only marks the payment row as refunded in the database; no real money is returned automatically.
    if (!exec("UPDATE payments SET status='REFUNDED' WHERE booking_id=" + id + " AND status='SUCCESS'")) {
        const std::string err = last_;
        exec("ROLLBACK");
        last_ = err;
        return false;
    }
    return exec("COMMIT");
}

Ticket Database::ticketFromRow(const std::vector<std::string>& r) const {
    Ticket t;
    t.bookingId = toInt(r[0]);
    t.status = r[1];
    t.seat = r[2];
    t.passenger = {r[3], r[4], r[5]};
    t.amount = toDouble(r[6]);
    t.flight.id = toInt(r[7]);
    t.flight.code = r[8];
    t.flight.origin = r[9];
    t.flight.destination = r[10];
    t.flight.departure = r[11];
    t.flight.arrival = r[12];
    t.flight.price = toDouble(r[13]);
    t.flight.totalSeats = toInt(r[14]);
    t.paymentRef = r[15];
    return t;
}

std::optional<Ticket> Database::getTicket(int bookingId) {
    last_.clear();
    Rows rows;
    if (!select(std::string(kTicketSelect) + "WHERE b.id=" + std::to_string(bookingId), rows)) return std::nullopt;
    if (rows.empty()) {
        last_ = "Booking not found.";
        return std::nullopt;
    }
    return ticketFromRow(rows[0]);
}

std::vector<Ticket> Database::userTickets(int userId, bool activeOnly, int offset, int limit) {
    last_.clear();
    std::vector<Ticket> out;
    Rows rows;
    std::string sql = std::string(kTicketSelect) + "WHERE b.user_id=" + std::to_string(userId);
    if (activeOnly) sql += " AND b.status IN ('PAID','PENDING') AND f.departure > NOW() ORDER BY f.departure ASC, b.id ASC";
    else sql += " ORDER BY b.id DESC";
    sql += " LIMIT " + std::to_string(limit) + " OFFSET " + std::to_string(offset);
    if (!select(sql, rows)) return out;
    for (const auto& r : rows) out.push_back(ticketFromRow(r));
    return out;
}

// ------------------------------------------------------------------ admin

std::vector<Ticket> Database::allTickets(int offset, int limit) {
    last_.clear();
    std::vector<Ticket> out;
    Rows rows;
    const std::string sql = std::string(kTicketSelect) +
                            "WHERE b.status IN ('PAID','PENDING') ORDER BY f.departure ASC, b.id ASC LIMIT " +
                            std::to_string(limit) + " OFFSET " + std::to_string(offset);
    if (!select(sql, rows)) return out;
    for (const auto& r : rows) out.push_back(ticketFromRow(r));
    return out;
}

std::optional<Flight> Database::getFlight(int flightId) {
    last_.clear();
    Rows rows;
    if (!select("SELECT id, flight_code, origin, destination, DATE_FORMAT(departure,'%Y-%m-%d %H:%i'), "
                "DATE_FORMAT(arrival,'%Y-%m-%d %H:%i'), price, total_seats, active FROM flights WHERE id=" +
                    std::to_string(flightId),
                rows))
        return std::nullopt;
    if (rows.empty()) {
        last_ = "Flight not found.";
        return std::nullopt;
    }
    const auto& r = rows[0];
    Flight f;
    f.id = toInt(r[0]);
    f.code = r[1];
    f.origin = r[2];
    f.destination = r[3];
    f.departure = r[4];
    f.arrival = r[5];
    f.price = toDouble(r[6]);
    f.totalSeats = toInt(r[7]);
    f.active = r[8] == "1";
    return f;
}

bool Database::rescheduleFlight(int flightId, const std::string& departure, const std::string& arrival) {
    last_.clear();
    if (!conn_) {
        last_ = "Not connected to the database.";
        return false;
    }
    const std::string sql = "UPDATE flights SET departure='" + esc(departure) + ":00', arrival='" + esc(arrival) +
                            ":00' WHERE id=" + std::to_string(flightId);
    if (mysql_query(conn_, sql.c_str()) != 0) {
        if (mysql_errno(conn_) == 1062) last_ = "That flight already operates at the new departure time.";
        else fail("Could not change the flight times");
        return false;
    }
    return true;
}

bool Database::setFlightActive(int flightId, bool active) {
    last_.clear();
    return exec(std::string("UPDATE flights SET active=") + (active ? "1" : "0") + " WHERE id=" + std::to_string(flightId));
}

std::vector<Recipient> Database::passengersOfFlight(int flightId) {
    last_.clear();
    std::vector<Recipient> out;
    Rows rows;
    if (!select("SELECT u.id, u.name, u.email, b.id, COALESCE(b.seat_no,'-') FROM bookings b JOIN users u ON u.id=b.user_id "
                "WHERE b.flight_id=" + std::to_string(flightId) + " AND b.status IN ('PAID','PENDING') ORDER BY b.id",
                rows))
        return out;
    for (const auto& r : rows) {
        Recipient p;
        p.userId = toInt(r[0]);
        p.name = r[1];
        p.email = r[2];
        p.bookingId = toInt(r[3]);
        p.seat = r[4];
        out.push_back(std::move(p));
    }
    return out;
}

AdminStats Database::stats() {
    last_.clear();
    AdminStats s;
    Rows r;
    if (select("SELECT COUNT(*), COUNT(DISTINCT flight_id) FROM bookings WHERE status IN ('PAID','PENDING')", r) && !r.empty()) {
        s.bookings = toInt(r[0][0]);
        s.flightsBooked = toInt(r[0][1]);
    }
    if (select("SELECT COUNT(*) FROM staff", r) && !r.empty()) s.staff = toInt(r[0][0]);
    if (select("SELECT COUNT(*) FROM users WHERE is_admin=0", r) && !r.empty()) s.customers = toInt(r[0][0]);
    return s;
}

// ------------------------------------------------------------------ crew

namespace {

Staff staffFromRow(const std::vector<std::string>& r, size_t o) {
    Staff s;
    s.id = toInt(r[o]);
    s.name = r[o + 1];
    s.role = r[o + 2];
    s.rank = r[o + 3];
    s.years = toInt(r[o + 4]);
    s.license = r[o + 5];
    s.nationality = r[o + 6];
    return s;
}

const char* kCrewSelect =
    "SELECT fc.slot, s.id, s.full_name, s.role, s.rank_title, s.experience_years, s.license_no, s.nationality "
    "FROM flight_crew fc JOIN staff s ON s.id = fc.staff_id ";

}  // namespace

std::vector<CrewMember> Database::crewFor(int flightId) {
    last_.clear();
    std::vector<CrewMember> out;
    auto load = [&]() {
        out.clear();
        Rows rows;
        if (!select(std::string(kCrewSelect) + "WHERE fc.flight_id=" + std::to_string(flightId) + " ORDER BY fc.slot", rows))
            return false;
        for (const auto& r : rows) {
            CrewMember m;
            m.slot = toInt(r[0]);
            m.staff = staffFromRow(r, 1);
            out.push_back(std::move(m));
        }
        return true;
    };
    if (!load()) return {};
    if (out.size() >= 6) return out;

    // Automatic assignment: a fixed pattern based on the flight number, so the same flight always gets the same crew
    // until the administrator changes it.
    std::vector<int> pilots, copilots, crew;
    Rows rows;
    if (!select("SELECT id, role FROM staff ORDER BY id", rows)) return {};
    for (const auto& r : rows) {
        const int id = toInt(r[0]);
        if (r[1] == "PILOT") pilots.push_back(id);
        else if (r[1] == "COPILOT") copilots.push_back(id);
        else crew.push_back(id);
    }
    if (pilots.empty() || copilots.empty() || crew.size() < 4) {
        last_ = "No crew found in the database. Run database/skydesk_schema.sql in MySQL Workbench.";
        return {};
    }
    std::vector<int> pick(7, 0);
    pick[1] = pilots[static_cast<size_t>(flightId * 7) % pilots.size()];
    pick[2] = copilots[static_cast<size_t>(flightId * 5 + 1) % copilots.size()];
    const size_t base = static_cast<size_t>(flightId * 3) % crew.size();
    for (size_t j = 0; j < 4; ++j) pick[3 + j] = crew[(base + j * 7) % crew.size()];
    for (int slot = 1; slot <= 6; ++slot)
        exec("INSERT IGNORE INTO flight_crew (flight_id, slot, staff_id) VALUES (" + std::to_string(flightId) + "," +
             std::to_string(slot) + "," + std::to_string(pick[static_cast<size_t>(slot)]) + ")");
    last_.clear();
    if (!load()) return {};
    return out;
}

std::vector<Staff> Database::staffList(const std::string& role, int offset, int limit) {
    last_.clear();
    std::vector<Staff> out;
    Rows rows;
    std::string sql = "SELECT id, full_name, role, rank_title, experience_years, license_no, nationality FROM staff";
    if (!role.empty()) sql += " WHERE role='" + esc(role) + "'";
    sql += " ORDER BY FIELD(role,'PILOT','COPILOT','CREW'), experience_years DESC, full_name LIMIT " + std::to_string(limit) +
           " OFFSET " + std::to_string(offset);
    if (!select(sql, rows)) return out;
    for (const auto& r : rows) out.push_back(staffFromRow(r, 0));
    return out;
}

bool Database::setCrew(int flightId, int slot, int staffId) {
    last_.clear();
    Rows rows;
    if (!select("SELECT role FROM staff WHERE id=" + std::to_string(staffId), rows)) return false;
    if (rows.empty() || rows[0][0] != slotRole(slot)) {
        last_ = "That staff member cannot take the " + slotTitle(slot) + " position.";
        return false;
    }
    return exec("INSERT INTO flight_crew (flight_id, slot, staff_id) VALUES (" + std::to_string(flightId) + "," +
                std::to_string(slot) + "," + std::to_string(staffId) + ") ON DUPLICATE KEY UPDATE staff_id=VALUES(staff_id)");
}

// ------------------------------------------------------------------ lounge

namespace {
Membership membershipFromRow(const std::vector<std::string>& r) {
    Membership m;
    m.id = toInt(r[0]);
    m.userId = toInt(r[1]);
    m.tier = r[2];
    m.card = r[3];
    m.price = toDouble(r[4]);
    m.validFrom = r[5];
    m.validUntil = r[6];
    return m;
}
const char* kMemberSelect =
    "SELECT id, user_id, tier, card_number, price, DATE_FORMAT(valid_from,'%Y-%m-%d'), DATE_FORMAT(valid_until,'%Y-%m-%d') "
    "FROM lounge_memberships ";
}  // namespace

std::optional<Membership> Database::activeMembership(int userId) {
    last_.clear();
    Rows rows;
    if (!select(std::string(kMemberSelect) + "WHERE user_id=" + std::to_string(userId) +
                    " AND valid_until >= CURDATE() ORDER BY valid_until DESC, id DESC LIMIT 1",
                rows))
        return std::nullopt;
    if (rows.empty()) return std::nullopt;
    return membershipFromRow(rows[0]);
}

bool Database::createMembership(int userId, const std::string& tier, double price, const std::string& card, Membership& out) {
    last_.clear();
    if (!conn_) {
        last_ = "Not connected to the database.";
        return false;
    }
    const std::string sql = "INSERT INTO lounge_memberships (user_id, tier, card_number, price, valid_from, valid_until) VALUES (" +
                            std::to_string(userId) + ",'" + esc(tier) + "','" + esc(card) + "'," + money2(price) +
                            ",CURDATE(),DATE_ADD(CURDATE(), INTERVAL 1 YEAR))";
    if (mysql_query(conn_, sql.c_str()) != 0) {
        if (mysql_errno(conn_) == 1062) last_ = "duplicate card number";
        else fail("Could not save the membership");
        return false;
    }
    Rows rows;
    if (!select(std::string(kMemberSelect) + "WHERE id=" + std::to_string(mysql_insert_id(conn_)), rows) || rows.empty())
        return false;
    out = membershipFromRow(rows[0]);
    return true;
}

// ------------------------------------------------------------------ notices

bool Database::addNotice(int userId, const std::string& message) {
    last_.clear();
    return exec("INSERT INTO notifications (user_id, message) VALUES (" + std::to_string(userId) + ",'" +
                esc(message.substr(0, 290)) + "')");
}

std::vector<Notice> Database::unreadNotices(int userId, int limit) {
    last_.clear();
    std::vector<Notice> out;
    Rows rows;
    if (!select("SELECT id, message, DATE_FORMAT(created_at,'%d %b %H:%i') FROM notifications WHERE user_id=" +
                    std::to_string(userId) + " AND is_read=0 ORDER BY id DESC LIMIT " + std::to_string(limit),
                rows))
        return out;
    for (const auto& r : rows) {
        Notice n;
        n.id = toInt(r[0]);
        n.message = r[1];
        n.when = r[2];
        out.push_back(std::move(n));
    }
    return out;
}

bool Database::clearNotices(int userId) {
    last_.clear();
    return exec("UPDATE notifications SET is_read=1 WHERE user_id=" + std::to_string(userId));
}
