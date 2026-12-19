#pragma once

// Short interface sounds (screen change, click, success, error). Missing files or a missing sound card
// are ignored, so the program also runs silently.

#include <SFML/Audio.hpp>

#include <map>
#include <memory>
#include <optional>
#include <string>

class SoundFx {
public:
    void load(const std::string& name, const std::string& path) {
        auto item = std::make_unique<Item>();
        if (!item->buffer.loadFromFile(path)) return;
        item->sound.emplace(item->buffer);
        items_[name] = std::move(item);
    }

    void play(const std::string& name, float volume = 60.f) {
        if (!enabled_) return;
        const auto it = items_.find(name);
        if (it == items_.end() || !it->second->sound) return;
        it->second->sound->setVolume(volume);
        it->second->sound->play();
    }

    void setEnabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }

private:
    struct Item {
        sf::SoundBuffer buffer;
        std::optional<sf::Sound> sound;
    };
    std::map<std::string, std::unique_ptr<Item>> items_;
    bool enabled_ = true;
};
