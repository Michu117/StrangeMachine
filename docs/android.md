# Android

**State, 2026-12-28: started.** Test device: Samsung Galaxy A56, the daily phone of the owner.

## Rules for the phone

- We only install, start and remove our own app, and read information. We change no setting of the phone.
- Everything of the app stays in the folders that Android removes with it. Nothing goes to the shared storage, except a
  file that the player exports.
- The app exports the saves and settings to one file, and imports them again.

## The phone against the needs of the SDK

Read with `adb shell cmd gpu vkjson` and `tools/android/vulkan.py`.

| | Galaxy A56 | Needed |
| --- | --- | --- |
| System | Android 17 (API 37), arm64-v8a, pages of 4 KiB | Android 14 (API 34), arm64-v8a |
| Processor | Exynos 1580: 1 core at 2.91 GHz, 3 at 2.6 GHz, 4 at 1.95 GHz | |
| Memory | 11.7 GB | |
| Graphics | Xclipse 540, Vulkan 1.3.304 | Vulkan |
| `independentBlend`, `fragmentStoresAndAtomics`, `vertexPipelineStoresAndAtomics` | yes | required |
| `geometryShader`, `fillModeNonSolid` | yes | optional |
| `textureCompressionBC` | **no** | the SDK decompresses these textures itself, which takes more memory |
| `VK_EXT_fragment_shader_interlock` | **no** | optional |

## Android versions

The app supports **Android 14 (API 34) and newer** (decision of the owner, 2026-12-28). The SDK does not support older
ones. The build targets `android-34`, so a newer function cannot slip in unnoticed. Only Android 17 is tested on a phone:
versions 14 to 16 need testers. An ARM64 emulator image does not run usefully on our x86 computer.

## Results on the Galaxy A56

| Tested, 2026-12-28 | Result |
| --- | --- |
| The generated game compiles for ARM64 | yes, without a change in the code; app of 84 MB |
| The launcher | opens, full screen in 2340x1080; Vulkan and sound (AAudio) start |

## Plan

1. A test app with the compiled game inside, for this phone only, to learn if the port is possible and how fast it is.
2. The app for players has no game code, like the other packages (see [licensing.md](licensing.md)). It copies the disc
   and makes the game on the phone as a library. The Windows program is already split this way
   (`src/game_module.h`). Not proven yet: a compiler inside the app, and its time and heat.
3. Gamepad first, touch controls later. Export and import. Pause when the player leaves the app.

## Tools

The SDK needs an NDK with Clang 20 or newer (NDK 29), the platform `android-34`, build tools, `zip`, and a JDK 17 or
21. The JDK 25 of a new Android Studio does not work: `d8` answers "Unsupported class file major version 69".

| Tool | Use |
| --- | --- |
| `tools/android/env.sh` | the variables for the other tools |
| `tools/android/build-sdk.sh` | builds the SDK for Android, once |
| `tools/android/build-test.sh` | builds the test app, with the compiled game inside: never release it |
| `tools/android/phone.sh` | installs, starts and removes the test app, copies the files of the disc, takes pictures and logs |
| `tools/android/register_table.py` | rewrites one generated file that Clang for ARM64 compiles in many minutes; the build runs it |
| `tools/android/vulkan.py` | compares the graphics driver of a phone with the needs of the SDK |
