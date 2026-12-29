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
  kPlayerName,
  kSensitivity,
  kCard,
  kNoCard,
  kResolution,
  kAntialiasing,
  kLayeredEffects,
  kOriginal,
  kFrameRate,
  kStutterHelp,
  kEffectsHelp,
  kGraphics,
  kFieldOfView,
  kScreenShape,
  kScreenShapeHelp,
  kControls,
  kDefaultKeys,
  kPressKey,
  kForward,
  kBackward,
  kLeft,
  kRight,
  kRun,
  kUse,
  kFlashlight,
  kTools,
  kAmmo,
  kAttack,
  kBlock,
  kKick,
  kTaser,
  kMelee,
  kFinish1,
  kFinish2,
  kFinish3,
  kFinish4,
  kLeftButton,
  kRightButton,
  kMiddleButton,
  kButton4,
  kButton5,
  kSpace,
  kEnter,
  kArrowUp,
  kArrowDown,
  kArrowLeft,
  kArrowRight,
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
  // Making the game from the disc. {0} is a file.
  kBuilding,
  kBuildHelp,
  kBuildHelpPhone,
  kMakeGame,
  kBuildFailed,
  kTouch,
  kButtonSize,
  kButtonOpacity,
  kTouchSpeed,
  kArrange,
  kArrangeHelp,
  kDone,
  kDefaultPlaces,
  kBackUp,
  kRestore,
  kRestoreQuestion,
  kReplace,
  kBackedUp,
  kBackedUpHelp,
  kRestored,
  kNothingToBackUp,
  kBackupFailed,
  kNotABackup,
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
