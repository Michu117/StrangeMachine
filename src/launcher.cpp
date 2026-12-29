// The window shown before the game: installs the disc, changes settings and starts the game.

#include "launcher.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

#include <imgui.h>

#include <rex/app/app.h>
#include <rex/path_settings.h>
#include <rex/platform.h>
#include <rex/string/text.h>

#include "graphics_card.h"
#include "key_bindings.h"
#include "mouse_look.h"
#include "pad_navigation.h"
#include "player_name.h"
#include "progress_backup.h"
#include "touch_controls.h"
#include "wide_screen.h"

namespace condemned {
namespace {

constexpr ImGuiConfigFlags kNavigation =
    ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;

bool IsBackPressed() {
  return ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
         ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
}

// Keeps a choice of the player. The runtime layer also wins over the command line, and only
// values of that layer and the config file are saved.
template <typename Setting, typename T>
void Choose(Setting& setting, const T& value) {
  static_cast<void>(setting.Set(rex::SettingLayer::kRuntime, value));
}

// Puts the keyboard focus on the item drawn next, until it has it: the first frames of the window
// cannot take it.
class FirstItem {
 public:
  explicit FirstItem(bool& wanted) : wanted_(wanted) {
    if (wanted_) {
      ImGui::SetKeyboardFocusHere();
    }
  }
  ~FirstItem() {
    if (wanted_ && ImGui::IsItemFocused()) {
      ImGui::SetNavCursorVisible(true);
      wanted_ = false;
    }
  }

 private:
  bool& wanted_;
};

// Keeps a name to the characters and the length that the game can take.
int LimitName(ImGuiInputTextCallbackData* data) {
  if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter) {
    return IsPlayerNameCharacter(data->EventChar) ? 0 : 1;
  }
  size_t count = 0;
  for (int i = 0; i < data->BufTextLen; ++i) {
    // A byte 10xxxxxx belongs to the character before it.
    if ((data->Buf[i] & 0xC0) != 0x80 && ++count > kPlayerNameLength) {
      data->DeleteChars(i, data->BufTextLen - i);
    }
  }
  return 0;
}

}  // namespace

Launcher::Launcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input, art::Fonts fonts,
                   LauncherSettings& settings, ControlSettings& controls, std::filesystem::path game_folder)
    : ui_(ui),
      input_(input),
      settings_(settings),
      controls_(controls),
      game_folder_(std::move(game_folder)),
      fonts_(fonts),
      page_(!IsGameFolder(game_folder_) ? Page::kInstall
            : IsSetupProgram()          ? Page::kBuild
                                        : Page::kMain) {
  if (page_ == Page::kBuild) {
    build_.Start(game_folder_);  // The files are here, but this version did not make the game yet.
  }
  // ImGui reads this before it draws a frame, so it stays on while the launcher lives.
  ImGuiIO& io = ui_.GetImGuiIO();
  flags_before_ = io.ConfigFlags;
  io.ConfigFlags |= kNavigation;
  io.ConfigNavEscapeClearFocusItem = false;
}

Launcher::~Launcher() {
  if (page_ == Page::kGraphics || page_ == Page::kSettings || page_ == Page::kControls ||
      page_ == Page::kTouch) {
    Save();  // The player closed the window from one of these pages.
  }
  ui_.GetImGuiIO().ConfigNavEscapeClearFocusItem = true;
  ReleasePad(ui_.GetImGuiIO());
  ui_.GetImGuiIO().ConfigFlags = flags_before_;
}

void Launcher::Save() {
  if (auto saved = rex::app::SaveSettings(); !saved) {
    ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kSaveFailed), saved.error().message);
  }
}

void Launcher::Install(const std::filesystem::path& image) {
  if (page_ == Page::kInstall) {
    install_.Start(image, game_folder_);
  }
}

void Launcher::ChooseImage() {
  if (choosing_) {
    return;
  }
  choosing_ = true;
  // Not from inside Draw: the dialog waits for the player.
  ui_.PostTask([this] {
    rex::ui::FileDialogConfig config;
    config.title = GetText(Text::kChooseImage);
    config.filters = {{GetText(Text::kDiscFilter), "iso"}, {GetText(Text::kAllFiles), "*"}};
    const auto chosen = ui_.ShowFileDialog(config);
    choosing_ = false;
    if (!chosen) {
      ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kDialogFailed),
                      chosen.error().message + "\n\n" + GetText(Text::kDialogFailedHelp));
    } else if (!chosen->empty() && !chosen->front().empty()) {  // zenity cancels with an empty path.
      Install(chosen->front());
    }
  });
}

art::Light Launcher::MoveLight(ImGuiIO& io, f32 scale) {
  // The window gets the place of the mouse when it opens. That is not a move of the player.
  const bool moved = age_ > 0.6f && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0);
  if (moved || ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    by_mouse_ = true;
  } else if (std::ranges::any_of(
                 std::array{ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_Tab, ImGuiKey_Enter,
                            ImGuiKey_GamepadDpadUp, ImGuiKey_GamepadDpadDown,
                            ImGuiKey_GamepadFaceDown},
                 [](ImGuiKey key) { return ImGui::IsKeyPressed(key); })) {
    by_mouse_ = false;
  }
  // The keyboard points the light beside the selected item, so the wall shows too.
  const ImVec2 rest{io.DisplaySize.x * 0.60f, io.DisplaySize.y * 0.42f};
  const ImVec2 keyboard{rest.x, selected_y_ > 0 ? selected_y_ : rest.y};
  const ImVec2 target = by_mouse_ && ImGui::IsMousePosValid() ? io.MousePos : keyboard;
  if (age_ == 0) {
    light_ = rest;
  }
  // The hand follows with a small delay, the same at every frame rate.
  const f32 follow = 1 - std::exp(-io.DeltaTime * 11.0f);
  light_.x += (target.x - light_.x) * follow;
  light_.y += (target.y - light_.y) * follow;

  // The flashlight takes a moment to light up when the program starts.
  age_ += std::min(io.DeltaTime, 0.05f);
  constexpr std::array<std::pair<f32, f32>, 6> kStart = {
      {{0.12f, 0.0f}, {0.18f, 0.75f}, {0.30f, 0.10f}, {0.36f, 0.85f}, {0.44f, 0.35f}, {0.0f, 1.0f}}};
  f32 power = 1.0f;
  for (const auto& [until, value] : kStart) {
    if (age_ < until) {
      power = value;
      break;
    }
  }
  return {light_, 560.0f * scale, power};
}

bool Launcher::Draw(ImGuiIO& io) {
  if (finished_) {
    return false;
  }
  FeedPad(io, input_);
  if (page_ == Page::kInstall && install_.GetState() == GameInstall::State::kDone) {
    page_ = IsSetupProgram() ? Page::kBuild : Page::kMain;
    focus_ = true;
    if (page_ == Page::kBuild) {
      build_.Start(game_folder_);
    }
  }
  if (page_ == Page::kBuild && build_.GetState() == GameBuild::State::kDone) {
    finished_ = true;
    return false;
  }

  // Work that starts or ends changes the items of the page.
  const bool working = install_.GetState() == GameInstall::State::kRunning ||
                       build_.GetState() == GameBuild::State::kRunning;
  if (working != std::exchange(was_working_, working)) {
    focus_ = true;
  }

  scale_ = std::max(std::min(io.DisplaySize.x / 1280.0f, io.DisplaySize.y / 720.0f), 0.5f);
  const f32 scale = scale_;
  const f32 margin = 40.0f * scale;
  constexpr std::array<f32, 8> kWidths = {460.0f, 460.0f, 700.0f,  700.0f,
                                          1000.0f, 460.0f, 700.0f, 560.0f};
  const f32 width = kWidths[static_cast<size_t>(page_)] * scale;
  const art::Light light = MoveLight(io, scale);

  ImGui::PushFont(fonts_.medium, 25.0f * scale);
  const std::array<std::pair<ImGuiCol, ImVec4>, 18> colors = {{
      {ImGuiCol_WindowBg, {0, 0, 0, 1}},
      {ImGuiCol_Text, art::kBone},
      {ImGuiCol_Button, art::kNoticeDark},
      {ImGuiCol_ButtonHovered, art::kNoticeDeep},
      {ImGuiCol_ButtonActive, art::kNoticeDeep},
      {ImGuiCol_FrameBg, art::kNoticeDark},
      {ImGuiCol_FrameBgHovered, art::kNoticeDeep},
      {ImGuiCol_FrameBgActive, art::kNoticeDeep},
      {ImGuiCol_PopupBg, art::kNoticeDeep},
      {ImGuiCol_Border, {0, 0, 0, 0}},
      {ImGuiCol_Header, art::kNotice},
      {ImGuiCol_HeaderHovered, art::kNotice},
      {ImGuiCol_HeaderActive, art::kNotice},
      {ImGuiCol_SliderGrab, art::kBone},
      {ImGuiCol_SliderGrabActive, art::kBone},
      {ImGuiCol_CheckMark, art::kBone},
      {ImGuiCol_TextSelectedBg, art::kNotice},
      {ImGuiCol_NavCursor, by_mouse_ ? ImVec4{0, 0, 0, 0} : art::kBone},
  }};
  for (const auto& [index, color] : colors) {
    ImGui::PushStyleColor(index, color);
  }
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 14.0f * scale);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f * scale, 7.0f * scale));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * scale, 10.0f * scale));

  ImGui::SetNextWindowPos({0, 0});
  ImGui::SetNextWindowSize(io.DisplaySize);
  ImGui::Begin("Launcher", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImDrawList* list = ImGui::GetWindowDrawList();
  wall_.Draw(list, io.DisplaySize, scale, light);

  if (page_ == Page::kTouch) {
    const f32 size = static_cast<f32>(controls_.touch_size.Get());
    const f32 opacity = static_cast<f32>(controls_.touch_opacity.Get());
    if (arranging_) {
      if (touch::Arrange(io, list, size, opacity)) {
        Choose(controls_.touch_layout, touch::GetLayout());
      }
      DrawArrange(io, scale);
      ImGui::End();
      ImGui::PopStyleVar(9);
      ImGui::PopStyleColor(static_cast<int>(colors.size()));
      ImGui::PopFont();
      return true;
    }
    touch::Preview(list, io.DisplaySize, size, opacity);
  }

  // The notice takes the height that its words had in the last frame.
  const f32 left = (io.DisplaySize.x - 1280.0f * scale) / 2 + 96.0f * scale;
  const f32 height = height_[static_cast<size_t>(page_)] * scale;
  const f32 top = std::max((io.DisplaySize.y - height) / 2 - margin, 0.0f);
  art::DrawNotice(list, {left, top}, {left + width + 2 * margin, top + height + 2 * margin}, scale,
                  light);

  ImGui::SetCursorPos({left + margin, top + margin});
  ImGui::BeginGroup();
  // The name fills the narrow notice from side to side.
  constexpr const char* kName = "STRANGE MACHINE";
  const f32 name_width = 460.0f * scale;
  const f32 name_size =
      100.0f * name_width / fonts_.bold->CalcTextSizeA(100.0f, 10000.0f, 0.0f, kName).x;
  ImVec2 at = ImGui::GetCursorScreenPos();
  list->AddText(fonts_.bold, name_size, {at.x, at.y - name_size * 0.16f},
                ImGui::GetColorU32(art::kBone), kName);
  ImGui::Dummy({width, name_size * 0.74f});
  ImGui::PushFont(fonts_.medium, 30.0f * scale);
  ImGui::TextUnformatted("Condemned: Criminal Origins");
  ImGui::PopFont();
  ImGui::Dummy({width, 10.0f * scale});
  const Page drawn = page_;
  switch (page_) {
    case Page::kInstall: DrawInstall(width); break;
    case Page::kMain: DrawMain(width); break;
    case Page::kGraphics: DrawGraphics(width); break;
    case Page::kSettings: DrawSettings(width); break;
    case Page::kControls: DrawControls(width); break;
    case Page::kBuild: DrawBuild(width); break;
    case Page::kTouch: DrawTouch(width); break;
    case Page::kRestore: DrawRestore(width); break;
  }
  ImGui::EndGroup();
  height_[static_cast<size_t>(drawn)] = ImGui::GetItemRectSize().y / scale;
  was_busy_ = ImGui::IsAnyItemActive() || ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
  ImGui::End();

  ImGui::PopStyleVar(9);
  ImGui::PopStyleColor(static_cast<int>(colors.size()));
  ImGui::PopFont();
  return true;
}

bool Launcher::Item(Text text, f32 width) {
  const f32 size = 40.0f * scale_;
  const f32 height = 52.0f * scale_;
  const ImVec2 at = ImGui::GetCursorScreenPos();
  ImGui::PushID(static_cast<int>(text));
  ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32(0, 0, 0, 0));  // The bar shows the choice.
  const bool pressed = ImGui::InvisibleButton("item", {width, height}, ImGuiButtonFlags_EnableNav);
  ImGui::PopStyleColor();
  ImGui::PopID();
  const bool selected = by_mouse_ ? ImGui::IsItemHovered() : ImGui::IsItemFocused();
  if (ImGui::IsItemFocused()) {
    selected_y_ = at.y + height / 2;
  }
  ImDrawList* list = ImGui::GetWindowDrawList();
  if (selected) {
    // Wider than the words, which stay in line with the name above.
    list->AddRectFilled({at.x - 14 * scale_, at.y}, {at.x + width + 14 * scale_, at.y + height},
                        ImGui::GetColorU32(art::kBone));
  }
  list->AddText(fonts_.bold, size, {at.x, at.y + (height - size) / 2 - scale_},
                ImGui::GetColorU32(selected ? art::kNotice : art::kBone), GetText(text));
  return pressed;
}

void Launcher::DrawProgress(f32 progress, f32 width) {
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const f32 height = 22.0f * scale_;
  ImDrawList* list = ImGui::GetWindowDrawList();
  list->AddRectFilled(at, {at.x + width, at.y + height}, ImGui::GetColorU32(art::kNoticeDeep));
  list->AddRectFilled(at, {at.x + width * progress, at.y + height},
                      ImGui::GetColorU32(art::kBone));
  ImGui::Dummy({width, height + 10 * scale_});
}

void Launcher::DrawError(const std::string& error, f32 width) {
  // On a light block, so it is the first thing to read.
  const f32 pad = 14.0f * scale_;
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const f32 text_width = width - 2 * pad;
  const ImVec2 size = ImGui::CalcTextSize(error.c_str(), nullptr, false, text_width);
  ImDrawList* list = ImGui::GetWindowDrawList();
  list->AddRectFilled(at, {at.x + width, at.y + size.y + 2 * pad},
                      ImGui::GetColorU32(art::kBone));
  list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), {at.x + pad, at.y + pad},
                ImGui::GetColorU32(art::kInk), error.c_str(), nullptr, text_width);
  ImGui::Dummy({width, size.y + 2 * pad});
}

void Launcher::DrawBuild(f32 width) {
  const bool running = build_.GetState() == GameBuild::State::kRunning;
  if (running) {
    ImGui::TextUnformatted(GetText(Text::kBuilding));
    DrawProgress(build_.GetProgress(), width);
  } else if (build_.GetState() == GameBuild::State::kFailed) {
    DrawError(build_.GetError(), width);
  }
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted(GetText(REX_PLATFORM_ANDROID ? Text::kBuildHelpPhone : Text::kBuildHelp));
  ImGui::PopTextWrapPos();
  ImGui::Dummy({width, 4 * scale_});
  if (running) {
    if (FirstItem first(focus_); Item(Text::kCancel, width)) {
      build_.Stop();
    }
    return;
  }
  if (FirstItem first(focus_); Item(Text::kMakeGame, width)) {
    build_.Start(game_folder_);
  }
  if (Item(Text::kQuit, width)) {
    rex::app::RequestShutdown(0);
  }
}

void Launcher::DrawInstall(f32 width) {
  const f32 wrap = ImGui::GetCursorPosX() + width;
  if (install_.GetState() == GameInstall::State::kRunning) {
    const f32 progress = install_.GetProgress();
    ImGui::TextUnformatted(GetText(progress > 0 ? Text::kCopying : Text::kChecking));
    DrawProgress(progress, width);
    if (FirstItem first(focus_); Item(Text::kCancel, width)) {
      install_.Stop();
    }
    return;
  }
  if (install_.GetState() == GameInstall::State::kFailed) {
    DrawError(install_.GetError(), width);
  }
  ImGui::PushTextWrapPos(wrap);
  ImGui::TextUnformatted(GetText(Text::kChooseHelp));
  ImGui::PopTextWrapPos();
  ImGui::Dummy({width, 4 * scale_});
  if (FirstItem first(focus_); Item(Text::kChooseImage, width)) {
    ChooseImage();
  }
  if (Item(Text::kQuit, width)) {
    rex::app::RequestShutdown(0);
  }
}

void Launcher::DrawMain(f32 width) {
  if (FirstItem first(focus_); Item(Text::kPlay, width)) {
    finished_ = true;
  }
  if (Item(Text::kGraphics, width)) {
    page_ = Page::kGraphics;
    focus_ = true;
  }
  if (REX_PLATFORM_ANDROID && Item(Text::kTouch, width)) {
    touch::SetLayout(controls_.touch_layout.Get());
    page_ = Page::kTouch;
    focus_ = true;
  }
  if (Item(Text::kControls, width)) {
    page_ = Page::kControls;
    focus_ = true;
  }
  if (Item(Text::kSettings, width)) {
    page_ = Page::kSettings;
    focus_ = true;
  }
  if (Item(Text::kQuit, width)) {
    rex::app::RequestShutdown(0);
  }
}

// Part of the page that a slider takes. Its value stands to the right.
constexpr f32 kSliderShare = 0.36f;

void Launcher::BeginRows() {
  // A finger needs higher rows than a mouse.
  const f32 padding = REX_PLATFORM_ANDROID ? 9.0f : 5.0f;
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f * scale_, padding * scale_));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * scale_, 7.0f * scale_));
}

void Launcher::Label(Text text, f32 width) {
  const f32 column = width * 0.42f;  // From the left of the group.
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(GetText(text));
  ImGui::SameLine(column);
  ImGui::SetNextItemWidth(width - column);
}

void Launcher::FollowItem() {
  if (ImGui::IsItemFocused()) {
    selected_y_ = (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) / 2;
  }
}

void Launcher::Help(Text text, f32 width) {
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
  ImGui::TextUnformatted(GetText(text));
  ImGui::PopTextWrapPos();
}

void Launcher::EndRows(f32 width) {
  ImGui::Dummy({width, 4 * scale_});
  bool back = IsBackPressed() && !was_busy_;
  {
    FirstItem first(focus_);
    back |= Item(Text::kBack, width);
  }
  ImGui::PopStyleVar(2);
  if (back) {
    Save();
    page_ = Page::kMain;
    focus_ = true;
  }
}

void Launcher::DrawGraphics(f32 width) {
  BeginRows();
  const std::string card = settings_.graphics_card.Get();
  const GraphicsCard* used = FindGraphicsCard(card);
  Label(Text::kCard, width);
  if (ImGui::BeginCombo("##card", used ? used->name.c_str() : GetText(Text::kNoCard))) {
    for (const GraphicsCard& entry : GetGraphicsCards()) {
      ImGui::PushID(entry.index);
      if (ImGui::Selectable(entry.name.c_str(), &entry == used)) {
        Choose(settings_.graphics_card, entry.name);
      }
      if (&entry == used) {
        ImGui::SetItemDefaultFocus();
      }
      ImGui::PopID();
    }
    ImGui::EndCombo();
  } else {
    FollowItem();
  }

  // The game draws 1280x720 or less. The driver can draw whole multiples of that.
  const auto resolution_name = [](i32 choice) {
    const Resolution size = kResolutions[static_cast<size_t>(choice - 1)];
    std::string name = std::to_string(size.width * size.scale_x) + " x " +
                       std::to_string(size.height * size.scale_y);
    return choice == 1 ? name + " (" + GetText(Text::kOriginal) + ")" : name;
  };
  const i32 resolution = settings_.resolution.Get();
  Label(Text::kResolution, width);
  if (ImGui::BeginCombo("##resolution", resolution_name(resolution).c_str())) {
    for (const i32 choice : kResolutionOrder) {
      if (ImGui::Selectable(resolution_name(choice).c_str(), choice == resolution)) {
        Choose(settings_.resolution, choice);
      }
      if (choice == resolution) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  } else {
    FollowItem();
  }

  // Beside a box, while it is as in the game of the disc.
  const auto mark_original = [](bool original) {
    if (original) {
      ImGui::SameLine();
      ImGui::Text("(%s)", GetText(Text::kOriginal));
    }
  };
  bool smooth = settings_.antialiasing.Get();
  Label(Text::kAntialiasing, width);
  if (ImGui::Checkbox("##antialiasing", &smooth)) {
    Choose(settings_.antialiasing, smooth);
  }
  FollowItem();
  mark_original(smooth);

  bool layered = settings_.layered_effects.Get();
  Label(Text::kLayeredEffects, width);
  if (ImGui::Checkbox("##layered", &layered)) {
    Choose(settings_.layered_effects, layered);
  }
  FollowItem();
  mark_original(layered);

  const auto rate_name = [](i32 rate) {
    std::string name = std::to_string(rate) + " FPS";
    return rate == kOriginalFrameRate ? name + " (" + GetText(Text::kOriginal) + ")" : name;
  };
  const i32 frame_rate = settings_.frame_rate.Get();
  Label(Text::kFrameRate, width);
  if (ImGui::BeginCombo("##rate", rate_name(frame_rate).c_str())) {
    for (const i32 rate : {30, kOriginalFrameRate, 60, 90, 120}) {
      if (ImGui::Selectable(rate_name(rate).c_str(), rate == frame_rate)) {
        Choose(settings_.frame_rate, rate);
      }
      if (rate == frame_rate) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  } else {
    FollowItem();
  }
  i32 view = settings_.field_of_view.Get();
  Label(Text::kFieldOfView, width);
  ImGui::SetNextItemWidth(width * kSliderShare);
  // Without NoInput, Enter would ask for a typed number.
  if (ImGui::SliderInt("##view", &view, 80, 120, "",
                       ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput)) {
    Choose(settings_.field_of_view, view);
  }
  FollowItem();
  // Beside the slider, whose handle would cover it.
  ImGui::SameLine();
  ImGui::Text(view == kOriginalFieldOfView ? "%d\u00B0 (%s)" : "%d\u00B0", view,
              GetText(Text::kOriginal));

  const i32 shape = settings_.screen_shape.Get();
  const auto shape_name = [](i32 choice) {
    std::string name = kScreenShapes[static_cast<size_t>(choice - 1)].name;
    return choice == 1 ? name + " (" + GetText(Text::kOriginal) + ")" : name;
  };
  Label(Text::kScreenShape, width);
  if (ImGui::BeginCombo("##shape", shape_name(shape).c_str())) {
    for (i32 choice = 1; choice <= static_cast<i32>(kScreenShapes.size()); ++choice) {
      if (ImGui::Selectable(shape_name(choice).c_str(), choice == shape)) {
        Choose(settings_.screen_shape, choice);
      }
      if (choice == shape) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  } else {
    FollowItem();
  }

  auto& fullscreen = ui_.GetSettings().fullscreen;
  bool full = fullscreen.Get();
  Label(Text::kFullscreen, width);
  if (ImGui::Checkbox("##fullscreen", &full)) {
    Choose(fullscreen, full);
  }
  FollowItem();

  if ((resolution > 1 && resolution < 5) || frame_rate > kOriginalFrameRate) {
    Help(Text::kStutterHelp, width);
  }
  if (REX_PLATFORM_ANDROID && (smooth || layered)) {
    Help(Text::kEffectsHelp, width);
  }
  if (shape > 1) {
    Help(Text::kScreenShapeHelp, width);
  }
  EndRows(width);
}

void Launcher::DrawSettings(f32 width) {
  BeginRows();
  // Two bytes for each character, and room for those that LimitName then removes.
  std::array<char, 4 * kPlayerNameLength + 1> name{};
  const std::string saved_name = settings_.player_name.Get();
  saved_name.copy(name.data(), name.size() - 1);
  Label(Text::kPlayerName, width);
  if (ImGui::InputTextWithHint("##name", kDefaultPlayerName, name.data(), name.size(),
                               ImGuiInputTextFlags_CallbackCharFilter |
                                   ImGuiInputTextFlags_CallbackEdit,
                               LimitName)) {
    Choose(settings_.player_name, std::string(name.data()));
  }
  FollowItem();

  if (auto found = REX_SETTINGS().Find("kernel.user_language"); found) {
    rex::SettingBase& language = **found;
    const std::string current = language.GetText();
    const char* name = GetLanguages().front().name;
    for (const Language& entry : GetLanguages()) {
      name = current == entry.id ? entry.name : name;
    }
    Label(Text::kLanguage, width);
    const bool open = ImGui::BeginCombo("##language", name);
    if (open) {
      for (const Language& entry : GetLanguages()) {
        if (ImGui::Selectable(entry.name, current == entry.id)) {
          static_cast<void>(language.SetText(rex::SettingLayer::kRuntime, entry.id));
        }
        if (current == entry.id) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    } else {
      FollowItem();
    }
  }

  f32 sensitivity = static_cast<f32>(controls_.mouse_sensitivity.Get());
  Label(Text::kSensitivity, width);
  ImGui::SetNextItemWidth(width * kSliderShare);
  if (ImGui::SliderFloat("##sensitivity", &sensitivity, 0.1f, 5.0f, "",
                         ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp |
                             ImGuiSliderFlags_NoInput)) {
    Choose(controls_.mouse_sensitivity, static_cast<f64>(sensitivity));
  }
  FollowItem();
  ImGui::SameLine();
  ImGui::Text("%.2f", sensitivity);

  bool show = settings_.show.Get();
  Label(Text::kShowFirst, width);
  if (ImGui::Checkbox("##show", &show)) {
    Choose(settings_.show, show);
  }
  FollowItem();
  if (!show) {
    Help(Text::kShowFirstHelp, width);
  }
  if (Item(Text::kBackUp, width)) {
    BackUp();
  }
  if (Item(Text::kRestore, width)) {
    ChooseBackup();
  }
  EndRows(width);
}

void Launcher::DrawTouch(f32 width) {
  BeginRows();
  const auto slider = [&](Text text, const char* id, auto& setting, f32 low, f32 high) {
    f32 value = static_cast<f32>(setting.Get());
    Label(text, width);
    ImGui::SetNextItemWidth(width * kSliderShare);
    if (ImGui::SliderFloat(id, &value, low, high, "",
                           ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput)) {
      Choose(setting, static_cast<f64>(value));
    }
    FollowItem();
    ImGui::SameLine();
    ImGui::Text("%.0f %%", value * 100);
  };
  slider(Text::kButtonSize, "##size", controls_.touch_size, 0.6f, 1.4f);
  slider(Text::kButtonOpacity, "##opacity", controls_.touch_opacity, 0.1f, 1.0f);
  slider(Text::kTouchSpeed, "##speed", controls_.touch_sensitivity, 0.1f, 5.0f);
  if (Item(Text::kArrange, width)) {
    arranging_ = true;
  }
  EndRows(width);
}

void Launcher::DrawArrange(ImGuiIO& io, f32 scale) {
  const f32 width = 420.0f * scale;
  const f32 left = (io.DisplaySize.x - width) / 2;
  const f32 top = io.DisplaySize.y * 0.36f;
  art::DrawNotice(ImGui::GetWindowDrawList(), {left - 34 * scale, top - 30 * scale},
                  {left + width + 34 * scale, top + 176 * scale}, scale,
                  {{io.DisplaySize.x / 2, top}, 560.0f * scale, 1.0f});
  ImGui::SetCursorPos({left, top});
  ImGui::BeginGroup();
  Help(Text::kArrangeHelp, width);
  if (Item(Text::kDone, width) || IsBackPressed()) {
    arranging_ = false;
    focus_ = true;
  }
  if (Item(Text::kDefaultPlaces, width)) {
    touch::SetLayout("");
    Choose(controls_.touch_layout, std::string());
  }
  ImGui::EndGroup();
}

void Launcher::BackUp() {
  if (choosing_) {
    return;
  }
  Save();
  choosing_ = true;
  // Not from inside Draw: the dialog waits for the player.
  ui_.PostTask([this] {
    const auto fail = [this](const std::string& reason) {
      ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kBackupFailed), reason);
    };
    const auto backup = ProgressBackup::Collect(REX_PATHS().user_root.Get());
    if (!backup) {
      fail(backup.error().message);
    } else if (!backup->HasProgress()) {
      ui_.ShowMessage(rex::MessageType::kInfo, GetText(Text::kBackUp),
                      GetText(Text::kNothingToBackUp));
    } else {
      rex::ui::FileDialogConfig config;
      config.mode = rex::ui::FileDialogConfig::Mode::kSaveFile;
      config.title = GetText(Text::kBackUp);
      config.filters = {{"ZIP", "zip"}};
      config.default_location = "StrangeMachine-progress.zip";
      const auto chosen = ui_.ShowFileDialog(config);
      if (!chosen) {
        fail(chosen.error().message);
      } else if (!chosen->empty() && !chosen->front().empty()) {
        if (const auto written = backup->Write(chosen->front()); !written) {
          fail(written.error().message);
        } else {
          ui_.ShowMessage(rex::MessageType::kInfo, GetText(Text::kBackedUp),
                          GetText(Text::kBackedUpHelp));
        }
      }
    }
    choosing_ = false;
  });
}

void Launcher::ChooseBackup() {
  if (choosing_) {
    return;
  }
  Save();
  choosing_ = true;
  ui_.PostTask([this] {
    rex::ui::FileDialogConfig config;
    config.title = GetText(Text::kRestore);
    config.filters = {{"ZIP", "zip"}, {GetText(Text::kAllFiles), "*"}};
    const auto chosen = ui_.ShowFileDialog(config);
    if (!chosen) {
      ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kDialogFailed), chosen.error().message);
    } else if (!chosen->empty() && !chosen->front().empty()) {
      if (ProgressBackup::Read(chosen->front())) {
        backup_ = chosen->front();
        page_ = Page::kRestore;
        focus_ = true;
      } else {
        ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kRestore),
                        GetText(Text::kNotABackup));
      }
    }
    choosing_ = false;
  });
}

void Launcher::DrawRestore(f32 width) {
  Help(Text::kRestoreQuestion, width);
  ImGui::Dummy({width, 4 * scale_});
  bool leave = IsBackPressed();
  if (FirstItem first(focus_); Item(Text::kCancel, width)) {
    leave = true;
  }
  if (Item(Text::kReplace, width)) {
    leave = true;
    ui_.PostTask([this, file = backup_] {
      const auto backup = ProgressBackup::Read(file);
      const auto restored = backup ? backup->Restore(REX_PATHS().user_root.Get())
                                   : rex::Result<void>(std::unexpected(backup.error()));
      if (!restored) {
        ui_.ShowMessage(rex::MessageType::kError, GetText(Text::kBackupFailed),
                        restored.error().message);
        return;
      }
      Save();
      ui_.ShowMessage(rex::MessageType::kInfo, GetText(Text::kRestored), "");
    });
  }
  if (leave) {
    page_ = Page::kSettings;
    focus_ = true;
  }
}

void Launcher::SetNavigation(bool on) {
  ImGuiIO& io = ui_.GetImGuiIO();
  io.ConfigFlags = on ? io.ConfigFlags | kNavigation : io.ConfigFlags & ~kNavigation;
}

void Launcher::TakeKey() {
  const std::string_view key = GetPressedKey();
  if (!key.empty()) {
    ChangeKey(static_cast<size_t>(waiting_action_), key);
  } else if (!IsBackPressed()) {
    return;
  }
  changed_action_ = std::exchange(waiting_action_, -1);
  SetNavigation(true);
}

void Launcher::DrawKey(size_t action, f32 width) {
  const bool waiting = waiting_action_ == static_cast<i32>(action);
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(GetText(GetKeyActions()[action].label));
  const f32 key_width = width * 0.46f;
  ImGui::SameLine(key_offset_ + width - key_width);
  if (waiting) {
    ImGui::PushStyleColor(ImGuiCol_Button, art::kBone);
    ImGui::PushStyleColor(ImGuiCol_Text, art::kNotice);
  }
  if (changed_action_ == static_cast<i32>(action)) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::PushID(static_cast<int>(action));
  const std::string name =
      waiting ? GetText(Text::kPressKey) : GetKeyLabel(GetKeys()[action]);
  const bool pressed = ImGui::Button((name + "##key").c_str(), {key_width, 0});
  ImGui::PopID();
  if (ImGui::IsItemFocused()) {
    selected_y_ = (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) / 2;
    if (changed_action_ == static_cast<i32>(action)) {
      ImGui::SetNavCursorVisible(!by_mouse_);
      changed_action_ = -1;
    }
  }
  if (waiting) {
    ImGui::PopStyleColor(2);
  }
  if (pressed) {
    waiting_action_ = static_cast<i32>(action);
    SetNavigation(false);  // The arrows and Tab can be the new key.
  }
}

void Launcher::DrawControls(f32 width) {
  // The key that ends the wait must not also press a button of this page.
  const bool waiting = waiting_action_ >= 0;
  if (waiting) {
    TakeKey();
  }
  ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, 1.0f);
  ImGui::BeginDisabled(waiting);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f * scale_, 3.0f * scale_));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * scale_, 7.0f * scale_));
  const f32 gap = 36.0f * scale_;
  const f32 column = (width - gap) / 2;
  constexpr size_t kRows = kShownActions / 2;
  for (size_t row = 0; row < kRows; ++row) {
    key_offset_ = 0;
    DrawKey(row, column);
    key_offset_ = column + gap;
    ImGui::SameLine(key_offset_);
    DrawKey(row + kRows, column);
  }
  ImGui::PopStyleVar(2);
  ImGui::Dummy({width, 0});

  bool back = !waiting && IsBackPressed();
  {
    FirstItem first(focus_);
    back |= Item(Text::kBack, column);
  }
  ImGui::SameLine(column + gap);
  if (Item(Text::kDefaultKeys, column)) {
    ResetKeys();
  }
  ImGui::EndDisabled();
  ImGui::PopStyleVar();
  if (back) {
    Save();
    page_ = Page::kMain;
    focus_ = true;
  }
}

}  // namespace condemned
