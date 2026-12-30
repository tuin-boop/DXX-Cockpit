#pragma once

// Keep every legacy 0..8 setting exactly representable. Desktop uses the
// full SDL_mixer and HMP gain range. Quest has its own gain controls.
namespace music_gain {
#if defined(DXX_DESCENTQUEST)
inline constexpr int full=8;
#else
inline constexpr int full=128;
#endif
inline constexpr int legacy_step=full/8;
}
