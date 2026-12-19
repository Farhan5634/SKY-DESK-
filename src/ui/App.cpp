#include "App.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "Format.hpp"
#include "Theme.hpp"
#include "WindowUtil.hpp"

namespace {
constexpr float kPi = 3.14159265358979f;

// A rectangle filled with a smooth colour blend: top -> bottom, or left -> right.
void gradientRect(sf::RenderTarget& target, const sf::FloatRect& r, sf::Color a, sf::Color b, bool vertical = true) {
    sf::Vertex v[4];
    v[0].position = {r.position.x, r.position.y};
    v[1].position = {r.position.x + r.size.x, r.position.y};
    v[2].position = {r.position.x, r.position.y + r.size.y};
    v[3].position = {r.position.x + r.size.x, r.position.y + r.size.y};
    v[0].color = a;
    v[1].color = vertical ? a : b;
    v[2].color = vertical ? b : a;
    v[3].color = b;
    target.draw(v, 4, sf::PrimitiveType::TriangleStrip);
}
}

// ------------------------------------------------------------------ set-up

App::App(const Config& cfg)
    : cfg_(cfg),
      window_(sf::VideoMode({1000u, 650u}), cfg.appName,
              sf::Style::Default) {  // Default = title bar + minimise/MAXIMISE + close, resizable
    window_.setFramerateLimit(60);
    window_.setMinimumSize(sf::Vector2u(kMinW, kMinH));

    // ---- fonts (regular + bold)
    bool fontOk = false;
    for (const auto& f : std::vector<std::string>{cfg.font, "assets/font.otf", "assets/font.ttf", "C:/Windows/Fonts/segoeui.ttf",
                                                  "C:/Windows/Fonts/arial.ttf"}) {
        if (font_.openFromFile(f)) {
            fontOk = true;
            break;
        }
    }
    if (!fontOk) throw std::runtime_error("No font found. Put a font file at assets/font.otf");
    for (const auto& f : std::vector<std::string>{cfg.fontBold, "assets/font_bold.otf", "assets/font_bold.ttf", "C:/Windows/Fonts/segoeuib.ttf",
                                                  "C:/Windows/Fonts/arialbd.ttf"}) {
        if (fontBold_.openFromFile(f)) {
            boldOk_ = true;
            break;
        }
    }

    // ---- pictures: background photo, the wing cut-out and two cloud layers that drift past it
    bool bgOk = false;
    for (const auto& f : {cfg.background, std::string("assets/background.jpg"), std::string("assets/background.png")}) {
        if (bgTex_.loadFromFile(f)) {
            bgOk = true;
            break;
        }
    }
    if (bgOk) {
        bgTex_.setSmooth(true);
        bgTex_.generateMipmap();  // keeps the picture sharp when it is drawn smaller than its real size
        bg_.emplace(bgTex_);      // positioned and scaled every frame in App::drawBackground()
    } else {
        std::cerr << "Warning: background image not found (assets/background.jpg)\n";
    }
    if (wingTex_.loadFromFile("assets/wing.png")) {
        wingTex_.setSmooth(true);
        wingTex_.generateMipmap();
        wingOk_ = true;
        std::ifstream in("assets/wing.txt");
        float x = 0, y = 0;
        if (in >> x >> y) wingOffset_ = {x, y};
    }
    if (cloudFarTex_.loadFromFile("assets/clouds_far.png") && cloudNearTex_.loadFromFile("assets/clouds_near.png")) {
        for (sf::Texture* t : {&cloudFarTex_, &cloudNearTex_}) {
            t->setSmooth(true);
            t->setRepeated(true);
        }
        cloudsOk_ = true;
    }
    if (mapWorldTex_.loadFromFile("assets/map_world.png")) {
        mapWorldTex_.setSmooth(true);
        mapWorldTex_.generateMipmap();
        worldOk_ = true;
    }
    if (mapPkTex_.loadFromFile("assets/map_pakistan.png")) {
        mapPkTex_.setSmooth(true);
        mapPkTex_.generateMipmap();
        pkOk_ = true;
    }
    if (artTex_.loadFromFile("assets/ticket_art.png")) {
        artTex_.setSmooth(true);
        artTex_.generateMipmap();
        artOk_ = true;
    }

    // ---- interface sounds
    for (const char* n : {"swoosh", "click", "success", "error"}) sfx_.load(n, std::string("assets/sounds/") + n + ".wav");

    // ---- start-up video: numbered pictures frame_0001.jpg ... in the intro folder, played at fps.txt frames/second
    {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path dir = cfg.introFolder;
        char name[32];
        int n = 0;
        for (;; ++n) {
            std::snprintf(name, sizeof name, "frame_%04d.jpg", n + 1);
            if (!fs::exists(dir / name, ec)) break;
        }
        introFrames_ = n;
        std::ifstream fin(dir / "fps.txt");
        float f = 0.f;
        if (fin >> f && f >= 1.f) introFps_ = f;
        if (introFrames_ > 0) {
            inIntro_ = true;
            introDir_ = dir.string();
            const sf::Font& tf = boldOk_ ? fontBold_ : font_;
            const ui::Label probe(tf, cfg.appName, 64, sf::Vector2f(0.f, 0.f), theme::white);
            const float w = probe.bounds().size.x;
            const float x = (kLogicalW - w) / 2.f;
            introShadow_.emplace(tf, cfg.appName, 64, sf::Vector2f(x + 3.f, 483.f), sf::Color(0, 0, 0, 150));
            introTitle_.emplace(tf, cfg.appName, 64, sf::Vector2f(x, 480.f), theme::white);
            const ui::Label probe2(font_, "Airline Booking System", 22, sf::Vector2f(0.f, 0.f), theme::white);
            introSub_.emplace(font_, "Airline Booking System", 22,
                              sf::Vector2f((kLogicalW - probe2.bounds().size.x) / 2.f, 560.f), sf::Color(235, 240, 255));
            const ui::Label probe3(font_, "Click or press any key to skip", 14, sf::Vector2f(0.f, 0.f), theme::white);
            introHint_.emplace(font_, "Click or press any key to skip", 14,
                               sf::Vector2f((kLogicalW - probe3.bounds().size.x) / 2.f, 612.f), sf::Color(210, 215, 230));
        }
    }

    loadSettings();
    mode_ = DisplayMode::Maximized;  // always start fitted to the screen, whatever was saved before
    gateway_ = makeGateway(cfg_.pay);

    std::string startupError;
    if (!db_.connect(cfg_.db.host, cfg_.db.user, cfg_.db.password, cfg_.db.name, cfg_.db.port))
        startupError = db_.lastError();

    go(Screen::Home);
    if (!startupError.empty()) setStatus(startupError, true);

    applyDisplayMode(mode_);  // fitted to the screen unless the user chose otherwise
}

// ---------------------------------------------------------------- building blocks

void App::addLabel(const std::string& text, float x, float y, unsigned size, sf::Color color, float maxW, bool bold) {
    labels_.emplace_back(bold && boldOk_ ? fontBold_ : font_, text, size, sf::Vector2f(x, y), color, maxW);
}

void App::addButton(const std::string& id, const std::string& text, float x, float y, float w, float h,
                    sf::Color color) {
    buttons_.push_back(Btn{id, ui::Button(font_, text, sf::Vector2f(x, y), sf::Vector2f(w, h), color)});
}

void App::addBox(const std::string& placeholder, float x, float y, float w, bool password, size_t maxChars) {
    boxes_.emplace_back(font_, placeholder, sf::Vector2f(x, y), w, password, maxChars);
}

void App::addPanel(float x, float y, float w, float h) { panels_.emplace_back(sf::Vector2f(x, y), sf::Vector2f(w, h)); }

void App::addRect(float x, float y, float w, float h, sf::Color fill, sf::Color outline, float thickness) {
    auto r = std::make_shared<sf::RectangleShape>(sf::Vector2f(w, h));
    r->setPosition({x, y});
    r->setFillColor(fill);
    if (thickness > 0.f) {
        r->setOutlineThickness(thickness);
        r->setOutlineColor(outline);
    }
    deco_.push_back(r);
}

void App::addRound(float x, float y, float w, float h, float r, sf::Color fill, sf::Color outline, float thickness) {
    auto shape = std::make_shared<sf::ConvexShape>(ui::roundedRect({x, y}, {w, h}, r));
    shape->setFillColor(fill);
    if (thickness > 0.f) {
        shape->setOutlineThickness(thickness);
        shape->setOutlineColor(outline);
    }
    deco_.push_back(shape);
}

// soft drop shadow under a card (two faint layers)
void App::addShadow(float x, float y, float w, float h, float r) {
    addRound(x - 2.f, y + 2.f, w + 4.f, h + 4.f, r + 3.f, sf::Color(0, 0, 0, 24));
    addRound(x, y + 4.f, w, h, r + 1.f, sf::Color(0, 0, 0, 42));
}

// coloured accent along the top / left edge of a card (a short pill, so it never pokes out of rounded corners)
void App::addAccentTop(float x, float y, float w, sf::Color color) { addRound(x + 16.f, y + 1.f, w - 32.f, 4.f, 2.f, color); }
void App::addAccentSide(float x, float y, float h, sf::Color color) { addRound(x + 1.f, y + 16.f, 4.f, h - 32.f, 2.f, color); }

void App::addCircle(float cx, float cy, float r, sf::Color fill, sf::Color outline, float thickness, float xScale) {
    auto c = std::make_shared<sf::CircleShape>(r, 48);
    c->setOrigin({r, r});
    c->setPosition({cx, cy});
    c->setScale({xScale, 1.f});
    c->setFillColor(fill);
    if (thickness > 0.f) {
        c->setOutlineThickness(thickness);
        c->setOutlineColor(outline);
    }
    deco_.push_back(c);
}

void App::addPoly(const std::vector<sf::Vector2f>& pts, sf::Color fill) {
    auto p = std::make_shared<sf::ConvexShape>(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) p->setPoint(i, pts[i]);
    p->setFillColor(fill);
    deco_.push_back(p);
}

void App::addArrow(float x, float y, float w, sf::Color color) {
    addRect(x, y - 1.5f, w - 8.f, 3.f, color);
    addPoly({{x + w - 11.f, y - 6.f}, {x + w, y}, {x + w - 11.f, y + 6.f}}, color);
}

void App::addPicture(const sf::Texture& tex, float x, float y, float w, float h) {
    auto s = std::make_shared<sf::Sprite>(tex);
    const sf::Vector2f ts(tex.getSize());
    s->setPosition({x, y});
    s->setScale({w / ts.x, h / ts.y});
    deco_.push_back(s);
}

// A card: coloured rectangle + an almost transparent button on top, so the whole card reacts to the mouse.
void App::addCard(const std::string& id, float x, float y, float w, float h, sf::Color fill, sf::Color accent) {
    addShadow(x, y, w, h, 8.f);
    addRound(x, y, w, h, 8.f, fill, accent, 1.f);
    addButton(id, "", x, y, w, h, theme::hoverVeil);
}

// A small top-view aeroplane built from convex pieces (used on the home screen and on the route map).
void App::drawPlane(sf::RenderTarget& target, float cx, float cy, float size, float angle, sf::Color body,
                    sf::Color accent) const {
    const float c = std::cos(angle), s = std::sin(angle);
    auto part = [&](const std::vector<sf::Vector2f>& pts, sf::Color color) {
        sf::ConvexShape shape(pts.size());
        for (size_t i = 0; i < pts.size(); ++i) {
            const float x = pts[i].x * size, y = pts[i].y * size;
            shape.setPoint(i, {cx + x * c - y * s, cy + x * s + y * c});
        }
        shape.setFillColor(color);
        target.draw(shape);
    };
    part({{0.3f, -0.1f}, {-0.3f, -0.95f}, {-0.5f, -0.95f}, {-0.25f, -0.1f}}, accent);  // wings
    part({{0.3f, 0.1f}, {-0.3f, 0.95f}, {-0.5f, 0.95f}, {-0.25f, 0.1f}}, accent);
    part({{-0.8f, -0.08f}, {-1.0f, -0.4f}, {-1.12f, -0.4f}, {-1.0f, -0.08f}}, accent);  // tail
    part({{-0.8f, 0.08f}, {-1.0f, 0.4f}, {-1.12f, 0.4f}, {-1.0f, 0.08f}}, accent);
    part({{1.0f, 0.f}, {0.75f, -0.13f}, {-0.85f, -0.10f}, {-1.0f, 0.f}, {-0.85f, 0.10f}, {0.75f, 0.13f}}, body);  // fuselage
}

// Breaks `s` into at most `maxLines` lines no wider than `maxW` (and cuts very long words), so text can
// never run out of its box.
std::string App::wrapText(const std::string& s, unsigned size, float maxW, size_t maxLines) const {
    sf::Text probe(font_, ui::utf8(""), size);
    auto width = [&](const std::string& t) {
        probe.setString(ui::utf8(t));
        return probe.getLocalBounds().size.x;
    };
    std::vector<std::string> lines;
    std::string line;
    std::istringstream in(s);
    std::string word;
    while (in >> word) {
        while (width(word) > maxW && word.size() > 1) {  // single word wider than the box: split it
            size_t n = word.size();
            while (n > 1 && width(word.substr(0, n)) > maxW) --n;
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            lines.push_back(word.substr(0, n));
            word.erase(0, n);
        }
        const std::string cand = line.empty() ? word : line + " " + word;
        if (line.empty() || width(cand) <= maxW) {
            line = cand;
        } else {
            lines.push_back(line);
            line = word;
        }
    }
    if (!line.empty() || lines.empty()) lines.push_back(line);

    if (lines.size() > maxLines) {
        lines.resize(maxLines);
        std::string& last = lines.back();
        while (last.size() > 1 && width(last + "...") > maxW) ui::popChar(last);
        last += "...";
    }
    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out;
}

void App::setStatus(const std::string& msg, bool error) {
    const std::string wrapped = wrapText(msg, 18, 900.f, 3);
    const auto lines = static_cast<float>(1 + std::count(wrapped.begin(), wrapped.end(), '\n'));
    status_.emplace(font_, wrapped, 18, sf::Vector2f(50.f, 553.f - 24.f * (lines - 1.f)),
                    error ? sf::Color(255, 110, 110) : sf::Color(110, 230, 150));
    if (error) sfx_.play("error", 45.f);
}

void App::success(const std::string& msg) {
    setStatus(msg, false);
    sfx_.play("success", 55.f);
}

// ------------------------------------------------------------------ display settings

void App::loadSettings() {
    std::ifstream in("settings.txt");
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("window=", 0) == 0) {  // (older versions used "display=": ignored, the new default is "fit to screen")
            const std::string v = util::trim(line.substr(7));
            if (v == "windowed") mode_ = DisplayMode::Windowed;
            else if (v == "fullscreen") mode_ = DisplayMode::Fullscreen;
            else mode_ = DisplayMode::Maximized;
        } else if (line.rfind("sound=", 0) == 0) {
            sfx_.setEnabled(util::trim(line.substr(6)) != "off");
        }
    }
}

void App::saveSettings() const {
    std::ofstream out("settings.txt");
    if (!out) return;
    out << "window=" << (mode_ == DisplayMode::Windowed ? "windowed" : mode_ == DisplayMode::Fullscreen ? "fullscreen" : "maximized")
        << "\n";
    out << "sound=" << (sfx_.enabled() ? "on" : "off") << "\n";
}

void App::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    if (fullscreen_) {
        window_.create(sf::VideoMode::getDesktopMode(), cfg_.appName, sf::State::Fullscreen);
    } else {
        window_.create(sf::VideoMode({1000u, 650u}), cfg_.appName, sf::Style::Default, sf::State::Windowed);
        window_.setMinimumSize(sf::Vector2u(kMinW, kMinH));
    }
    window_.setFramerateLimit(60);
}

void App::applyDisplayMode(DisplayMode m) {
    if (m == DisplayMode::Fullscreen) {
        if (!fullscreen_) toggleFullscreen();
    } else {
        if (fullscreen_) toggleFullscreen();
        if (m == DisplayMode::Maximized) winutil::maximize(window_.getNativeHandle());
        else winutil::restore(window_.getNativeHandle());
    }
    mode_ = m;
    saveSettings();
}

// ----------------------------------------------------------- events / loop

void App::focusNext() {
    if (boxes_.empty()) return;
    size_t cur = boxes_.size();
    for (size_t i = 0; i < boxes_.size(); ++i)
        if (boxes_[i].focused()) cur = i;
    for (auto& b : boxes_) b.setFocus(false);
    boxes_[cur == boxes_.size() ? 0 : (cur + 1) % boxes_.size()].setFocus(true);
}

void App::handleEvent(const sf::Event& raw) {
    if (inIntro_) {  // the start-up video: a click or any key skips it, nothing else reacts
        if (raw.is<sf::Event::MouseButtonPressed>() || raw.is<sf::Event::KeyPressed>()) endIntro();
        return;
    }

    // The interface is drawn scaled to the window, so mouse positions must be converted back to
    // interface coordinates (1000x650 space) before widgets use them.
    sf::Event e = raw;
    if (const auto* mp = raw.getIf<sf::Event::MouseButtonPressed>()) {
        const sf::Vector2f p = window_.mapPixelToCoords(mp->position, uiView());
        e = sf::Event(sf::Event::MouseButtonPressed{
            mp->button, sf::Vector2i(static_cast<int>(std::lround(p.x)), static_cast<int>(std::lround(p.y)))});
    }

    for (auto& b : boxes_) b.handle(e);

    if (const auto* m = e.getIf<sf::Event::MouseButtonPressed>()) {
        if (m->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p(m->position);
            std::string clicked;
            for (const auto& b : buttons_) {
                if (b.button.hit(p)) {
                    clicked = b.id;
                    break;
                }
            }
            // onClick may rebuild the screen, so call it after the loop with a copy of the id
            if (!clicked.empty()) {
                sfx_.play("click", 50.f);
                onClick(clicked);
            }
        }
    } else if (const auto* k = e.getIf<sf::Event::KeyPressed>()) {
        if (k->code == sf::Keyboard::Key::F11 || (k->code == sf::Keyboard::Key::Escape && fullscreen_)) {
            applyDisplayMode(fullscreen_ ? DisplayMode::Windowed : DisplayMode::Fullscreen);
            if (screen_ == Screen::Settings) go(Screen::Settings);
        } else if (k->code == sf::Keyboard::Key::Tab) {
            focusNext();
        } else if (k->code == sf::Keyboard::Key::Enter && !enterId_.empty()) {
            onClick(std::string(enterId_));
        }
    }
}

sf::View App::uiView() const {
    // 1000x650 interface space, scaled uniformly (no stretching) and centred in the window
    const sf::Vector2f ws(window_.getSize());
    const float k = std::max(0.1f, std::min(ws.x / kLogicalW, ws.y / kLogicalH));
    return sf::View(sf::Vector2f(kLogicalW / 2.f, kLogicalH / 2.f), ws / k);
}

// The background: the cabin-window photo (cover-fitted, never stretched), two layers of cloud that drift past it at
// different speeds, and the wing cut-out on top, so the aeroplane seems to fly through the clouds.
void App::drawBackground(const sf::Vector2f& ws) {
    window_.setView(sf::View(sf::FloatRect({0.f, 0.f}, ws)));
    const float t = animClock_.getElapsedTime().asSeconds();
    if (bg_) {
        const sf::Vector2f ts(bgTex_.getSize());
        const float s = std::max(ws.x / ts.x, ws.y / ts.y);
        const float focusX = 0.5f, focusY = 0.58f;  // which part of the photo stays visible when it is cropped
        const sf::Vector2f pos(-(ts.x * s - ws.x) * focusX, -(ts.y * s - ws.y) * focusY);
        bg_->setScale({s, s});
        bg_->setPosition(pos);
        window_.draw(*bg_);

        if (cloudsOk_) {
            // the aeroplane flies to the upper left, so the clouds stream to the right and slightly down
            auto layer = [&](const sf::Texture& tex, float speed, float zoom, std::uint8_t alpha) {
                const sf::Vector2f tsz(tex.getSize());
                const float sc = zoom * ws.y / 760.f;
                const int w = static_cast<int>(ws.x / sc) + 2, h = static_cast<int>(ws.y / sc) + 2;
                const int left = static_cast<int>(tsz.x - std::fmod(t * speed, tsz.x));
                const int top = static_cast<int>(tsz.y - std::fmod(t * speed * 0.11f, tsz.y));
                sf::Sprite sp(tex);
                sp.setTextureRect(sf::IntRect({left, top}, {w, h}));
                sp.setScale({sc, sc});
                sp.setColor(sf::Color(255, 255, 255, alpha));
                window_.draw(sp);
            };
            layer(cloudFarTex_, 16.f, 0.85f, 150);
            layer(cloudNearTex_, 46.f, 1.25f, 175);
        }
        if (wingOk_) {  // the wing stays where it is: the clouds are behind it
            sf::Sprite wing(wingTex_);
            wing.setScale({s, s});
            wing.setPosition({pos.x + wingOffset_.x * s, pos.y + wingOffset_.y * s});
            window_.draw(wing);
        }
    }
    sf::RectangleShape tint(ws);
    tint.setFillColor(sf::Color(8, 20, 45, 55));
    window_.draw(tint);
    // soft vignette: darker at the top and bottom edges, so text and panels stay easy to read
    gradientRect(window_, sf::FloatRect({0.f, 0.f}, {ws.x, ws.y * 0.28f}), sf::Color(4, 12, 30, 120), sf::Color(4, 12, 30, 0));
    gradientRect(window_, sf::FloatRect({0.f, ws.y * 0.68f}, {ws.x, ws.y * 0.32f}), sf::Color(4, 12, 30, 0), sf::Color(4, 12, 30, 150));
}

void App::draw() {
    pollMail();

    const sf::Vector2f ws(window_.getSize());
    if (ws.x < 1.f || ws.y < 1.f) return;  // minimised
    ui::uiScale() = std::max(0.1f, std::min(ws.x / kLogicalW, ws.y / kLogicalH));
    const float t = animClock_.getElapsedTime().asSeconds();

    window_.clear(theme::bg);
    drawBackground(ws);

    // ---- start-up video: the extracted frames are shown "cover" style (no sound)
    if (inIntro_) {
        const float time = introClock_.getElapsedTime().asSeconds();
        const float dur = static_cast<float>(introFrames_) / introFps_;
        if (time >= dur) {
            endIntro();
        } else {
            const int idx = std::min(introFrames_ - 1, static_cast<int>(time * introFps_));
            if (idx != introShown_) {
                char name[32];
                std::snprintf(name, sizeof name, "frame_%04d.jpg", idx + 1);
                if (introTex_.loadFromFile(introDir_ + "/" + name)) {
                    introTex_.setSmooth(true);
                    intro_.emplace(introTex_);
                }
                introShown_ = idx;
            }
            if (intro_) {
                const sf::Vector2f ts(introTex_.getSize());
                const float s = std::max(ws.x / ts.x, ws.y / ts.y);
                const float fade = std::max(0.f, std::min({1.f, time / 0.4f, (dur - time) / 0.5f}));
                intro_->setScale({s, s});
                intro_->setPosition({(ws.x - ts.x * s) / 2.f, (ws.y - ts.y * s) / 2.f});
                intro_->setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255.f * fade)));
                window_.draw(*intro_);
            }
            // dark band at the bottom so the title is readable on any frame, and a thin progress line
            window_.setView(sf::View(sf::FloatRect({0.f, 0.f}, ws)));
            const float bandFade = std::max(0.f, std::min({1.f, time / 0.4f, (dur - time) / 0.5f}));
            gradientRect(window_, sf::FloatRect({0.f, ws.y * 0.58f}, {ws.x, ws.y * 0.42f}), sf::Color(0, 0, 0, 0),
                         sf::Color(0, 0, 0, static_cast<std::uint8_t>(185.f * bandFade)));
            sf::RectangleShape progress({ws.x * std::min(1.f, time / dur), 3.f});
            progress.setPosition({0.f, ws.y - 3.f});
            progress.setFillColor(sf::Color(120, 180, 255, 220));
            window_.draw(progress);

            window_.setView(uiView());
            if (introTitle_) {
                const float o = std::max(0.f, std::min({(time - 0.7f) / 0.7f, (dur - time) / 0.5f, 1.f}));
                introShadow_->setOpacity(o);
                introTitle_->setOpacity(o);
                introSub_->setOpacity(o);
                introShadow_->draw(window_);
                introTitle_->draw(window_);
                introSub_->draw(window_);
            }
            if (introHint_) introHint_->draw(window_);
            window_.display();
            return;
        }
    }

    // ---- the interface, in 1000x650 interface space scaled to the window
    const sf::View view = uiView();
    window_.setView(view);
    const sf::Vector2f vs = view.getSize(), vc = view.getCenter();
    const float left = vc.x - vs.x / 2.f, top = vc.y - vs.y / 2.f;

    // top bar (spans the full window width)
    gradientRect(window_, sf::FloatRect({left, top}, {vs.x, 56.f - top}), sf::Color(12, 30, 66, 240), sf::Color(6, 16, 38, 228));
    gradientRect(window_, sf::FloatRect({left, 56.f}, {vs.x, 2.f}), sf::Color(52, 120, 246, 40), sf::Color(120, 180, 255, 170), false);
    gradientRect(window_, sf::FloatRect({left, 58.f}, {vs.x, 8.f}), sf::Color(0, 0, 0, 60), sf::Color(0, 0, 0, 0));  // soft shadow under the bar

    // home screen: an aeroplane crosses the sky with a fading trail
    if (screen_ == Screen::Home) {
        const float x = -80.f + std::fmod(t * 55.f, 1160.f), y = 114.f + 9.f * std::sin(t * 0.9f);
        for (int i = 1; i <= 14; ++i) {
            sf::CircleShape dot(3.f - 0.15f * static_cast<float>(i));
            dot.setOrigin({dot.getRadius(), dot.getRadius()});
            dot.setPosition({x - 12.f - 9.f * static_cast<float>(i), y + 1.f});
            dot.setFillColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(150 - 10 * i)));
            window_.draw(dot);
        }
        drawPlane(window_, x, y, 17.f, 0.05f * std::cos(t * 0.9f), sf::Color(250, 252, 255), sf::Color(120, 180, 255));
    }

    // the aeroplane on the "Book a flight" page: it climbs across the sky with a fading contrail
    if (screen_ == Screen::SearchHome) {
        const float u = std::fmod(t * 0.085f, 1.f);                    // about 12 s per crossing
        const float fade = std::max(0.f, std::min({1.f, u / 0.08f, (1.f - u) / 0.10f}));
        const float x = 330.f + u * 720.f, y = 112.f - 20.f * u + 5.f * std::sin(t * 1.6f);
        const float bank = -0.16f + 0.05f * std::sin(t * 1.6f);
        for (int i = 1; i <= 18; ++i) {
            sf::CircleShape dot(3.2f - 0.15f * static_cast<float>(i));
            dot.setOrigin({dot.getRadius(), dot.getRadius()});
            dot.setPosition({x - 16.f - 9.f * static_cast<float>(i), y + 1.f + 1.4f * static_cast<float>(i)});
            dot.setFillColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(std::max(0.f, (160.f - 8.f * static_cast<float>(i)) * fade))));
            window_.draw(dot);
        }
        drawPlane(window_, x, y, 18.f, bank, sf::Color(250, 252, 255, static_cast<std::uint8_t>(255.f * fade)),
                  sf::Color(120, 180, 255, static_cast<std::uint8_t>(255.f * fade)));
    }

    for (const auto& pnl : panels_) {
        sf::ConvexShape shadow = ui::roundedRect(pnl.position + sf::Vector2f(0.f, 5.f), pnl.size, 12.f);
        shadow.setFillColor(theme::shadow);
        window_.draw(shadow);
        sf::ConvexShape r = ui::roundedRect(pnl.position, pnl.size, 10.f);
        r.setFillColor(theme::panelFill);
        r.setOutlineThickness(1.f);
        r.setOutlineColor(theme::panelEdge);
        window_.draw(r);
        sf::RectangleShape shine({pnl.size.x - 28.f, 1.f});  // faint highlight along the top edge
        shine.setPosition({pnl.position.x + 14.f, pnl.position.y + 1.f});
        shine.setFillColor(sf::Color(255, 255, 255, 26));
        window_.draw(shine);
    }
    for (const auto& d : deco_) window_.draw(*d);
    drawRouteMap();

    for (const auto& l : labels_) l.draw(window_);
    for (const auto& b : boxes_) b.draw(window_);

    const sf::Vector2f mouse = window_.mapPixelToCoords(sf::Mouse::getPosition(window_), view);
    for (auto& b : buttons_) {
        b.button.hover(mouse);
        b.button.draw(window_);
    }
    if (status_) {
        const sf::FloatRect b = status_->bounds();
        sf::RectangleShape back({b.size.x + 20.f, b.size.y + 14.f});
        back.setPosition({b.position.x - 10.f, b.position.y - 5.f});
        back.setFillColor(sf::Color(8, 20, 45, 215));
        window_.draw(back);
        status_->draw(window_);
    }

    // a small spinner while an e-mail is being sent
    if (mail_->state == 1) {
        for (int i = 0; i < 8; ++i) {
            const float a = 2.f * kPi * static_cast<float>(i) / 8.f;
            const float phase = std::fmod(t * 1.4f - static_cast<float>(i) / 8.f + 8.f, 1.f);
            sf::CircleShape dot(2.8f);
            dot.setOrigin({2.8f, 2.8f});
            dot.setPosition({972.f + 10.f * std::cos(a), 624.f + 10.f * std::sin(a)});
            dot.setFillColor(sf::Color(120, 180, 255, static_cast<std::uint8_t>(60 + 195 * (1.f - phase))));
            window_.draw(dot);
        }
    }

    // fade-in after every screen change
    const float since = screenClock_.getElapsedTime().asSeconds();
    if (since < 0.28f) {
        window_.setView(sf::View(sf::FloatRect({0.f, 0.f}, ws)));
        sf::RectangleShape veil(ws);
        veil.setFillColor(sf::Color(6, 14, 34, static_cast<std::uint8_t>(150.f * (1.f - since / 0.28f))));
        window_.draw(veil);
    }
    window_.display();
}

void App::run() {
    applyDisplayMode(mode_);  // maximize again now that the window is really on screen
    introClock_.restart();  // the video starts when the window is really on screen
    while (window_.isOpen()) {
        while (const std::optional event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window_.close();
            else handleEvent(*event);
        }
        draw();
    }
}

void App::endIntro() {
    inIntro_ = false;
    intro_.reset();
    screenClock_.restart();
}
