# Sonic Adventure (Japan) build, with CMake and Ninja. See README.md#build
#
#   cmake --preset windows        # or: cmake -S . -B build -G Ninja
#   cmake --build build           # the matching build, as make does
#   cmake --build build --target check
#
# The binary directory must be build/ at the top of the tree: the tools take
# their paths from there, as the Makefile runs them. cmake/graph.py writes
# the matching build's graph, a command for each file make builds, and
# cmake/step.py and cmake/shc.py run the commands.

cmake_minimum_required(VERSION 3.25)
project(SonicAdventure LANGUAGES C)

set(S ${CMAKE_SOURCE_DIR})
set(B ${CMAKE_BINARY_DIR})
cmake_path(COMPARE "${B}" EQUAL "${S}/build" SA_IN_BUILD)
if(NOT SA_IN_BUILD)
  message(FATAL_ERROR "The build's directory must be ${S}/build, where the tools find it, and this is ${B}: "
                      "cmake -S . -B build")
endif()
if(NOT CMAKE_GENERATOR MATCHES "Ninja")
  message(WARNING "The build is tested with Ninja; ${CMAKE_GENERATOR} may run its 20000 steps slowly")
endif()

# ---------------------------------------------------------------------------
# Settings, each a cache variable a person may set with -D

# The Python that runs the tools. They take their paths with forward slashes,
# so on Windows they run under MSYS2's Python, a POSIX one
if(CMAKE_HOST_WIN32 AND EXISTS "C:/msys64/usr/bin/python3.exe")
  set(SA_PYTHON_DEFAULT "C:/msys64/usr/bin/python3.exe")
else()
  find_package(Python3 3.8 COMPONENTS Interpreter)
  set(SA_PYTHON_DEFAULT "${Python3_EXECUTABLE}")
endif()
set(SA_PYTHON "${SA_PYTHON_DEFAULT}" CACHE FILEPATH "Python 3.8 or later, which runs tools/; on Windows MSYS2's")
if(NOT SA_PYTHON)
  message(FATAL_ERROR "The build needs Python 3.8 or later: set SA_PYTHON")
endif()
execute_process(COMMAND "${SA_PYTHON}" -c "import sys; print(sys.version_info >= (3, 8), sys.platform)"
                OUTPUT_VARIABLE SA_PYTHON_CHECK OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE SA_PYTHON_RESULT)
if(NOT SA_PYTHON_RESULT EQUAL 0 OR NOT SA_PYTHON_CHECK MATCHES "^True")
  message(FATAL_ERROR "${SA_PYTHON}: the build needs Python 3.8 or later")
endif()
if(CMAKE_HOST_WIN32 AND SA_PYTHON_CHECK MATCHES "win32$")
  message(FATAL_ERROR "${SA_PYTHON}: Windows' own Python writes paths with backslashes, which the tools can't take; "
                      "set SA_PYTHON to MSYS2's, C:/msys64/usr/bin/python3.exe (pacman -S python)")
endif()

# The host's C compiler builds the vendored tools and writes each source's
# header dependencies, as SHC's search finds them, so it must read GCC's -MM
if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  message(FATAL_ERROR "The build needs GCC or Clang as the host's C compiler, which writes dependencies as -MM does; "
                      "on Windows, MSYS2's UCRT64 GCC (cmake --preset windows)")
endif()
set(SA_CC "${CMAKE_C_COMPILER}")

# SHC's releases, and what runs them. SHC is a 32-bit Windows program: on
# Windows it runs as it is, and elsewhere wibo runs it
set(R10 "tools/shc-v5.0r10" CACHE PATH "SHC v5.0r10, downloaded where it is missing")
set(R26 "tools/shc-v5.0r26" CACHE PATH "SHC v5.0r26, downloaded where it is missing")
set(R32 "tools/shc-v5.0r32" CACHE PATH "SHC v5.0r32, downloaded where it is missing")
if(CMAKE_HOST_WIN32)
  set(SA_WIBO_DEFAULT "")
else()
  set(SA_WIBO_DEFAULT "tools/wibo-i686")
endif()
set(WIBO "${SA_WIBO_DEFAULT}" CACHE STRING "wibo, which runs SHC; empty on Windows, which runs it itself")
option(SA_VERBOSE "have the splicer print the bytes of each image by what writes them" OFF)
set(SA_VERBOSE_FLAG "")
if(SA_VERBOSE)
  set(SA_VERBOSE_FLAG "--verbose")
endif()

# ---------------------------------------------------------------------------
# Downloads: SHC's releases and wibo, each held to its line of
# tools/SHA256SUMS

file(STRINGS "${S}/tools/SHA256SUMS" SA_TOOL_SUMS)
function(sa_pinned_hash path out)
  set(found "")
  foreach(line IN LISTS SA_TOOL_SUMS)
    if(line MATCHES "^([0-9a-f]+)  (.*)$" AND CMAKE_MATCH_2 STREQUAL "${path}")
      list(APPEND found "${CMAKE_MATCH_1}")
    endif()
  endforeach()
  list(LENGTH found count)
  if(NOT count EQUAL 1)
    message(FATAL_ERROR "${path}: tools/SHA256SUMS gives it no line, or more than one")
  endif()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

function(sa_fetch_release dir)
  if(EXISTS "${S}/${dir}/shc.exe" OR IS_ABSOLUTE "${dir}")
    return()
  endif()
  if(NOT dir MATCHES "^tools/shc-(.*)$")
    message(FATAL_ERROR "${dir}/shc.exe: no such file")
  endif()
  set(release "${CMAKE_MATCH_1}")
  set(archive "tools/shc-${release}.tar.gz")
  sa_pinned_hash("${archive}" hash)
  message(STATUS "fetch ${archive}")
  file(DOWNLOAD "https://github.com/decompme/compilers/releases/download/compilers/shc-${release}.tar.gz"
       "${S}/${archive}.part" EXPECTED_HASH SHA256=${hash} STATUS status)
  list(GET status 0 code)
  if(NOT code EQUAL 0)
    message(FATAL_ERROR "${archive}: download failed: ${status}")
  endif()
  # Unpack beside the release, and put it in place only once whole. Its file
  # names go to lowercase: R32's archive holds LNK.EXE and LBR.EXE
  file(REMOVE_RECURSE "${S}/${dir}.part")
  file(ARCHIVE_EXTRACT INPUT "${S}/${archive}.part" DESTINATION "${S}/${dir}.part")
  file(GLOB top LIST_DIRECTORIES true "${S}/${dir}.part/*")
  list(LENGTH top count)
  if(count EQUAL 1 AND IS_DIRECTORY "${top}")
    set(unpacked "${top}")
  else()
    set(unpacked "${S}/${dir}.part")
  endif()
  file(MAKE_DIRECTORY "${S}/${dir}.whole")
  file(GLOB members "${unpacked}/*")
  foreach(member IN LISTS members)
    get_filename_component(name "${member}" NAME)
    string(TOLOWER "${name}" lower)
    file(RENAME "${member}" "${S}/${dir}.whole/${lower}")
  endforeach()
  foreach(tool shc asmsh lnk cnvs)
    if(NOT EXISTS "${S}/${dir}.whole/${tool}.exe")
      message(FATAL_ERROR "${dir}: no ${tool}.exe")
    endif()
  endforeach()
  file(REMOVE_RECURSE "${S}/${dir}" "${S}/${dir}.part")
  file(RENAME "${S}/${dir}.whole" "${S}/${dir}")
  file(REMOVE "${S}/${archive}.part")
endfunction()

foreach(release R10 R26 R32)
  sa_fetch_release("${${release}}")
  # A path from the top of the tree, which the tools take, and the files a
  # step that runs the release depends on, so a changed release rebuilds
  # what it built
  if(IS_ABSOLUTE "${${release}}")
    file(RELATIVE_PATH ${release}_REL "${S}" "${${release}}")
  else()
    set(${release}_REL "${${release}}")
  endif()
  file(GLOB ${release}_FILES "${S}/${${release}_REL}/*")
  if(NOT ${release}_FILES)
    message(FATAL_ERROR "${${release}}: no release of SHC there")
  endif()
endforeach()

if(WIBO)
  if(NOT EXISTS "${S}/${WIBO}" AND WIBO STREQUAL "tools/wibo-i686")
    sa_pinned_hash("tools/wibo-i686" hash)
    file(DOWNLOAD "https://github.com/decompals/wibo/releases/download/1.2.0/wibo-i686" "${S}/tools/wibo-i686"
         EXPECTED_HASH SHA256=${hash})
    file(CHMOD "${S}/tools/wibo-i686" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
         WORLD_READ WORLD_EXECUTE)
  endif()
  list(APPEND R10_FILES "${S}/${WIBO}")
  list(APPEND R26_FILES "${S}/${WIBO}")
  list(APPEND R32_FILES "${S}/${WIBO}")
endif()
# A stamp for each release, which a change to any of its files touches
foreach(release R10 R26 R32)
  string(TOLOWER ${release} lower)
  add_custom_command(OUTPUT ${B}/stamps/${lower}.stamp DEPENDS ${${release}_FILES}
    COMMAND ${CMAKE_COMMAND} -E touch ${B}/stamps/${lower}.stamp VERBATIM)
  set(${release}_FILES ${B}/stamps/${lower}.stamp)
endforeach()
# What the graph's commands name the releases and wibo by
set(R10 "${R10_REL}")
set(R26 "${R26_REL}")
set(R32 "${R32_REL}")
set(SA_LAUNCHER "${WIBO}")

# Each step runs from the top of the tree. link.py and relink.py take R32
# and WIBO from the environment, as the Makefile exports them
set(SA_STEP ../cmake/step.py --env "R32=${R32}" --env "WIBO=${WIBO}")
set(SA_SHC ../cmake/shc.py)

# ---------------------------------------------------------------------------
# The vendored host tools: gdi, prskit and shckit, which build once their
# files pass tools/vendor.py --check

add_custom_command(OUTPUT ${B}/tools/vendored.ok
  DEPENDS ${S}/tools/SHA256SUMS ${S}/tools/vendor.py ${S}/tools/sums.py ${S}/tools/images.py ${S}/tools/tables.py
          ${S}/tools/tool.py
  COMMAND ${SA_PYTHON} ${SA_STEP} --touch build/tools/vendored.ok tools/vendor.py --check
  COMMENT "vendor tools/gdi tools/prskit tools/shckit" VERBATIM)
add_custom_target(vendored DEPENDS ${B}/tools/vendored.ok)
foreach(tool gdi prskit shckit)
  add_executable(${tool} tools/${tool}/${tool}.c tools/${tool}/main.c)
  set_target_properties(${tool} PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
                                           RUNTIME_OUTPUT_DIRECTORY ${B})
  target_compile_options(${tool} PRIVATE -Wall -Wextra -Wpedantic -O2)
  if(WIN32)
    # The vendored sources stay as their repositories have them, and a header
    # gives them the POSIX calls they make
    target_compile_options(${tool} PRIVATE -include ${S}/cmake/posix_compat.h)
  endif()
  add_dependencies(${tool} vendored)
endforeach()
set(SA_SHCKIT "build/shckit${CMAKE_EXECUTABLE_SUFFIX}")
set(SA_PRSKIT "build/prskit${CMAKE_EXECUTABLE_SUFFIX}")
set(SA_GDI "build/gdi${CMAKE_EXECUTABLE_SUFFIX}")
set(SA_SHCKIT_DEP shckit)
set(SA_PRSKIT_DEP prskit)
set(SA_GDI_DEP gdi)

# ---------------------------------------------------------------------------
# make dc's toolchain and SH4ZAM. SA_SH_ELF is dc.mk's SH_ELF: the GCC 16.2
# toolchain for sh-elf, a path from the top of the tree or absolute. Its
# default, tools/sh-elf, is the one cmake/toolchain.py builds, as make does
set(SA_SH_ELF "tools/sh-elf" CACHE STRING "make dc's sh-elf toolchain, from the top of the tree or absolute")
if(IS_ABSOLUTE "${SA_SH_ELF}")
  set(SA_SH_ELF_GCC "${SA_SH_ELF}/bin/sh-elf-gcc${CMAKE_EXECUTABLE_SUFFIX}")
else()
  set(SA_SH_ELF_GCC "${S}/${SA_SH_ELF}/bin/sh-elf-gcc${CMAKE_EXECUTABLE_SUFFIX}")
endif()
set(SA_GCC ../cmake/gcc.py)
if(SA_SH_ELF STREQUAL "tools/sh-elf" AND EXISTS "${SA_SH_ELF_GCC}")
  # The toolchain the build makes has a receipt: refuse one built otherwise
  execute_process(COMMAND "${SA_PYTHON}" cmake/toolchain.py --check WORKING_DIRECTORY "${S}"
                  RESULT_VARIABLE SA_RECEIPT_RESULT)
  if(NOT SA_RECEIPT_RESULT EQUAL 0)
    message(FATAL_ERROR "tools/sh-elf: its request.txt names another build than cmake/toolchain.py's; "
                        "remove tools/sh-elf, and the build makes it again")
  endif()
endif()
if(SA_SH_ELF STREQUAL "tools/sh-elf")
  add_custom_command(OUTPUT ${SA_SH_ELF_GCC}
    DEPENDS ${S}/cmake/toolchain.py ${S}/tools/SHA256SUMS
    COMMAND ${SA_PYTHON} ../cmake/toolchain.py
    COMMENT "build tools/sh-elf" USES_TERMINAL VERBATIM)
endif()
# SH4ZAM's files, fetched and checked against tools/SHA256SUMS
file(STRINGS ${S}/tools/SHA256SUMS SA_SH4ZAM_LINES REGEX "  tools/sh4zam/")
set(SA_SH4ZAM_FILES "")
foreach(line IN LISTS SA_SH4ZAM_LINES)
  string(REGEX REPLACE "^[0-9a-f]+  " "" path "${line}")
  list(APPEND SA_SH4ZAM_FILES ${S}/${path})
endforeach()
add_custom_command(OUTPUT ${S}/tools/sh4zam/fetched.txt ${SA_SH4ZAM_FILES}
  DEPENDS ${S}/tools/SHA256SUMS
  COMMAND ${SA_PYTHON} ../cmake/step.py --fetch-sh4zam
  COMMENT "fetch tools/sh4zam" VERBATIM)

# ---------------------------------------------------------------------------
# The matching build's graph

# The release whose disc the PC game reads: jp, the reference, whose disc
# orig/ holds and the tables describe, or a directory of versions/, whose
# disc lies in orig/VERSION/ (ENGINE.md#versions). Another release builds
# pc and play alone
set(SA_VERSION "jp" CACHE STRING "the release whose disc the PC game reads: jp, orig/'s, or a directory of versions/")
execute_process(COMMAND "${SA_PYTHON}" cmake/graph.py build/graph.cmake ${SA_VERSION} WORKING_DIRECTORY "${S}"
                RESULT_VARIABLE SA_GRAPH_RESULT)
if(NOT SA_GRAPH_RESULT EQUAL 0)
  message(FATAL_ERROR "cmake/graph.py failed")
endif()
include(${B}/graph.cmake)

# The graph reads the tables and the sources' names and text: a change to
# any configures the build again. CONFIGURE_DEPENDS checks the directories
# for a file added or removed at each build
file(GLOB SA_TABLE_FILES CONFIGURE_DEPENDS ${S}/config/*/*.txt ${S}/versions/*/*.txt ${S}/versions/*/SHA256SUMS
     ${S}/versions/*/maps/*.txt)
file(GLOB_RECURSE SA_SOURCE_FILES CONFIGURE_DEPENDS
     ${S}/src/*.c ${S}/src/*.src ${S}/sdk/*.c ${S}/sdk/*.src ${S}/modules/*.c ${S}/modules/*.src
     ${S}/events/*.c ${S}/events/*.src ${S}/loader/*.c ${S}/loader/*.src)
file(GLOB_RECURSE SA_HEADER_FILES CONFIGURE_DEPENDS
     ${S}/src/*.h ${S}/sdk/*.h ${S}/modules/*.h ${S}/events/*.h ${S}/loader/*.h)
file(GLOB SA_GRAPH_TOOLS ${S}/cmake/*.py)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${SA_TABLE_FILES} ${SA_GRAPH_TOOLS} ${S}/tools/tags.py ${S}/tools/images.py ${S}/tools/tables.py)

# The original files orig/ lacks come from the .gdi there, and another
# release's, from the .gdi in orig/VERSION/
file(GLOB SA_GDI_IMAGES "${S}/${SA_ORIG_DIR}/*.gdi" "${S}/${SA_ORIG_DIR}/*.GDI")
set(SA_MISSING "")
foreach(path IN LISTS SA_ORIG)
  if(NOT EXISTS "${S}/${path}")
    list(APPEND SA_MISSING "${path}")
  endif()
endforeach()
if(SA_MISSING)
  list(TRANSFORM SA_MISSING PREPEND "${S}/" OUTPUT_VARIABLE SA_MISSING_PATHS)
  list(LENGTH SA_GDI_IMAGES SA_GDI_COUNT)
  if(SA_GDI_COUNT EQUAL 1)
    file(RELATIVE_PATH SA_GDI_IMAGE "${S}" "${SA_GDI_IMAGES}")
    add_custom_command(OUTPUT ${SA_MISSING_PATHS}
      DEPENDS gdi ${SA_GDI_IMAGES} ${S}/SHA256SUMS
      COMMAND ${SA_PYTHON} ${SA_STEP} --unpack "${SA_GDI}" "${SA_GDI_IMAGE}" ${SA_MISSING}
      COMMENT "gdi ${SA_GDI_IMAGE}" VERBATIM)
  else()
    add_custom_command(OUTPUT ${SA_MISSING_PATHS}
      COMMAND ${CMAKE_COMMAND} -E echo
              "${SA_ORIG_DIR}/ lacks ${SA_MISSING}; put them there as the disc names them, or put the disc's .gdi and its tracks there"
      COMMAND ${CMAKE_COMMAND} -E false
      COMMENT "no disc in ${SA_ORIG_DIR}/" VERBATIM)
  endif()
endif()

# ---------------------------------------------------------------------------
# Goals

# make: build every binary and check each against SHA256SUMS
if(SA_VERSION STREQUAL "jp")
  add_custom_target(matching ALL DEPENDS ${B}/all.ok)
else()
  # another release builds pc and play alone; the matching build rebuilds
  # the reference's bytes
  add_custom_target(matching DEPENDS ${B}/all.ok)
endif()
# make check: check disc-free linked sources and README.md's numbers
add_custom_target(check DEPENDS ${B}/check.ok)
# make stub-includes: write the stub .inc files the sources include, for clangd
add_custom_target(stub-includes DEPENDS ${SA_STUB_INCLUDES})

# make relink: link each binary whole, and compare it with its splice
set(SA_RELINKED "")
foreach(conf IN LISTS SA_CONFS)
  list(APPEND SA_RELINKED ${B}/relink/${conf}.bin)
endforeach()
add_custom_target(relink DEPENDS ${SA_RELINKED})
# make shift: link each binary at two shifted bases, and check its words
add_custom_target(shift DEPENDS ${B}/relink/fixed.txt)

# make offsets: write each body source's table of offsets, in offsets/
add_custom_target(offsets
  COMMAND ${SA_PYTHON} ${SA_STEP} --offsets ${B}/lists/offsets.txt ${B}/lists/orphaned.txt
  DEPENDS ${SA_BUILT_OFFSETS} WORKING_DIRECTORY ${B} VERBATIM)

# make progress: report what writes the code, and write README.md's numbers
add_custom_target(progress
  COMMAND ${SA_PYTHON} ${SA_STEP} tools/progress.py @@${SA_ROUTES_FILE}
  COMMAND ${SA_PYTHON} ${SA_STEP} tools/progress.py --write @@${SA_ROUTES_FILE}
  DEPENDS ${SA_CHECKED} WORKING_DIRECTORY ${B} VERBATIM)

# make review: list each open @asm tag, and count the @asm tags by kind
add_custom_target(review
  COMMAND ${SA_PYTHON} ${SA_STEP} tools/tags.py --review @@build/lists/c_files.txt @@build/lists/asm_src.txt
  WORKING_DIRECTORY ${B} VERBATIM)

# make dc: build the port with GCC, every object and every image's link
add_custom_target(dc DEPENDS ${SA_DC_OBJECTS} ${B}/dc/manifest.txt)
# make dc-disc: a disc of the port, from orig/'s .gdi
add_custom_target(dc-disc DEPENDS ${B}/dc/disc.stamp)
# make dc-check: the port's objects that need no disc, and their sums
add_custom_target(dc-check
  COMMAND ${SA_PYTHON} ${SA_STEP} --status census config/1st_read/census.txt tools/census.py
  DEPENDS ${B}/dc/imports.ok ${B}/dc/check.txt ${SA_READS} ${B}/dc/offsets.ok
  WORKING_DIRECTORY ${B} VERBATIM)
# make dc-order: lay config/1st_read/order.txt for the objects as built;
# -DSA_SEARCH=ON or -DSA_PACK=ON asks for a search or a packed layout
option(SA_SEARCH "make dc-order searches the whole block" OFF)
option(SA_PACK "make dc-order packs the warm rows" OFF)
set(SA_ORDER_FLAGS "")
if(SA_SEARCH)
  list(APPEND SA_ORDER_FLAGS --search)
endif()
if(SA_PACK)
  list(APPEND SA_ORDER_FLAGS --pack)
endif()
add_custom_target(dc-order
  COMMAND ${SA_PYTHON} ${SA_STEP} --mkdir build/dc/order ${SA_DC_SPEC_ORDER}
  COMMAND ${SA_PYTHON} ${SA_STEP} --env "SH_ELF=${SA_SH_ELF}" tools/order.py ${SA_ORDER_FLAGS}
          build/dc/order/spec.txt build/dc/order
  DEPENDS ${SA_DC_ORDER_DEPS} WORKING_DIRECTORY ${B} VERBATIM)

# make lint: the C's guards, tags and asm statements, the assembly, the turn
# windows, and, where tools/llvm/ holds the pinned clang-format and
# clang-tidy, the format and tidy
if(SA_CLANG_TOOLS)
  add_custom_target(lint DEPENDS ${SA_LINT})
  # make format: format every C file in place
  add_custom_target(format
    COMMAND ${SA_PYTHON} ${SA_STEP} tools/llvm/bin/clang-format -i @@build/lists/lint_c.txt
    WORKING_DIRECTORY ${B} VERBATIM)
else()
  add_custom_target(lint DEPENDS ${SA_LINT}
    COMMAND ${CMAKE_COMMAND} -E echo
            "lint: no format or tidy: the pinned clang-format and clang-tidy are x86-64 Linux and macOS wheels, which make lint installs in tools/llvm/"
    VERBATIM)
  add_custom_target(format
    COMMAND ${CMAKE_COMMAND} -E echo
            "format: the pinned clang-format is an x86-64 Linux and macOS wheel, which make format installs in tools/llvm/"
    COMMAND ${CMAKE_COMMAND} -E false VERBATIM)
endif()

# make test: run the tests, and check the vendored tools' files
add_custom_target(test
  COMMAND ${CMAKE_COMMAND} -E env PYTHONPATH=tools:tests PYTHONPYCACHEPREFIX=build/pycache
          ${SA_PYTHON} -m unittest discover -s tests -q
  COMMAND ${SA_PYTHON} cmake/step.py tools/vendor.py --check
  WORKING_DIRECTORY ${S} USES_TERMINAL VERBATIM)

# The PC game: cmake/pc.cmake
include(cmake/pc.cmake)
