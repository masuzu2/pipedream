cmake_minimum_required(VERSION 3.20)
project(PipeDream CXX)
set(CMAKE_CXX_STANDARD 20)

add_executable(pipedream WIN32
  resources/pipedream.rc
  src/main.cpp src/window.cpp src/renderer.cpp src/thumbnail.cpp
  src/picker.cpp src/winfilter.cpp src/hotkeys.cpp src/config.cpp src/tray.cpp)
target_compile_options(pipedream PRIVATE /utf-8)
target_compile_definitions(pipedream PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(pipedream PRIVATE d3d11 dxgi dwmapi shell32 advapi32)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/thirdparty/imgui)
target_sources(pipedream PRIVATE
  ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_win32.cpp ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp)
target_include_directories(pipedream PRIVATE ${IMGUI_DIR} ${IMGUI_DIR}/backends src)

add_executable(pipedream_tests tests/test_main.cpp tests/config_test.cpp tests/winfilter_test.cpp
  tests/picker_test.cpp
  src/config.cpp src/winfilter.cpp src/picker.cpp)
target_link_libraries(pipedream_tests PRIVATE dwmapi)
target_compile_options(pipedream_tests PRIVATE /utf-8)
target_compile_definitions(pipedream_tests PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

enable_testing()
add_test(NAME unit COMMAND pipedream_tests)
