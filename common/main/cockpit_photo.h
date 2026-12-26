#pragma once
#include <string>
namespace pyro {
std::string pick_photo();
bool set_photo(const std::string &path);
inline bool media_suspended=false;
bool playable(const std::string &path);
bool open_media(const std::string &path);
void close_media();
void invalidate_media();
void play_media(bool active,int volume);
const void *media_frame(bool force);
inline constexpr int media_w=512,media_h=360;
}
