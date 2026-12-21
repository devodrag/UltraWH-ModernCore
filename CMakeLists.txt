cmake_minimum_required(VERSION 3.20)
project(ultrawh LANGUAGES CXX RC)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "ModernCore and SA-MP require a 32-bit Windows toolchain")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/utf-8 /EHsc)
elseif(MINGW)
    add_link_options(-static -static-libgcc -static-libstdc++)
endif()
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
add_subdirectory(lib)

add_library(overlay STATIC
    src/config.cpp src/colors.cpp src/menu.cpp src/misc.cpp
    src/plugin.cpp src/wallhack.cpp src/renderer.cpp
    src/samp/base.cpp src/samp/lib.cpp src/samp/player_pool.cpp src/samp/remote_player.cpp)
target_include_directories(overlay PUBLIC src lib/moderncore)
target_link_libraries(overlay PUBLIC imgui nlohmann_json)
if(MSVC)
    target_compile_options(overlay PRIVATE /W4 /wd4201)
endif()
set(PLUGIN_SDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/plugin-sdk" CACHE PATH "Local GTA Plugin-SDK checkout")
if(NOT EXISTS "${PLUGIN_SDK_ROOT}/shared/Events.h")
    include(FetchContent)
    FetchContent_Declare(gta_sdk
        URL https://github.com/DK22Pac/plugin-sdk/archive/15f15b60bbf74c106e1b496ff92c98764abf4605.zip)
    FetchContent_MakeAvailable(gta_sdk)
    set(PLUGIN_SDK_ROOT "${gta_sdk_SOURCE_DIR}")
endif()
add_library(gta_events STATIC src/gta_events.cpp
    "${PLUGIN_SDK_ROOT}/shared/GameVersion.cpp"
    "${PLUGIN_SDK_ROOT}/shared/DynAddress.cpp"
    "${PLUGIN_SDK_ROOT}/shared/Patch.cpp")
target_include_directories(gta_events SYSTEM PRIVATE "${PLUGIN_SDK_ROOT}/shared")
target_compile_definitions(gta_events PRIVATE GTASA)
set_target_properties(gta_events PROPERTIES CXX_STANDARD 23)
configure_file(src/notices.rc.in "${CMAKE_CURRENT_BINARY_DIR}/notices.rc" @ONLY)

add_library(ultrawh SHARED src/main.cpp "${CMAKE_CURRENT_BINARY_DIR}/notices.rc")
set_target_properties(ultrawh PROPERTIES PREFIX "" SUFFIX ".asi")
target_link_libraries(ultrawh PRIVATE overlay gta_events comctl32)
install(TARGETS ultrawh RUNTIME DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_executable(overlay_tests tests/overlay.cpp)
    target_link_libraries(overlay_tests PRIVATE overlay d3d11)
    add_test(NAME overlay_tests COMMAND overlay_tests $<TARGET_FILE:ultrawh>)
    add_executable(layout_tests tests/layout.cpp src/samp/base.cpp src/samp/player_pool.cpp src/samp/remote_player.cpp)
    target_include_directories(layout_tests PRIVATE src)
    add_test(NAME layout_tests COMMAND layout_tests)
endif()
