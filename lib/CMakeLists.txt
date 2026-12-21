if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui.cpp" OR
   NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/json/single_include/nlohmann/json.hpp")
    message(FATAL_ERROR "Run git submodule update --init lib/imgui lib/json")
endif()
add_library(imgui STATIC imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp imgui/backends/imgui_impl_dx11.cpp imgui/backends/imgui_impl_dx9.cpp)
target_include_directories(imgui SYSTEM PUBLIC imgui)
target_link_libraries(imgui PUBLIC d3d11 d3dcompiler dxgi)
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE json/single_include)
