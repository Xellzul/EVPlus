# version.cmake -- the build's version, from the git tags (Docs/Releasing.md). Run at every build:
#   cmake -DSOURCE_DIR=<repo> -DOUT_DIR=<dir> -DCHANNEL=<dev|nightly|pr|release> [-DOVERRIDE=<version>] -P version.cmake
# Writes <dir>/evplus_version.h, evplus_version.txt (the version) and evplus_version.env (KEY=value lines for CI),
# each only when its text changed, so an unchanged version rebuilds nothing.
#
#   on a tag vX.Y.Z, clean:  X.Y.Z
#   otherwise:               X.Y.(Z+1)-<channel>.<commits since the tag>+<commit>[.dirty]
#   no git:                  0.0.0-unknown (or OVERRIDE)

if(NOT CHANNEL)
  set(CHANNEL dev)
endif()
set(major 0)
set(minor 0)
set(patch 0)
set(build 0)
set(commit "")
set(date "")
set(version 0.0.0-unknown)

find_package(Git QUIET)
set(have_git FALSE)
if(GIT_FOUND AND NOT OVERRIDE)
  # a source tarball unpacked inside some other repository must not take that repository's version
  execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --show-toplevel WORKING_DIRECTORY ${SOURCE_DIR}
                  OUTPUT_VARIABLE top OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE rc ERROR_QUIET)
  if(rc EQUAL 0)
    file(REAL_PATH "${top}" top)
    file(REAL_PATH "${SOURCE_DIR}" src)
    if(top STREQUAL src)
      set(have_git TRUE)
    endif()
  endif()
endif()

if(have_git)
  execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short=7 HEAD WORKING_DIRECTORY ${SOURCE_DIR}
                  OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process(COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD WORKING_DIRECTORY ${SOURCE_DIR}
                  OUTPUT_VARIABLE build OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process(COMMAND ${GIT_EXECUTABLE} log -1 --format=%cs WORKING_DIRECTORY ${SOURCE_DIR}
                  OUTPUT_VARIABLE date OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  # release tags only: not `nightly`, not pre-release tags like v0.2.0-rc1
  execute_process(COMMAND ${GIT_EXECUTABLE} describe --tags --match "v[0-9]*" --exclude "v*-*" --long --dirty
                          --abbrev=7
                  WORKING_DIRECTORY ${SOURCE_DIR}
                  OUTPUT_VARIABLE described OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE rc ERROR_QUIET)
  set(commits 0)
  set(dirty "")
  if(rc EQUAL 0 AND described MATCHES "^v([0-9]+)\\.([0-9]+)\\.([0-9]+)-([0-9]+)-g[0-9a-f]+(-dirty)?$")
    set(major ${CMAKE_MATCH_1})
    set(minor ${CMAKE_MATCH_2})
    set(patch ${CMAKE_MATCH_3})
    set(commits ${CMAKE_MATCH_4})
    if(CMAKE_MATCH_5)
      set(dirty .dirty)
    endif()
  else()
    # no release tag yet: count from the first commit
    set(commits ${build})
    execute_process(COMMAND ${GIT_EXECUTABLE} status --porcelain --untracked-files=no WORKING_DIRECTORY ${SOURCE_DIR}
                    OUTPUT_VARIABLE changes OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(changes)
      set(dirty .dirty)
    endif()
  endif()
  if(commits EQUAL 0 AND NOT dirty AND rc EQUAL 0)
    set(version ${major}.${minor}.${patch})
  else()
    math(EXPR patch "${patch} + 1")
    set(version ${major}.${minor}.${patch}-${CHANNEL}.${commits}+${commit}${dirty})
  endif()
elseif(OVERRIDE)
  set(version ${OVERRIDE})
  if(OVERRIDE MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)")
    set(major ${CMAKE_MATCH_1})
    set(minor ${CMAKE_MATCH_2})
    set(patch ${CMAKE_MATCH_3})
  endif()
endif()

# a Windows version field is 16 bits
if(build GREATER 65535)
  set(build 65535)
endif()

file(MAKE_DIRECTORY ${OUT_DIR})
file(CONFIGURE OUTPUT ${OUT_DIR}/evplus_version.h @ONLY CONTENT
"/* evplus_version.h -- written by cmake/version.cmake at build time; do not edit */
#define EVPLUS_VERSION \"${version}\"
#define EVPLUS_VERSION_MAJOR ${major}
#define EVPLUS_VERSION_MINOR ${minor}
#define EVPLUS_VERSION_PATCH ${patch}
#define EVPLUS_BUILD ${build}
#define EVPLUS_COMMIT \"${commit}\"
#define EVPLUS_DATE \"${date}\"
")
file(CONFIGURE OUTPUT ${OUT_DIR}/evplus_version.txt @ONLY CONTENT "${version}\n")
file(CONFIGURE OUTPUT ${OUT_DIR}/evplus_version.env @ONLY CONTENT
"EVPLUS_VERSION=${version}
EVPLUS_SHORT_VERSION=${major}.${minor}.${patch}
EVPLUS_BUILD=${build}
")
