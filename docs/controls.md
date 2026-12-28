# Controls

The keyboard and mouse use the default layout of the PC version. The defaults are
set in `src/key_bindings.cpp`. The player changes them on the Controls page of the launcher, and the
config file and the command line work too.

| Action | PC default | Xbox button | Setting |
| --- | --- | --- | --- |
| Move | W A S D | Left stick | `hid.keybind_lstick_*` |
| Look | Mouse | Right stick | `controls.*` |
| Fire / swing | Left click | RT | `hid.keybind_right_trigger` |
| Block | Right click | LT | `hid.keybind_left_trigger` |
| Taser | Middle click | LB | `hid.keybind_left_shoulder` |
| Toggle melee | Tab | RB | `hid.keybind_right_shoulder` |
| Kick | Space | Right stick press | `hid.keybind_rstick_press` |
| Run | Shift | Left stick press | `hid.keybind_lstick_press` |
| Activate | E | A | `hid.keybind_a` |
| Flashlight | F | B | `hid.keybind_b` |
| Forensic tools | T | X | `hid.keybind_x` |
| Ammo check | R | Y | `hid.keybind_y` |
| Finishing moves | 1 2 3 4 | D-pad up, right, down, left | `hid.keybind_dpad_*` |

Z is Back.

In the menus:

| Input | Effect |
| --- | --- |
| Mouse | Point at an item to select it |
| Left click | Accept the item, change a choice with its side arrows, or tick a box |
| Hold left click on a slider | Drag its value |
| Arrows, W A S D, mouse wheel | Move the selection |
| Enter, E | Accept |
| Escape, Backspace, F, right click | Go back |

Escape pauses the game during play, and goes back or resumes in a menu. On the main
menu, where there is nothing to go back to, it asks whether to quit to the desktop.
From a game: Escape, Quit game, then Escape on the main menu.

## Changing keys

- Choose an action on the Controls page and press a key or mouse button. Escape cancels.
- A key that another action has is exchanged: that action gets the old key. So no action is left
  without a key.
- Enter, Backspace and the arrows also press A, B and the D-pad, for the menus. An action that
  takes one of them has it alone; W, A, S, D or the keys that replace them still move in menus.
- Escape and Z (Back) are not on the page. The mouse wheel cannot be an action, since the pad of the
  SDK ignores it.
- The page reads the keys from ImGui. The key capture of the SDK does not report Shift alone,
  which is the default key to run.
- `src/menu_input.cpp` drops the presses of a mouse button in a menu, whatever action it has, so a
  click does not accept twice.

## Touch (Android)

One button for each action, with an icon, instead of the buttons of a pad (`src/touch_controls.cpp`):

| Place | Buttons |
| --- | --- |
| Left | stick to walk, pulled far out to run; a button to run |
| Right half | drag to look |
| Right | attack, block, kick, taser, use, flashlight, finishing moves (opens four directions) |
| Top right | weapon swap, ammunition, forensic tools, pause |

Menus take a tap on the entry, and have buttons for directions, accept and back. The page Touch controls of the
launcher changes size, opacity, camera speed and places. A pad or a keyboard hides the buttons, and a finger brings them back.
Details and what is tried: [android.md](android.md#touch-controls).

## Settings

- `controls.mouse_sensitivity` (default 1.0, 0.05 to 20)
- `controls.mouse_look` (default true). Set it to false to leave the pointer free,
  for example with a gamepad.

## Where the layout comes from

- PC keys: `ProfileDatabase\Defaults.Gamdb00p`, inside `CondemnedA.Arch00` of the PC version.
- Xbox buttons: the Control Options screen of the game, controller setup 0.

The PC version also leans with Q and E and has a "Focus" command on the middle
button. The Xbox layout has no button for them, so they are not available.

## How mouse look works

The SDK can turn the mouse into a right stick, but a stick has a maximum turn rate,
so fast movements are cut and the camera feels slow whatever the sensitivity.

The Xbox executable still has the mouse path of the PC version. The camera update,
`sub_8295A730`, adds the analog commands 11 (pitch) and 12 (yaw), read through
`sub_8292D758`, to the stick rotation with no limit. The console never feeds them.
A detour on each function supplies the mouse motion there. The game's own damping
for aiming, melee, death and forensic tools still applies.

`sub_82969A70` also reads commands 11 and 12 but gets no mouse motion yet. The
functions that read the stick commands 22 and 23 (`sub_829613D8`, `sub_82961118`,
`sub_82995128`) do not see the mouse either. What they do is not known yet, so a
part of the game that looks around through them would ignore the mouse.

## How the menu input works

The menus are XUI scenes. They read pad keystrokes through `sub_828EBCF0`, take both
A and Start as accept, and have no pointer. `src/menu_input.cpp` detours the two
XInput wrappers, `sub_826BB5E0` (state) and `sub_826BB640` (keystroke):

- Escape is bound to Start. When it goes down in a menu it is turned into B. The
  choice holds until the next press, so holding Escape does not close the pause menu
  it has just opened.
- Clicks and wheel steps made in a menu are added as keystrokes.
- The trigger and shoulder presses of those mouse buttons are dropped in a menu. The
  left trigger would change the selected value: a right click on Options went back and
  also changed the difficulty.

A menu is assumed when the camera has not been updated for 250 ms. Lab traces show it
stops in the front end and in the pause menu, and runs during the intro of the level.

## How the pointer works

`src/xui.cpp` reads the live element tree of the menu, on the thread that runs it:

- The focused element (`sub_82C8D140`) leads up to its scene. Buttons, check boxes,
  list items and sliders below that scene can be selected. Hidden, disabled and
  transparent elements are skipped.
- Each element has a size and a matrix onto a canvas of 1280x720. The pointer is taken
  back through the matrix, since the menus are slightly rotated. Buttons overlap, so the
  nearest one wins.
- `sub_82C92918` moves the focus, only when the pointer moves, so the keyboard and the
  pointer do not fight. Accepting is still an A keystroke.
- A list with arrows at its sides, such as Difficulty, takes left or right.
- `sub_82C8EF28` sets a slider and tells the menu. The skin places the thumb, so the
  value is scaled by where the thumb is and corrected while the button is held.
- A click on the Back legend goes back. A click on an empty place does nothing.

The mouse stays locked to the window, and `src/menu_overlay.cpp` draws the pointer and the
quit question with ImGui. The question opens when no menu handles the B keystroke that
Escape sends, seen in a detour on the XUI message function `sub_82C86208`.

`sub_82972D30` is the mouse handler of the PC version. It serves the old PC screens and
not the XUI scenes, so it is of no use here.
