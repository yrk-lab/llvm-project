# CMake toolchain file for C++ that mixes with the system's own
# compilers: like plan9-amd64.cmake, but for the kencc environment,
# whose objects are .6 files.
include("${CMAKE_CURRENT_LIST_DIR}/plan9-amd64.cmake")
set(CMAKE_C_COMPILER_TARGET x86_64-unknown-plan9-kencc)
set(CMAKE_CXX_COMPILER_TARGET x86_64-unknown-plan9-kencc)
set(CMAKE_ASM_COMPILER_TARGET x86_64-unknown-plan9-kencc)
set(CMAKE_C_FLAGS_INIT "")
# -nostdinc++, which libc++'s own build uses, takes away these too
set(CMAKE_CXX_FLAGS_INIT "-isystem ${PLAN9_ROOT}/sys/include/clang/kencc-c++/c -isystem ${CMAKE_CURRENT_LIST_DIR}/../../libunwind/include")
