# CMake toolchain file for C++ that mixes with the system's own
# compilers: like plan9-kencc-amd64.cmake, for arm64, whose objects
# are .7 files.
include("${CMAKE_CURRENT_LIST_DIR}/plan9-amd64.cmake")
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER_TARGET aarch64-unknown-plan9-kencc)
set(CMAKE_CXX_COMPILER_TARGET aarch64-unknown-plan9-kencc)
set(CMAKE_ASM_COMPILER_TARGET aarch64-unknown-plan9-kencc)
set(CMAKE_C_FLAGS_INIT "")
# -nostdinc++, which libc++'s own build uses, takes away these too
set(CMAKE_CXX_FLAGS_INIT "-isystem ${PLAN9_ROOT}/sys/include/clang/kencc-c++/c -isystem ${CMAKE_CURRENT_LIST_DIR}/../../libunwind/include")
