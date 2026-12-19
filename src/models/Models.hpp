#pragma once

// Plain data structures shared by the whole program.

#include <string>

struct User {
    int id = 0;
    std::string name;
    std::string email;
    bool isAdmin = false;
};

struct Flight {
    int id = 0;
    std::string code;         // e.g. PK301
    std::string origin;       // airport code, e.g. LHE
    std::string destination;  // airport code, e.g. ISB
    std::string departure;    // "YYYY-MM-DD HH:MM"
    std::string arrival;      // "YYYY-MM-DD HH:MM"
    double price = 0;
    int totalSeats = 60;
    bool active = true;  // inactive flights are hidden from search
};

struct Passenger {
    std::string name;
    std::string cnic;   // 13 digits
    std::string phone;  // 03XXXXXXXXX
};

struct Ticket {
    int bookingId = 0;
    Flight flight;
    Passenger passenger;
    std::string seat;        // "-" when the booking is cancelled
    std::string status;      // PENDING / PAID / CANCELLED
    std::string paymentRef;  // transaction reference, "" if none
    double amount = 0;
};

// ---- crew (fictional staff)
struct Staff {
    int id = 0;
    std::string name;
    std::string role;  // PILOT / COPILOT / CREW
    std::string rank;  // Captain, First Officer, Purser, Cabin Crew ...
    std::string license;
    std::string nationality;
    int years = 0;
};

struct CrewMember {
    int slot = 0;  // 1 captain, 2 first officer, 3 cabin lead, 4-6 cabin crew
    Staff staff;
};

inline std::string slotTitle(int slot) {
    switch (slot) {
        case 1: return "Captain";
        case 2: return "First officer";
        case 3: return "Cabin lead";
        default: return "Cabin crew";
    }
}

inline std::string slotRole(int slot) { return slot == 1 ? "PILOT" : (slot == 2 ? "COPILOT" : "CREW"); }

// ---- lounge membership card
struct Membership {
    int id = 0;
    int userId = 0;
    std::string tier;  // NORMAL / PREMIUM
    std::string card;  // SDN-1234-5678-9012
    std::string validFrom;
    std::string validUntil;
    double price = 0;
};

// ---- messages for customers
struct Notice {
    int id = 0;
    std::string message;
    std::string when;
};

// ---- a passenger affected by a schedule change
struct Recipient {
    int userId = 0;
    std::string name;
    std::string email;
    int bookingId = 0;
    std::string seat;
};

struct AdminStats {
    int bookings = 0;
    int flightsBooked = 0;
    int staff = 0;
    int customers = 0;
};
