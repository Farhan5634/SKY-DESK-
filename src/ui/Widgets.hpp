#pragma once

// Small reusable SFML 3 widgets: Label, Button, TextBox, Panel.
//
// Resolution independence: App draws the interface in a fixed 1000x650 coordinate space and scales
// it to the window. uiScale() is that scale (window pixels per interface unit). Every widget draws
// its text with a character size of (size * scale) and scales the glyphs back down, so the text is
// always rasterised at the real screen pixel size and stays sharp at any window size.

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace ui {

// std::string (UTF-8) -> sf::String, so characters such as the arrow or the middle dot display correctly
inline sf::String utf8(const std::string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

inline float& uiScale() {
    static float k = 1.f;
    return k;
}

// Applies the current scale to a text object whose logical size is `base`.
inline void applyTextScale(sf::Text& text, unsigned base, float& applied) {
    const float k = uiScale();
    if (k == applied) return;
    applied = k;
    const unsigned px = std::max(1u, static_cast<unsigned>(std::lround(static_cast<float>(base) * k)));
    text.setCharacterSize(px);
    const float s = static_cast<float>(base) / static_cast<float>(px);
    text.setScale({s, s});
}

// Removes the last CHARACTER (not the last byte) of a UTF-8 string, so characters such as the arrow
// (3 bytes) are never cut in half when text is shortened with "...".
inline void popChar(std::string& s) {
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    if (!s.empty()) s.pop_back();
}

// A rectangle with rounded corners (convex shape): used for panels, cards, buttons and text boxes.
inline sf::ConvexShape roundedRect(sf::Vector2f pos, sf::Vector2f size, float radius, int seg = 6) {
    const float r = std::max(0.f, std::min(radius, std::min(size.x, size.y) / 2.f));
    const float pi = 3.14159265f;
    sf::ConvexShape s(static_cast<std::size_t>(4 * (seg + 1)));
    const sf::Vector2f c[4] = {{pos.x + size.x - r, pos.y + r},
                               {pos.x + size.x - r, pos.y + size.y - r},
                               {pos.x + r, pos.y + size.y - r},
                               {pos.x + r, pos.y + r}};
    const float start[4] = {-90.f, 0.f, 90.f, 180.f};
    std::size_t n = 0;
    for (int k = 0; k < 4; ++k) {
        for (int i = 0; i <= seg; ++i) {
            const float a = (start[k] + 90.f * static_cast<float>(i) / static_cast<float>(seg)) * pi / 180.f;
            s.setPoint(n++, {c[k].x + r * std::cos(a), c[k].y + r * std::sin(a)});
        }
    }
    return s;
}

// ------------------------------------------------------------------ Label
class Label {
public:
    // maxWidth > 0: the text is shrunk (down to size 10) and, if still too wide, cut with "..." so it
    // can never run outside its box. draw() also re-checks the real on-screen width and squeezes the
    // text a little if the screen scale made it wider than its box.
    Label(const sf::Font& font, const std::string& text, unsigned size, sf::Vector2f pos, sf::Color color,
          float maxWidth = 0.f)
        : text_(font, utf8(text), size), base_(size), maxW_(maxWidth), alpha_(color.a) {
        text_.setPosition(pos);
        text_.setFillColor(color);
        if (maxWidth > 0.f) fit(text, maxWidth * 0.98f);
    }
    void draw(sf::RenderTarget& target) const {
        applyTextScale(text_, base_, applied_);
        if (maxW_ > 0.f) {
            const float w = text_.getLocalBounds().size.x * text_.getScale().x;
            if (w > maxW_ + 0.5f)
                text_.setScale({text_.getScale().x * std::max(0.8f, maxW_ / w), text_.getScale().y});
        }
        target.draw(text_);
    }
    sf::FloatRect bounds() const {
        applyTextScale(text_, base_, applied_);
        return text_.getGlobalBounds();
    }
    // 0..1 multiplies the colour's own transparency (used to fade the start-up title in and out)
    void setOpacity(float f) {
        sf::Color c = text_.getFillColor();
        c.a = static_cast<std::uint8_t>(static_cast<float>(alpha_) * std::max(0.f, std::min(1.f, f)));
        text_.setFillColor(c);
    }

private:
    void fit(const std::string& original, float maxW) {
        while (base_ > 10 && text_.getLocalBounds().size.x > maxW) text_.setCharacterSize(--base_);
        if (text_.getLocalBounds().size.x <= maxW) return;
        std::string cut = original;
        while (cut.size() > 1) {
            popChar(cut);
            text_.setString(utf8(cut + "..."));
            if (text_.getLocalBounds().size.x <= maxW) return;
        }
    }

    mutable sf::Text text_;
    unsigned base_;
    float maxW_;
    std::uint8_t alpha_;
    mutable float applied_ = 1.f;
};

// ------------------------------------------------------------------ Panel (dark translucent box)
struct Panel {
    sf::Vector2f position;
    sf::Vector2f size;
    Panel(sf::Vector2f p, sf::Vector2f s) : position(p), size(s) {}
};

// ------------------------------------------------------------------ Button
class Button {
public:
    Button(const sf::Font& font, const std::string& label, sf::Vector2f pos, sf::Vector2f size, sf::Color color)
        : rect_(roundedRect(pos, size, std::min(8.f, size.y / 2.f))),
          text_(font, utf8(label), size.y < 40.f ? 16u : 18u),
          base_(color),
          maxTextW_(size.x - 20.f) {
        rect_.setFillColor(base_);
        if (base_.a > 100) {  // solid buttons get a fine light edge; the see-through hover layers over cards do not
            rect_.setOutlineThickness(1.f);
            rect_.setOutlineColor(sf::Color(255, 255, 255, 38));
        }

        // shrink the text until it fits inside the button; if it still does not, cut it with "..."
        unsigned s = text_.getCharacterSize();
        while (s > 11 && text_.getLocalBounds().size.x > maxTextW_) text_.setCharacterSize(--s);
        if (text_.getLocalBounds().size.x > maxTextW_) {
            std::string shown = label;
            while (shown.size() > 1) {
                popChar(shown);
                text_.setString(utf8(shown + "..."));
                if (text_.getLocalBounds().size.x <= maxTextW_) break;
            }
        }
        textSize_ = s;

        const sf::FloatRect b = text_.getLocalBounds();
        // wide buttons (list rows) are left-aligned, small ones are centred
        const float tx = size.x > 400.f ? pos.x + 16.f - b.position.x : pos.x + (size.x - b.size.x) / 2.f - b.position.x;
        const float ty = pos.y + (size.y - b.size.y) / 2.f - b.position.y;
        text_.setPosition({tx, ty});
        text_.setFillColor(sf::Color::White);
    }

    bool hit(sf::Vector2f p) const { return rect_.getGlobalBounds().contains(p); }

    void hover(sf::Vector2f p) {
        if (hit(p)) {
            auto up = [](std::uint8_t v) { return static_cast<std::uint8_t>(std::min(255, v + 30)); };
            rect_.setFillColor(sf::Color(up(base_.r), up(base_.g), up(base_.b), base_.a));
        } else {
            rect_.setFillColor(base_);
        }
    }

    void draw(sf::RenderTarget& target) const {
        applyTextScale(text_, textSize_, applied_);
        const float w = text_.getLocalBounds().size.x * text_.getScale().x;
        if (w > maxTextW_ + 0.5f)  // safety net: never wider than the button
            text_.setScale({text_.getScale().x * std::max(0.8f, maxTextW_ / w), text_.getScale().y});
        target.draw(rect_);
        target.draw(text_);
    }

private:
    sf::ConvexShape rect_;
    mutable sf::Text text_;
    sf::Color base_;
    float maxTextW_;
    unsigned textSize_ = 18;
    mutable float applied_ = 1.f;
};

// ------------------------------------------------------------------ TextBox
class TextBox {
public:
    TextBox(const sf::Font& font, const std::string& placeholder, sf::Vector2f pos, float width, bool password = false,
            size_t maxChars = 80)
        : font_(&font), placeholder_(placeholder), pos_(pos), width_(width), password_(password), maxChars_(maxChars) {}

    const std::string& value() const { return value_; }
    void setValue(const std::string& v) { value_ = v.substr(0, maxChars_); }
    bool focused() const { return focused_; }
    void setFocus(bool f) {
        focused_ = f;
        if (f) caret_.restart();
    }

    // Mouse positions in `e` must already be in interface coordinates (App converts them).
    void handle(const sf::Event& e) {
        if (const auto* m = e.getIf<sf::Event::MouseButtonPressed>()) {
            if (m->button == sf::Mouse::Button::Left) setFocus(area().contains(sf::Vector2f(m->position)));
            return;
        }
        if (!focused_) return;

        if (const auto* t = e.getIf<sf::Event::TextEntered>()) {
            const char32_t u = t->unicode;
            if (u == 8) {
                if (!value_.empty()) value_.pop_back();  // backspace
            } else if (u >= 32 && u < 127 && value_.size() < maxChars_) {
                value_.push_back(static_cast<char>(u));
            }
        } else if (const auto* k = e.getIf<sf::Event::KeyPressed>()) {
            if (k->control && k->code == sf::Keyboard::Key::V) {  // Ctrl+V paste
                for (char c : sf::Clipboard::getString().toAnsiString())
                    if (c >= 32 && c < 127 && value_.size() < maxChars_) value_.push_back(c);
            }
        }
    }

    void draw(sf::RenderTarget& target) const {
        if (focused_) {  // soft glow around the box that has the cursor
            sf::ConvexShape glow = roundedRect({pos_.x - 3.f, pos_.y - 3.f}, {width_ + 6.f, kHeight + 6.f}, 9.f);
            glow.setFillColor(sf::Color(52, 120, 246, 45));
            target.draw(glow);
        }
        sf::ConvexShape box = roundedRect(pos_, {width_, kHeight}, 6.f);
        box.setFillColor(sf::Color(10, 20, 44, 235));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(focused_ ? sf::Color(80, 150, 255) : sf::Color(100, 112, 146));
        target.draw(box);

        // An empty box ALWAYS shows its hint text (even while it has the cursor), so the user can see what to type.
        const bool showPlaceholder = value_.empty();
        const bool blink = focused_ && (caret_.getElapsedTime().asMilliseconds() / 500) % 2 == 0;
        std::string shown = showPlaceholder ? placeholder_ : (password_ ? std::string(value_.size(), '*') : value_);
        if (!showPlaceholder && blink) shown += '|';

        // rasterise at the real screen size (see the note at the top of this file)
        const float k = uiScale();
        const unsigned px = std::max(1u, static_cast<unsigned>(std::lround(18.f * k)));
        const float s = 18.f / static_cast<float>(px);
        sf::Text text(*font_, utf8(shown), px);
        text.setScale({s, s});
        text.setFillColor(showPlaceholder ? sf::Color(140, 148, 175) : sf::Color::White);

        // never wider than the box: typed text keeps its END visible, a placeholder is cut with "..."
        if (showPlaceholder) {
            std::string cut = shown;
            while (cut.size() > 3 && text.getLocalBounds().size.x * s > width_ - 26.f) {
                cut.pop_back();
                shown = cut + "...";
                text.setString(utf8(shown));
            }
        } else {
            while (shown.size() > 1 && text.getLocalBounds().size.x * s > width_ - 20.f) {
                shown.erase(0, 1);
                text.setString(utf8(shown));
            }
        }
        text.setPosition({pos_.x + (showPlaceholder ? 16.f : 10.f), pos_.y + 8.f});
        target.draw(text);
        if (showPlaceholder && blink) {  // thin cursor at the left edge, hint text stays readable
            sf::RectangleShape caret({2.f, 24.f});
            caret.setPosition({pos_.x + 10.f, pos_.y + 9.f});
            caret.setFillColor(sf::Color::White);
            target.draw(caret);
        }
    }

private:
    static constexpr float kHeight = 42.f;

    sf::FloatRect area() const { return sf::FloatRect(pos_, sf::Vector2f(width_, kHeight)); }

    const sf::Font* font_;
    std::string placeholder_;
    sf::Vector2f pos_;
    float width_;
    bool password_;
    size_t maxChars_;
    bool focused_ = false;
    std::string value_;
    sf::Clock caret_;
};

}  // namespace ui
