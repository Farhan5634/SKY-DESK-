#pragma once

// Colours shared by every screen.

#include <SFML/Graphics.hpp>

namespace theme {

inline const sf::Color bg{18, 20, 30};
inline const sf::Color blue{52, 120, 246};
inline const sf::Color gray{80, 86, 110};
inline const sf::Color slate{60, 70, 100};
inline const sf::Color red{190, 60, 60};
inline const sf::Color darkRed{150, 55, 55};
inline const sf::Color green{40, 160, 90};
inline const sf::Color white{255, 255, 255};
inline const sf::Color muted{170, 175, 195};
inline const sf::Color navy{27, 49, 124};
inline const sf::Color paper{248, 251, 254};
inline const sf::Color gold{216, 176, 74};
inline const sf::Color silver{196, 207, 230};
inline const sf::Color sky{120, 180, 255};
inline const sf::Color cardFill{10, 24, 52, 215};
inline const sf::Color hoverVeil{40, 70, 130, 30};  // nearly transparent button laid over a card (gives the hover effect)

inline const sf::Color panelFill{8, 20, 45, 190};     // dark glass panels
inline const sf::Color panelEdge{120, 180, 255, 80};
inline const sf::Color shadow{0, 0, 0, 55};

}  // namespace theme
