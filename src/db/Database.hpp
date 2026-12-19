#pragma once

// All MySQL/MariaDB access lives here. Every public method clears lastError() first,
// so "lastError() is empty" means the call worked.

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../models/Models.hpp"

struct st_mysql;  // MYSQL (from mysql.h), forward declared so other files do not need the header

class Database {
public:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool connect(const std::string& host, const std::string& user, const std::string& password,
                 const std::string& dbName, unsigned port);
    std::string lastError() const { return last_; }

    // users
    std::optional<User> login(const std::string& email, const std::string& password);
    bool emailRegistered(const std::string& email);  // true if that mailbox already has an account
    bool registerUser(const std::string& name, const std::string& email, const std::string& password);

    // flights
    std::vector<Flight> searchFlights(const std::string& from, const std::string& to, const std::string& date);
    std::vector<std::string> airportCodes();
    bool addFlight(const Flight& f);  // no screen uses this yet

    // bookings
    std::set<std::string> bookedSeats(int flightId);
    int createBooking(int userId, const Flight& f, const std::string& seat, const Passenger& p);  // -1 on failure
    bool markPaid(int bookingId, const std::string& transactionRef, const std::string& method, double amount);
    bool cancelBooking(int bookingId, int userId);
    std::optional<Ticket> getTicket(int bookingId);
    // activeOnly = bookings that can still be cancelled (PAID/PENDING and not departed yet)
    // ---- admin
    std::vector<Ticket> allTickets(int offset, int limit);  // PAID/PENDING bookings of all customers, soonest flight first
    std::optional<Flight> getFlight(int flightId);
    bool rescheduleFlight(int flightId, const std::string& departure, const std::string& arrival);
    bool setFlightActive(int flightId, bool active);
    std::vector<Recipient> passengersOfFlight(int flightId);
    AdminStats stats();

    // ---- crew (fictional staff). crewFor() assigns a crew automatically the first time a flight is looked at.
    std::vector<CrewMember> crewFor(int flightId);
    std::vector<Staff> staffList(const std::string& role, int offset, int limit);  // role "" = everybody
    bool setCrew(int flightId, int slot, int staffId);

    // ---- lounge membership
    std::optional<Membership> activeMembership(int userId);
    bool createMembership(int userId, const std::string& tier, double price, const std::string& card, Membership& out);

    // ---- messages for customers
    bool addNotice(int userId, const std::string& message);
    std::vector<Notice> unreadNotices(int userId, int limit);
    bool clearNotices(int userId);

    std::vector<Ticket> userTickets(int userId, bool activeOnly = false, int offset = 0, int limit = 8);

private:
    using Rows = std::vector<std::vector<std::string>>;

    bool exec(const std::string& sql);
    bool select(const std::string& sql, Rows& out);
    std::string esc(const std::string& s) const;
    void fail(const std::string& what);
    Ticket ticketFromRow(const std::vector<std::string>& r) const;

    st_mysql* conn_ = nullptr;
    unsigned long long affected_ = 0;
    std::string last_;
};
