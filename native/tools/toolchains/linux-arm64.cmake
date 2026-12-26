# Cross build for Linux on 64-bit ARM (glibc 2.35 on) from a Mac: linux.cmake with the other processor.
set(RR_LINUX_CPU aarch64)
include("${CMAKE_CURRENT_LIST_DIR}/linux.cmake")
