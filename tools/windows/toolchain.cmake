# Build for 64-bit Windows on Linux with Clang, lld and the Microsoft files that xwin downloaded.
# See docs/windows.md. XWIN_SYSROOT is the output folder of "xwin splat".
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
if (NOT XWIN_SYSROOT)
  set(XWIN_SYSROOT "${CMAKE_CURRENT_LIST_DIR}/../../out/win/xwin")
endif ()
get_filename_component(XWIN_SYSROOT "${XWIN_SYSROOT}" ABSOLUTE)
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES XWIN_SYSROOT)
set(CMAKE_TRY_COMPILE_CONFIGURATION Release)  # xwin leaves out the debug libraries.

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_RC_COMPILER llvm-rc)
set(CMAKE_MT llvm-mt)
set(CMAKE_C_COMPILER_TARGET x86_64-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-windows-msvc)

set(_flags "-march=x86-64-v2 -fms-compatibility-version=19.50")
# After the headers of the compiler: those of Microsoft with the same names lack its intrinsics.
foreach (_dir crt/include sdk/include/ucrt sdk/include/um sdk/include/shared sdk/include/winrt)
  string(APPEND _flags " -Xclang -internal-isystem -Xclang \"${XWIN_SYSROOT}/${_dir}\"")
endforeach ()
set(CMAKE_C_FLAGS_INIT "${_flags}")
set(CMAKE_CXX_FLAGS_INIT "${_flags}")
set(CMAKE_RC_FLAGS_INIT "-I \"${XWIN_SYSROOT}/sdk/include/um\" -I \"${XWIN_SYSROOT}/sdk/include/shared\"")
set(_link "-fuse-ld=lld")
foreach (_dir crt/lib/x86_64 sdk/lib/ucrt/x86_64 sdk/lib/um/x86_64)
  string(APPEND _link " -L\"${XWIN_SYSROOT}/${_dir}\"")
endforeach ()
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_link}")
