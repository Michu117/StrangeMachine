// The words of our own windows, in the languages of the disc.

#pragma once

#include <span>

#include <rex/types.h>

namespace condemned {

enum class Text {
  kPlay,
  kSettings,
  kQuit,
  kBack,
  kCancel,
  kLauncher,
  kQuitQuestion,
  kChooseHelp,
  kChooseImage,
  kDiscFilter,
  kAllFiles,
  kChecking,
  kCopying,
  kLanguage,
  kSensitivity,
  kCard,
  kNoCard,
  kFullscreen,
  kShowFirst,
  kShowFirstHelp,
  kDialogFailed,
  kDialogFailedHelp,
  kSaveFailed,
  // Install errors. {0} and {1} are filled in.
  kNotADisc,
  kWrongDisc,
  kDamaged,
  kNoSpace,
  kCannotWrite,
  kFolderInUse,
  kInternal,
  kCount,
};

struct Language {
  const char* id;  // XLanguage ID, the value of kernel.user_language.
  const char* name;
};

// The languages on the disc, English first.
std::span<const Language> GetLanguages();

// The text in the language the game is set to, or in English for a language we do not have.
const char* GetText(Text text);

}  // namespace condemned
