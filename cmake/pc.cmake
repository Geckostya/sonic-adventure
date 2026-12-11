# The PC game, play, from the disc, as make pc builds it (ENGINE.md#native-game).
# CMakeLists.txt includes this file last. cmake/native.py writes the graph,
# build/native.cmake, as cmake/graph.py writes the matching build's, and the
# game's data under build/gen/ comes from that graph.
#
#   cmake --build build --target pc     # build/engine/native[-windows]/play[.exe]
#   cmake --build build --target play   # Emerald Coast, in a window
#
# On Windows the slice builds with MSYS2's CLANG64 clang, lld, glslang and
# SDL3 (ENGINE.md#windows); on Linux with the host's clang. SA_PC turns the
# goals off where that toolchain is missing.

if(CMAKE_HOST_WIN32)
  set(SA_NATIVE_HOST windows)
  set(SA_NATIVE_PREFIX "C:/msys64/clang64" CACHE PATH "MSYS2's CLANG64 environment, which builds the PC game")
  set(SA_NATIVE_HINTS "${SA_NATIVE_PREFIX}/bin")
  set(SA_NATIVE_FIND NO_DEFAULT_PATH)
else()
  set(SA_NATIVE_HOST linux)
  set(SA_NATIVE_HINTS "")
  set(SA_NATIVE_FIND "")
endif()
find_program(SA_NATIVE_CC NAMES clang HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND} DOC "the PC game's clang")
find_program(SA_NATIVE_CXX NAMES clang++ HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND} DOC "the PC game's clang++")
find_program(SA_NATIVE_NM NAMES llvm-nm nm HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND} DOC "the PC game's nm")
find_program(SA_NATIVE_OBJCOPY NAMES llvm-objcopy objcopy HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND})
find_program(SA_GLSLANG NAMES glslang glslangValidator HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND}
             DOC "glslang, which compiles the PC backend's shaders")
find_program(SA_PKG_CONFIG NAMES pkg-config pkgconf HINTS ${SA_NATIVE_HINTS} ${SA_NATIVE_FIND})

set(SA_PC_DEFAULT ON)
foreach(tool SA_NATIVE_CC SA_NATIVE_CXX SA_NATIVE_NM SA_GLSLANG)
  if(NOT ${tool})
    set(SA_PC_DEFAULT OFF)
    list(APPEND SA_PC_LACKS ${tool})
  endif()
endforeach()
option(SA_PC "build the PC game, play: the goals pc and play" ${SA_PC_DEFAULT})
if(NOT SA_PC)
  if(SA_PC_LACKS)
    message(STATUS "The PC game's goals are off: no ${SA_PC_LACKS}; see ENGINE.md#windows")
  endif()
  return()
endif()
foreach(tool IN LISTS SA_PC_LACKS)
  message(FATAL_ERROR "SA_PC is on, and ${tool} is not found; see ENGINE.md#windows")
endforeach()

execute_process(COMMAND "${SA_NATIVE_CC}" -print-resource-dir OUTPUT_VARIABLE SA_NATIVE_RESOURCE
                OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "${SA_NATIVE_CC} -print-resource-dir failed")
endif()
file(TO_CMAKE_PATH "${SA_NATIVE_RESOURCE}" SA_NATIVE_RESOURCE)

# SDL3 gives play its window and pads. On Windows play links it statically,
# with the system libraries it names, and keeps the console subsystem
set(SA_SDL3 0)
set(SA_SDL3_CFLAGS "")
set(SA_SDL3_LIBS "")
if(SA_PKG_CONFIG)
  if(CMAKE_HOST_WIN32)
    set(static --static)
    set(ENV{PKG_CONFIG_PATH} "${SA_NATIVE_PREFIX}/lib/pkgconfig")
  else()
    set(static "")
  endif()
  execute_process(COMMAND "${SA_PKG_CONFIG}" ${static} --libs sdl3 OUTPUT_VARIABLE libs
                  OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE result ERROR_QUIET)
  execute_process(COMMAND "${SA_PKG_CONFIG}" --cflags sdl3 OUTPUT_VARIABLE cflags
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(result EQUAL 0 AND libs)
    set(SA_SDL3 1)
    separate_arguments(SA_SDL3_LIBS UNIX_COMMAND "${libs}")
    separate_arguments(SA_SDL3_CFLAGS UNIX_COMMAND "${cflags}")
    list(REMOVE_ITEM SA_SDL3_LIBS -mwindows)
  endif()
endif()
if(NOT SA_SDL3)
  message(STATUS "No SDL3: play runs headless alone")
endif()

# Windows' C library, as stubs.py reads it: the UCRT's, mingw's, its POSIX
# clocks' and compiler-rt's
set(SA_NATIVE_LIBRARIES "")
if(CMAKE_HOST_WIN32)
  foreach(lib ucrt mingwex mingw32 winpthread kernel32)
    list(APPEND SA_NATIVE_LIBRARIES "${SA_NATIVE_PREFIX}/lib/lib${lib}.a")
  endforeach()
  file(GLOB builtins "${SA_NATIVE_PREFIX}/lib/clang/*/lib/windows/libclang_rt.builtins-x86_64.a")
  list(APPEND SA_NATIVE_LIBRARIES ${builtins})
endif()

# Vulkan's headers and pl_mpeg's, each file held to its line of
# tools/SHA256SUMS, as make fetches them
function(sa_fetch_pinned dir at out)
  set(files "")
  foreach(line IN LISTS SA_TOOL_SUMS)
    if(line MATCHES "^([0-9a-f]+)  (${dir}/.*)$")
      set(hash "${CMAKE_MATCH_1}")
      set(path "${CMAKE_MATCH_2}")
      string(REPLACE "${dir}/" "" name "${path}")
      if(EXISTS "${S}/${path}")
        file(SHA256 "${S}/${path}" have)
      else()
        set(have "")
      endif()
      if(NOT have STREQUAL hash)
        message(STATUS "fetch ${path}")
        file(DOWNLOAD "${at}/${name}" "${S}/${path}" EXPECTED_HASH SHA256=${hash} STATUS status)
        list(GET status 0 code)
        if(NOT code EQUAL 0)
          message(FATAL_ERROR "${path}: download failed: ${status}")
        endif()
      endif()
      list(APPEND files "${S}/${path}")
    endif()
  endforeach()
  set(${out} "${files}" PARENT_SCOPE)
endfunction()
sa_fetch_pinned(tools/vulkan
  https://raw.githubusercontent.com/KhronosGroup/Vulkan-Headers/8864cdc896bbc2a9b6eb36b3218fc9ef57908d77
  SA_VULKAN_HEADERS)
sa_fetch_pinned(tools/pl_mpeg
  https://raw.githubusercontent.com/phoboslab/pl_mpeg/c871f2be022ece7ef4f64230b4fb8e1fb9eb6023 SA_PL_MPEG)

# What the runner names: the disc's directory, and the build's images
set(SA_NATIVE_DISC "${S}/${SA_ORIG_DIR}")
set(SA_NATIVE_IMAGES "${B}/dc")

execute_process(COMMAND "${SA_PYTHON}" cmake/native.py build/native.cmake ${SA_NATIVE_HOST} ${SA_SDL3} ${SA_VERSION}
                WORKING_DIRECTORY "${S}" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "cmake/native.py failed")
endif()
include(${B}/native.cmake)

# make pc: the PC game from the disc
add_custom_target(pc DEPENDS ${SA_NATIVE_PLAY})
# make play: the game in a window on the first Vulkan device, from Emerald
# Coast's start, for as long as the window stays open
add_custom_target(play
  COMMAND ${SA_NATIVE_PLAY} --window ${B}/dc ${SA_NATIVE_DISC} 0 1 0
  DEPENDS ${SA_NATIVE_PLAY} WORKING_DIRECTORY ${S} USES_TERMINAL VERBATIM)
