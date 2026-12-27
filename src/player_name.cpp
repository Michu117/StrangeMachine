// The name of the player, which the game gets instead of the fixed "User" of the SDK.
//
// Saves belong to the user ID of the SDK, not to the name, so another name keeps them.

#include "player_name.h"

#include <algorithm>

#include <rex/memory/mapped_ptr.h>
#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

std::string g_name = kDefaultPlayerName;  // Latin-1.

}  // namespace

void SetPlayerName(std::string_view name) {
  std::string clean;
  for (size_t i = 0; i < name.size() && clean.size() < kPlayerNameLength; ++i) {
    const auto byte = static_cast<unsigned char>(name[i]);
    unsigned character = byte;
    if (byte >= 0x80) {
      // Latin-1 beyond ASCII is two bytes in UTF-8, and the first is C2 or C3.
      if ((byte != 0xC2 && byte != 0xC3) || i + 1 >= name.size()) {
        continue;
      }
      character = (byte & 0x03u) << 6 | (static_cast<unsigned char>(name[++i]) & 0x3Fu);
    }
    if (IsPlayerNameCharacter(character) && !(clean.empty() && character == ' ')) {
      clean += static_cast<char>(character);
    }
  }
  clean.erase(clean.find_last_not_of(' ') + 1);
  g_name = clean.empty() ? kDefaultPlayerName : clean;
}

}  // namespace condemned

// XamUserGetName.
REX_DETOUR(sub_82B5A670, u32, (u32 user, rex::memory::MappedPtr<char> buffer, u32 size)) {
  const u32 result = original(user, buffer, size);
  if (result == 0 && buffer && size > 0) {
    const size_t length = std::min<size_t>(condemned::g_name.size(), size - 1);
    char* out = buffer.GetHostPtr();
    std::copy_n(condemned::g_name.data(), length, out);
    out[length] = '\0';
  }
  return result;
}
