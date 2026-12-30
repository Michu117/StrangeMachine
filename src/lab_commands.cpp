// Sends commands to the running level, to bring a test to a place or an event of the game.
//
// Only built with -DCONDEMNED_LAB_COMMANDS=ON, never for players. The commands come from the
// variable CONDEMNED_COMMANDS, one per line with the second to send it, counted from the first frame
// of the camera: "3|cmd msg player (teleport NAME)". "2|move X Y Z TO_X TO_Y TO_Z" moves what stands
// exactly at a position, such as a teleport point. See docs/reverse-engineering.md.

#include <fcntl.h>
#include <unistd.h>

#include <array>
#include <bit>
#include <chrono>
#include <cstdio>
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

// Replaces a position everywhere in the memory of the game. Reads through /proc, which skips the
// pages that are not there.
void Move(u8* base, const std::array<f32, 6>& numbers) {
  std::array<u32, 6> raw;
  for (size_t i = 0; i < 6; ++i) {
    raw[i] = std::byteswap(std::bit_cast<u32>(numbers[i]));
  }
  const int memory = open("/proc/self/mem", O_RDONLY);
  std::vector<u32> page(16384);
  int count = 0;
  for (u64 at = 0x10000; at < 0xC0000000; at += 65536) {
    const auto place = reinterpret_cast<u64>(base) + at;
    if (pread(memory, page.data(), 65536, static_cast<off_t>(place)) != 65536) {
      continue;
    }
    for (size_t i = 0; i + 3 <= page.size(); ++i) {
      if (page[i] == raw[0] && page[i + 1] == raw[1] && page[i + 2] == raw[2]) {
        std::memcpy(base + at + 4 * i, &raw[3], 12);
        ++count;
      }
    }
  }
  close(memory);
  std::fprintf(stderr, "lab: moved %d positions\n", count);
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
    std::array<f32, 6> n;
    if (std::sscanf(command.text.c_str(), "move %f %f %f %f %f %f", &n[0], &n[1], &n[2], &n[3], &n[4], &n[5]) == 6) {
      Move(base, n);
      continue;
    }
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
