cmake_minimum_required(VERSION 3.16)
project(LagiGarilMultiHostTests LANGUAGES CXX)

# Standalone host tests. Never use the Vita toolchain for these targets.
# Configure: cmake -S tests/garil_multi -B build-garil-multi-host
# Build:     cmake --build build-garil-multi-host --config Debug
# Test:      ctest --test-dir build-garil-multi-host -C Debug --output-on-failure
include(CTest)
option(LAGI_GARIL_HOST_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)
if(CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "Garil multi tests require a native host compiler")
endif()
if(LAGI_GARIL_HOST_SANITIZERS AND (MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"))
    message(FATAL_ERROR "Combined address/undefined-behavior sanitizers require GNU or Clang")
endif()

foreach(component IN ITEMS controller actor_seed member_motion member_death member_attack lead lead_attack_one lead_attack_two lead_attack_three damage native_models)
    set(target garil_multi_${component}_test)
    add_executable(${target} "../${target}.cpp")
    target_include_directories(${target} PRIVATE "../../include")
    target_compile_features(${target} PRIVATE cxx_std_17)
    # These tests use assert; keep assertions active even in Release.
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -UNDEBUG)
    endif()
    if(LAGI_GARIL_HOST_SANITIZERS)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_link_options(${target} PRIVATE -no-pie)
        endif()
    endif()
    add_test(NAME ${target} COMMAND ${target})
endforeach()
