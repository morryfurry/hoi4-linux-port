cmake_minimum_required(VERSION 3.20)
project(hoi4_perf_accel_linux LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(hoi4_perf_accel_linux SHARED
    src/elf_view.cpp
    src/sig_scan.cpp
    src/x64_len.cpp
    src/hook_x64.cpp
    src/proc_guard.cpp
    src/port_hooks.cpp
    src/anchor_scan.cpp
    src/demo_count.cpp
    src/accel_zlib.cpp
    src/accel_topo.cpp
    src/accel_vfs.cpp
    src/accel_render.cpp
    src/accel_prefetch.cpp
    src/accel_malloc.cpp
    src/accel_asyncsave.cpp
    src/anchor_cache.cpp
    src/accel_probe.cpp
    src/accel_sampler.cpp
    src/accel_mp.cpp
    src/accel_threadpool.cpp
    src/accel_spin.cpp
    src/accel_algo.cpp
    src/accel_math.cpp
    src/accel_yield.cpp
    src/accel_sim.cpp
    src/accel_jit.cpp
    src/accel_sched.cpp
    src/accel_asset.cpp
    src/fn_bounds.cpp
    src/preload_main.cpp)
target_include_directories(hoi4_perf_accel_linux PRIVATE src)
target_compile_options(hoi4_perf_accel_linux PRIVATE -O2 -Wall -Wextra -fno-omit-frame-pointer)
target_link_libraries(hoi4_perf_accel_linux PRIVATE dl)

enable_testing()
add_executable(test_linux_port tests/test_linux_port.cpp
    src/elf_view.cpp src/sig_scan.cpp src/x64_len.cpp src/hook_x64.cpp
    src/proc_guard.cpp src/port_hooks.cpp src/anchor_scan.cpp src/demo_count.cpp src/fn_bounds.cpp)
target_include_directories(test_linux_port PRIVATE src)
target_compile_options(test_linux_port PRIVATE -O2 -Wall -Wextra -fno-omit-frame-pointer)
target_link_libraries(test_linux_port PRIVATE dl)
add_test(NAME linux_port_self_test COMMAND test_linux_port)

add_executable(test_anchor_real tests/test_anchor_real.cpp
    src/elf_view.cpp src/anchor_scan.cpp src/anchor_cache.cpp src/proc_guard.cpp src/fn_bounds.cpp)
target_include_directories(test_anchor_real PRIVATE src)
target_compile_options(test_anchor_real PRIVATE -O2 -Wall -Wextra)
add_test(NAME linux_anchor_real COMMAND test_anchor_real)
set_tests_properties(linux_anchor_real PROPERTIES ENVIRONMENT "HOI4_BIN=$ENV{HOME}/.steam/steam/steamapps/common/Hearts of Iron IV/hoi4")

add_executable(test_accel tests/test_accel.cpp
    src/accel_zlib.cpp src/accel_topo.cpp src/accel_vfs.cpp src/accel_render.cpp
    src/accel_prefetch.cpp src/accel_malloc.cpp src/accel_asyncsave.cpp src/proc_guard.cpp
    src/elf_view.cpp src/x64_len.cpp src/hook_x64.cpp
    src/accel_probe.cpp src/demo_count.cpp src/port_hooks.cpp src/anchor_scan.cpp src/sig_scan.cpp
    src/accel_sampler.cpp src/accel_mp.cpp src/accel_threadpool.cpp src/accel_spin.cpp src/accel_algo.cpp src/accel_sim.cpp src/accel_jit.cpp src/accel_sched.cpp src/accel_asset.cpp src/accel_math.cpp src/accel_yield.cpp src/fn_bounds.cpp)
target_include_directories(test_accel PRIVATE src)
target_compile_options(test_accel PRIVATE -O2 -Wall -Wextra)
target_link_libraries(test_accel PRIVATE dl z)
add_test(NAME linux_accel COMMAND test_accel)

add_executable(anchor_explore tools/anchor_explore.cpp
    src/elf_view.cpp src/anchor_scan.cpp src/proc_guard.cpp)
target_include_directories(anchor_explore PRIVATE src)
target_compile_options(anchor_explore PRIVATE -O2 -Wall -Wextra)
