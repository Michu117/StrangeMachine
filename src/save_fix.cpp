// Fixes a bug of the original game that wrote saves it could not load ("corrupt").
//
// A save is first built in a stream of 65524 byte chunks. After each object the game goes
// back to fill in the header of the object, then forward again to its end. If that end was
// also the end of the last chunk, the seek failed, the game ignored it, and the next object
// overwrote this one. See docs/progress.md.

#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace {

using Words = rex::memory::MappedPtr<rex::be_u32>;

// Offsets in 32 bit words.
constexpr int kStreamIterator = 1;     // Address of the chunk iterator.
constexpr int kStreamPositionLow = 5;  // Low half of the 64 bit position.
constexpr int kIteratorCursor = 1;     // Address of the next byte in the chunk.

}  // namespace

// The seek of the stream. Returns 0 on success.
REX_DETOUR(sub_821D9AD8, u32, (Words stream, u64 position)) {
  const u32 result = original(stream, position);
  // The end of the last chunk is a valid place: a write there adds a chunk. Go to the byte
  // before it, which the original can do, and step over that byte.
  if (result == 0 || position == 0 || position > 0xFFFFFFFFu ||
      original(stream, position - 1) != 0) {
    return result;
  }
  auto* memory = reinterpret_cast<u8*>(stream.GetHostPtr()) - stream.GetGuestAddress();
  auto* iterator = reinterpret_cast<rex::be_u32*>(memory + u32(stream[kStreamIterator]));
  iterator[kIteratorCursor] = u32(iterator[kIteratorCursor]) + 1;
  stream[kStreamPositionLow] = static_cast<u32>(position);
  return 0;
}
