// Sends commands to the running level, to bring a test to a place or an event of the game.
//
// Only built with -DCONDEMNED_LAB_COMMANDS=ON, never for players. The commands come from the
// variable CONDEMNED_COMMANDS, one per line with the second to send it, counted from the first frame
// of the camera: "3|cmd msg player (teleport NAME)". See docs/reverse-engineering.md.

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "generated/default/condemned_pch.h"

extern "C" REX_FUNC(__imp__sub_8295BC30);

namespace {

constexpr u32 kEngineClient = 0x83203938;  // Address of the pointer to it.
constexpr u32 kRunCommand = 252;           // Offset in its table of functions.

struct Command {
  f64 second;
  std::string text;
  bool sent = false;
};

std::vector<Command> ReadCommands() {
  std::vector<Command> commands;
  const char* variable = std::getenv("CONDEMNED_COMMANDS");
  std::istringstream lines(variable ? variable : "");
  for (std::string line; std::getline(lines, line);) {
    if (const size_t bar = line.find('|'); bar != std::string::npos) {
      commands.push_back({std::atof(line.c_str()), line.substr(bar + 1)});
    }
  }
  return commands;
}

}  // namespace

// Calls the update of the camera of the player.
extern "C" REX_FUNC(sub_8295BC30) {
  __imp__sub_8295BC30(ctx, base);
  static const auto start = std::chrono::steady_clock::now();
  static std::vector<Command> commands = ReadCommands();
  const f64 now = std::chrono::duration<f64>(std::chrono::steady_clock::now() - start).count();
  for (Command& command : commands) {
    const u32 client = REX_LOAD_U32(kEngineClient);
    if (command.sent || now < command.second || !client) {
      continue;
    }
    command.sent = true;
    const PPCContext saved = ctx;
    ctx.r1.u32 -= 2048;  // The text goes on the stack of the game.
    const u32 text = ctx.r1.u32 + 512;
    std::memcpy(base + text, command.text.c_str(), command.text.size() + 1);
    ctx.r3.u64 = client;
    ctx.r4.u64 = text;
    ctx.ctr.u64 = REX_LOAD_U32(REX_LOAD_U32(client) + kRunCommand);
    REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
    ctx = saved;
  }
}
