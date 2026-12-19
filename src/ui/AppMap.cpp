#include <algorithm>
#include <cmath>

#include "../models/Cities.hpp"
#include "App.hpp"
#include "Theme.hpp"

namespace th = theme;

namespace {
constexpr float kPi = 3.14159265358979f;

// Where an airport lies inside a map picture (picture pixels).
sf::Vector2f toPicture(const cities::City& c, bool pakistan, sf::Vector2f tex) {
    if (pakistan) return {static_cast<float>((c.lon - 59.0) / 20.0) * tex.x, static_cast<float>((38.5 - c.lat) / 16.0) * tex.y};
    return {static_cast<float>((c.lon + 180.0) / 360.0) * tex.x, static_cast<float>((85.0 - c.lat) / 145.0) * tex.y};
}
}  // namespace

// Chooses the part of the map picture that shows the whole route with a margin (zoomed in as far as possible).
void App::prepareRouteMap(const std::string& from, const std::string& to) {
    routeMap_ = RouteMap{};
    const cities::City* a = cities::find(from);
    const cities::City* b = cities::find(to);
    if (!a || !b) return;
    const bool pak = a->local && b->local;
    if (pak ? !pkOk_ : !worldOk_) return;

    const sf::Texture& tex = pak ? mapPkTex_ : mapWorldTex_;
    const sf::Vector2f ts(tex.getSize());
    const sf::FloatRect area({570.f, 95.f}, {400.f, 260.f});
    const float aspect = area.size.x / area.size.y;

    const sf::Vector2f pa = toPicture(*a, pak, ts), pb = toPicture(*b, pak, ts);
    const sf::Vector2f mid((pa.x + pb.x) / 2.f, (pa.y + pb.y) / 2.f);
    const float bw = std::fabs(pa.x - pb.x), bh = std::fabs(pa.y - pb.y);

    float cw = std::max({bw * 1.7f, bh * 1.7f * aspect, pak ? ts.x * 0.45f : 640.f});
    cw = std::min(cw, ts.x);
    float ch = cw / aspect;
    if (ch > ts.y) {
        ch = ts.y;
        cw = ch * aspect;
    }
    const float x0 = std::clamp(mid.x - cw / 2.f, 0.f, ts.x - cw), y0 = std::clamp(mid.y - ch / 2.f, 0.f, ts.y - ch);

    routeMap_.active = true;
    routeMap_.pakistan = pak;
    routeMap_.area = area;
    routeMap_.crop = sf::FloatRect({x0, y0}, {cw, ch});
    auto toScreen = [&](sf::Vector2f p) {
        return sf::Vector2f(area.position.x + (p.x - x0) / cw * area.size.x, area.position.y + (p.y - y0) / ch * area.size.y);
    };
    routeMap_.from = toScreen(pa);
    routeMap_.to = toScreen(pb);
}

// Draws the map picture, a dotted route with moving glow, the airports and a small aeroplane flying along the route.
void App::drawRouteMap() {
    if (!routeMap_.active) return;
    const float t = animClock_.getElapsedTime().asSeconds();
    const sf::FloatRect& area = routeMap_.area;
    const sf::FloatRect& crop = routeMap_.crop;

    sf::RectangleShape sea(area.size);
    sea.setPosition(area.position);
    sea.setFillColor(sf::Color(9, 22, 52));
    sea.setOutlineThickness(1.f);
    sea.setOutlineColor(sf::Color(120, 180, 255, 120));
    window_.draw(sea);

    sf::Sprite map(routeMap_.pakistan ? mapPkTex_ : mapWorldTex_);
    map.setTextureRect(sf::IntRect({static_cast<int>(crop.position.x), static_cast<int>(crop.position.y)},
                                   {static_cast<int>(crop.size.x), static_cast<int>(crop.size.y)}));
    map.setPosition(area.position);
    map.setScale({area.size.x / crop.size.x, area.size.y / crop.size.y});
    window_.draw(map);

    const sf::Vector2f p0 = routeMap_.from, p2 = routeMap_.to;
    const float dx = p2.x - p0.x, dy = p2.y - p0.y, len = std::max(1.f, std::hypot(dx, dy));
    sf::Vector2f nrm(-dy / len, dx / len);
    if (nrm.y > 0) nrm = {-nrm.x, -nrm.y};  // the route bulges upwards
    const sf::Vector2f p1((p0.x + p2.x) / 2.f + nrm.x * 0.24f * len, (p0.y + p2.y) / 2.f + nrm.y * 0.24f * len);
    auto bez = [&](float u) {
        const float a = (1 - u) * (1 - u), b = 2 * (1 - u) * u, c = u * u;
        return sf::Vector2f(a * p0.x + b * p1.x + c * p2.x, a * p0.y + b * p1.y + c * p2.y);
    };

    // dotted route with a glow that travels along it
    const int n = 48;
    for (int i = 0; i <= n; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(n);
        const sf::Vector2f p = bez(u);
        const float glow = 0.5f + 0.5f * std::sin(2.f * kPi * (u * 3.f - t * 0.8f));
        sf::CircleShape dot(2.1f);
        dot.setOrigin({2.1f, 2.1f});
        dot.setPosition(p);
        dot.setFillColor(sf::Color(255, 214, 110, static_cast<std::uint8_t>(80 + 160 * glow)));
        window_.draw(dot);
    }

    // airports: origin (green) and destination (gold, pulsing ring)
    auto marker = [&](sf::Vector2f p, sf::Color c, bool pulse) {
        if (pulse) {
            const float k = std::fmod(t * 0.9f, 1.f);
            sf::CircleShape ring(5.f + 9.f * k);
            ring.setOrigin({ring.getRadius(), ring.getRadius()});
            ring.setPosition(p);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(1.5f);
            ring.setOutlineColor(sf::Color(c.r, c.g, c.b, static_cast<std::uint8_t>(200 * (1.f - k))));
            window_.draw(ring);
        }
        sf::CircleShape core(5.f);
        core.setOrigin({5.f, 5.f});
        core.setPosition(p);
        core.setFillColor(c);
        core.setOutlineThickness(1.5f);
        core.setOutlineColor(sf::Color::White);
        window_.draw(core);
    };
    marker(p0, sf::Color(90, 220, 140), false);
    marker(p2, th::gold, true);

    // the aeroplane flies from the origin to the destination, again and again
    const float u = std::fmod(t * 0.17f, 1.f);
    const sf::Vector2f pos = bez(u);
    const sf::Vector2f tan(2 * (1 - u) * (p1.x - p0.x) + 2 * u * (p2.x - p1.x), 2 * (1 - u) * (p1.y - p0.y) + 2 * u * (p2.y - p1.y));
    drawPlane(window_, pos.x, pos.y, 9.f, std::atan2(tan.y, tan.x), sf::Color::White, sf::Color(255, 214, 110));
}
