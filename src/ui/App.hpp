#pragma once

#include <SFML/Graphics.hpp>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "../Config.hpp"
#include "../db/Database.hpp"
#include "../mail/Mailer.hpp"
#include "../models/Models.hpp"
#include "../payment/Easypaisa.hpp"
#include "FlyingArt.hpp"
#include "SoundFx.hpp"
#include "Widgets.hpp"

// The whole user interface. The implementation is split over several files:
//   App.cpp          start-up, drawing, events, display modes, e-mail plumbing, building blocks
//   AppScreens.cpp   home, search, flights, seats, ticket, bookings, settings
//   AppActions.cpp   what the buttons do (login, register, pay, cancel ...)
//   AppLounge.cpp    lounge membership and flight crew
//   AppAdmin.cpp     administrator screens
//   AppMap.cpp       the route map
class App {
public:
    explicit App(const Config& cfg);
    ~App() {
        // let a running e-mail finish (max 10 s) so the program does not exit in the middle of sending
        for (int i = 0; i < 200 && mail_ && mail_->state == 1; ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void run();

private:
    enum class Screen {
        Home, Login, Register, Verify,
        SearchHome, Search, Flights, Seats, Passenger, Payment, Ticket, Crew, MyBookings, Cancel, CancelConfirm,
        LoungeHome, LoungeBuy, LoungeCard,
        AdminLogin, AdminHome, AdminTickets, AdminFlight, AdminReschedule, AdminStaff,
        Settings
    };
    enum class DisplayMode { Windowed, Maximized, Fullscreen };
    enum class Kind { Local, International };
    enum class StaffMode { View, Pick };

    struct Btn {
        std::string id;
        ui::Button button;
    };

    // state shared with the background e-mail thread (0 idle, 1 sending, 2 sent, 3 failed)
    struct MailState {
        std::mutex m;
        std::string error;
        std::string okText;      // shown when the e-mail was sent
        std::string failPrefix;  // shown (followed by the error) when it failed
        std::atomic<int> state{0};
    };

    // registration waits here until the e-mail address is confirmed with the 6-digit code
    struct Pending {
        std::string name, email, password, code;
        std::chrono::steady_clock::time_point expires, lastSent;
        int attempts = 0;
        bool active = false;
    };

    // the route map shown next to the flight list
    struct RouteMap {
        bool active = false;
        bool pakistan = false;
        sf::FloatRect area;   // where it is drawn (interface units)
        sf::FloatRect crop;   // part of the map picture that is shown (picture pixels)
        sf::Vector2f from, to;  // airport positions (interface units)
    };

    // ---------------------------------------------------------------- building blocks (App.cpp)
    void addLabel(const std::string& text, float x, float y, unsigned size, sf::Color color, float maxW = 0.f,
                  bool bold = false);
    void addButton(const std::string& id, const std::string& text, float x, float y, float w, float h, sf::Color color);
    void addBox(const std::string& placeholder, float x, float y, float w, bool password = false, size_t maxChars = 80);
    void addPanel(float x, float y, float w, float h);
    void addRect(float x, float y, float w, float h, sf::Color fill, sf::Color outline = sf::Color::Transparent,
                 float thickness = 0.f);
    void addCircle(float cx, float cy, float r, sf::Color fill, sf::Color outline = sf::Color::Transparent,
                   float thickness = 0.f, float xScale = 1.f);
    void addRound(float x, float y, float w, float h, float r, sf::Color fill,
                  sf::Color outline = sf::Color::Transparent, float thickness = 0.f);
    void addShadow(float x, float y, float w, float h, float r);
    void addAccentTop(float x, float y, float w, sf::Color color);
    void addAccentSide(float x, float y, float h, sf::Color color);
    void addPoly(const std::vector<sf::Vector2f>& pts, sf::Color fill);
    void addArrow(float x, float y, float w, sf::Color color);
    void addPicture(const sf::Texture& tex, float x, float y, float w, float h);
    void addCard(const std::string& id, float x, float y, float w, float h, sf::Color fill = sf::Color(10, 24, 52, 215),
                 sf::Color accent = sf::Color(120, 180, 255, 90));
    void drawPlane(sf::RenderTarget& target, float cx, float cy, float size, float angle, sf::Color body,
                   sf::Color accent) const;
    void setStatus(const std::string& msg, bool error);
    void success(const std::string& msg);
    std::string wrapText(const std::string& s, unsigned size, float maxW, size_t maxLines) const;

    // ---------------------------------------------------------------- screens (AppScreens.cpp)
    void go(Screen s);
    void buildTopBar();
    void buildHome();
    void buildLogin();
    void buildSearchHome();
    void buildSearch();
    void buildFlights();
    void buildSeats();
    void buildTicket();
    void buildMyBookings();
    void buildCancel();
    void buildCancelConfirm();
    void buildSettings();
    void openSeats();
    void openMyBookings();
    void openCancel();

    // ---------------------------------------------------------------- lounge + crew (AppLounge.cpp)
    void buildLoungeHome();
    void buildLoungeBuy();
    void buildLoungeCard();
    void buildCrew();
    void openLounge();
    void openCrew(const Ticket& t);
    void doLoungePay();
    void sendLoungeEmail();

    // ---------------------------------------------------------------- admin (AppAdmin.cpp)
    void buildAdminLogin();
    void buildAdminHome();
    void buildAdminTickets();
    void buildAdminFlight();
    void buildAdminReschedule();
    void buildAdminStaff();
    void openAdminHome();
    void openAdminTickets();
    void openAdminFlight(int flightId);
    void openStaff(StaffMode mode, const std::string& role);
    void doAdminLogin();
    void doReschedule();

    // ---------------------------------------------------------------- actions (AppActions.cpp)
    void onClick(const std::string& id);
    void enterAfterLogin();
    void loadNotices();
    void doLogin();
    void doRegister();
    void doVerify();
    void resendCode();
    void sendVerificationCode();
    void finishRegistration();
    void doSearch(const std::string& fromText, const std::string& toText, const std::string& date);
    void doPay();
    void doCancel();
    void doTestEmail();
    void sendTicketEmail(const Ticket& t);
    void sendMailAsync(std::function<bool(std::string&)> job, const std::string& sending, const std::string& ok,
                       const std::string& failPrefix);
    void pollMail();

    // ---------------------------------------------------------------- map (AppMap.cpp)
    void prepareRouteMap(const std::string& from, const std::string& to);
    void drawRouteMap();

    // ---------------------------------------------------------------- display / loop (App.cpp)
    void applyDisplayMode(DisplayMode m);
    void toggleFullscreen();
    void loadSettings();
    void saveSettings() const;
    sf::View uiView() const;
    void drawBackground(const sf::Vector2f& ws);
    void endIntro();
    void focusNext();
    void handleEvent(const sf::Event& e);
    void draw();

    std::string val(size_t i) const { return i < boxes_.size() ? boxes_[i].value() : std::string(); }

    // ---------------------------------------------------------------- data
    Config cfg_;
    sf::RenderWindow window_;
    sf::Font font_, fontBold_;
    bool boldOk_ = false;
    sf::Texture bgTex_, wingTex_, cloudFarTex_, cloudNearTex_, mapWorldTex_, mapPkTex_, artTex_, introTex_;
    std::optional<sf::Sprite> bg_, intro_;
    sf::Vector2f wingOffset_{1560.f, 1000.f};  // where the wing cut-out sits inside the background photo
    bool wingOk_ = false, cloudsOk_ = false, worldOk_ = false, pkOk_ = false, artOk_ = false;
    sf::Clock animClock_;     // drives the moving clouds and map animation
    sf::Clock screenClock_;   // time since the last screen change (fade-in)
    SoundFx sfx_;

    Database db_;
    std::unique_ptr<PaymentGateway> gateway_;

    Screen screen_ = Screen::Home;
    bool built_ = false;
    std::vector<ui::Label> labels_;
    std::vector<Btn> buttons_;
    std::vector<ui::TextBox> boxes_;
    std::vector<ui::Panel> panels_;
    std::vector<std::shared_ptr<sf::Drawable>> deco_;  // shapes / pictures (cards, icons, boarding pass ...)
    std::optional<ui::Label> status_;
    std::string enterId_;
    RouteMap routeMap_;

    // session
    std::optional<User> user_;
    bool adminMode_ = false;
    Screen afterLogin_ = Screen::SearchHome;
    std::vector<Notice> notices_;

    // booking
    Kind kind_ = Kind::Local;
    std::string routeFrom_, routeTo_;
    std::vector<Flight> flights_;
    Flight selected_;
    std::string selectedSeat_;
    std::set<std::string> booked_;
    Passenger passenger_;
    Ticket ticket_;

    std::vector<Ticket> myTickets_;
    int selTicket_ = -1;
    int myPage_ = 0;
    bool myMore_ = false;

    std::vector<Ticket> cancelList_;
    int cancelPage_ = 0;
    bool cancelMore_ = false;
    Ticket cancelTarget_;
    Screen cancelFrom_ = Screen::Cancel;

    // crew
    std::vector<CrewMember> crew_;
    Flight crewFlight_;

    // lounge
    std::optional<Membership> membership_;
    std::string loungeTier_;

    // admin
    std::vector<Ticket> adminTickets_;
    int adminPage_ = 0;
    bool adminMore_ = false;
    AdminStats stats_;
    Flight adminFlight_;
    std::vector<CrewMember> adminCrew_;
    int adminBooked_ = 0;
    std::vector<Staff> staffList_;
    StaffMode staffMode_ = StaffMode::View;
    std::string staffRole_;
    int staffPage_ = 0;
    bool staffMore_ = false;
    int pickSlot_ = 0;

    // settings
    Screen settingsBack_ = Screen::Home;
    DisplayMode mode_ = DisplayMode::Maximized;  // the program starts fitted to the screen
    bool fullscreen_ = false;

    // e-mail + registration
    std::shared_ptr<MailState> mail_ = std::make_shared<MailState>();
    int shownMail_ = 0;
    Pending pending_;

    // start-up video (frames of the clip, no sound)
    bool inIntro_ = false;
    std::string introDir_;
    int introFrames_ = 0;
    int introShown_ = -1;
    float introFps_ = 20.f;
    sf::Clock introClock_;
    std::optional<ui::Label> introTitle_, introShadow_, introSub_, introHint_;

    // the interface is laid out in a fixed 1000x650 space and scaled to the window
    static constexpr float kLogicalW = 1000.f;
    static constexpr float kLogicalH = 650.f;
    static constexpr unsigned kMinW = 800;
    static constexpr unsigned kMinH = 520;
};
