#pragma once

// The aeroplane picture on the boarding pass, but ALIVE: it floats, banks gently and breathes inside its
// frame while light streaks of wind rush past it, so the plane looks like it is flying.
// It draws itself clipped to its own rectangle (a small view), so nothing ever leaves the frame.

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>

namespace ui {

class FlyingArt : public sf::Drawable {
public:
    FlyingArt(const sf::Texture& tex, sf::FloatRect area, const sf::Clock& clock)
        : tex_(&tex), area_(area), clock_(&clock) {}

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        const float t = clock_->getElapsedTime().asSeconds();
        const sf::View old = target.getView();

        // clip: a view that shows exactly this rectangle, drawn into exactly its pixels on the window
        const sf::Vector2f ws(target.getSize());
        const sf::Vector2i a = target.mapCoordsToPixel(area_.position, old);
        const sf::Vector2i b = target.mapCoordsToPixel(area_.position + area_.size, old);
        if (b.x <= a.x || b.y <= a.y || ws.x < 1.f || ws.y < 1.f) return;
        sf::View v(area_);
        v.setViewport(sf::FloatRect({static_cast<float>(a.x) / ws.x, static_cast<float>(a.y) / ws.y},
                                    {static_cast<float>(b.x - a.x) / ws.x, static_cast<float>(b.y - a.y) / ws.y}));
        target.setView(v);

        sf::RectangleShape back(area_.size);
        back.setPosition(area_.position);
        back.setFillColor(sf::Color::White);
        target.draw(back, states);

        // the plane: a slow float, a gentle bank and a slight "breathing" zoom
        const sf::Vector2f ts(tex_->getSize());
        const sf::Vector2f centre(area_.position.x + area_.size.x / 2.f, area_.position.y + area_.size.y / 2.f);
        const float zoom = (area_.size.x / ts.x) * (0.93f + 0.012f * std::sin(t * 0.9f));
        sf::Sprite plane(*tex_);
        plane.setOrigin({ts.x / 2.f, ts.y / 2.f});
        plane.setPosition({centre.x + 6.f * std::sin(t * 0.7f), centre.y + 5.f * std::sin(t * 1.3f + 0.6f)});
        plane.setScale({zoom, zoom});
        plane.setRotation(sf::degrees(1.3f * std::sin(t * 0.8f)));
        target.draw(plane, states);

        // streaks of wind: the plane flies up and to the right, so the air rushes down and to the left
        constexpr float kCos = 0.9397f, kSin = 0.3420f;  // 20 degrees
        const float travel = area_.size.x + 140.f;
        for (int i = 0; i < 10; ++i) {
            const float speed = 90.f + 34.f * static_cast<float>(i % 3);
            const float phase = std::fmod(t * speed / travel + 0.173f * static_cast<float>(i), 1.f);
            const float dist = phase * travel;
            const float len = 46.f + 16.f * static_cast<float>(i % 4);
            const float x = area_.position.x + area_.size.x + 40.f - dist * kCos;
            const float y = area_.position.y + area_.size.y * (0.06f + 0.092f * static_cast<float>(i)) + dist * kSin;
            const float fade = std::sin(3.14159265f * phase);
            sf::RectangleShape streak({len, 1.6f});
            streak.setOrigin({len, 0.8f});
            streak.setPosition({x, y});
            streak.setRotation(sf::degrees(-20.f));
            streak.setFillColor(sf::Color(120, 150, 215, static_cast<std::uint8_t>(95.f * fade)));
            target.draw(streak, states);
        }

        target.setView(old);
    }

    const sf::Texture* tex_;
    sf::FloatRect area_;
    const sf::Clock* clock_;
};

}  // namespace ui
