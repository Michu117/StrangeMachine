// The name of the player, which the game gets instead of the fixed "User" of the SDK.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace condemned {

constexpr const char* kDefaultPlayerName = "User";
constexpr size_t kPlayerNameLength = 15;  // The console allows this many, and the game has room for no more.

// Whether the game can show the character: those of Latin-1, which its languages use.
constexpr bool IsPlayerNameCharacter(unsigned character) {
  return (character >= 0x20 && character < 0x7F) || (character > 0xA0 && character <= 0xFF);
}

// Takes UTF-8. Leaves out what the game cannot show, and uses the default for an empty name.
// Call it only while no game runs.
void SetPlayerName(std::string_view name);

}  // namespace condemned
