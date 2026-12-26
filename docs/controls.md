# Controls

The keyboard and mouse use the default layout of the PC version. The defaults are
set in `src/mouse_look.cpp`; the config file and the command line override them.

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
| Arrows, W A S D, mouse wheel | Move the selection |
| Enter, E, left click | Accept |
| Escape, Backspace, F, right click | Go back |

Escape pauses the game during play, and goes back or resumes in a menu.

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

There is no pointer over the menu items yet. `sub_82972D30` is the mouse handler of the
PC version, but it serves the old PC screens and not the XUI scenes, so a pointer
needs the position of each XUI item.
