// Lets a gamepad move through our own windows.

#pragma once

#include <rex/hid/input_system.h>
#include <imgui.h>

namespace condemned {

// Gives the state of the first pad to ImGui, which uses it in the next frame. UI thread, once per
// frame while one of our windows is open.
void FeedPad(ImGuiIO& io, rex::hid::IInputSystem& input);

// Leaves no button held in ImGui.
void ReleasePad(ImGuiIO& io);

}  // namespace condemned
