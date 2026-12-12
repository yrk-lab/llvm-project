# CMake toolchain file: cross build for 9front amd64 with this
# tree's clang.
#
#	cmake -DCMAKE_TOOLCHAIN_FILE=.../plan9/cmake/plan9-amd64.cmake \
#		-DPLAN9_ROOT=/path/to/9front/root -DPLAN9_BIN=/path/to/build/bin ...
#
# PLAN9_ROOT is the sysroot, with APE (plan9/ape) installed in it;
# PLAN9_BIN holds clang, ld.lld, llvm-ar and elf2aout.
set(CMAKE_SYSTEM_NAME Plan9)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}")

set(PLAN9_ROOT "$ENV{PLAN9_ROOT}" CACHE PATH "9front root (sysroot)")
set(PLAN9_BIN "$ENV{PLAN9_BIN}" CACHE PATH "directory of clang and tools")
# try_compile projects see the cache only through this
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PLAN9_ROOT PLAN9_BIN)

set(CMAKE_SYSROOT "${PLAN9_ROOT}")
set(CMAKE_C_COMPILER "${PLAN9_BIN}/clang")
set(CMAKE_CXX_COMPILER "${PLAN9_BIN}/clang++")
set(CMAKE_ASM_COMPILER "${PLAN9_BIN}/clang")
set(CMAKE_C_COMPILER_TARGET x86_64-unknown-plan9)
set(CMAKE_CXX_COMPILER_TARGET x86_64-unknown-plan9)
set(CMAKE_ASM_COMPILER_TARGET x86_64-unknown-plan9)
set(CMAKE_AR "${PLAN9_BIN}/llvm-ar" CACHE FILEPATH "")
set(CMAKE_RANLIB "${PLAN9_BIN}/llvm-ranlib" CACHE FILEPATH "")
set(CMAKE_NM "${PLAN9_BIN}/llvm-nm" CACHE FILEPATH "")

# APE shows POSIX and its extensions only when asked
set(PLAN9_DEFINES "-D_POSIX_SOURCE -D_PLAN9_SOURCE -D_BSD_EXTENSION -D_SUSV2_SOURCE -D_C99_SNPRINTF_EXTENSION -D_LIMITS_EXTENSION -D_RESEARCH_SOURCE")
set(CMAKE_C_FLAGS_INIT "${PLAN9_DEFINES}")
set(CMAKE_CXX_FLAGS_INIT "${PLAN9_DEFINES}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
