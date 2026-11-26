#pragma once

#include <QString>

inline const QString GAME_VERSION = QStringLiteral("v0.7b");
inline const QString AUTHOR_NICK = QStringLiteral("dyadyabuzyaka");

inline constexpr int DESIGN_W = 1280;
inline constexpr int DESIGN_H = 720;
inline constexpr int FPS = 60;

inline constexpr int TARGET_SCORE = 100;
inline constexpr double PLAYER_HIT_HALF = 34.0;

inline constexpr double END_FADE_DELAY_SECONDS = 2.0;
inline constexpr double END_FADE_SECONDS = 6.0;

inline constexpr int FX_MAX_PER_FRAME = 4;
