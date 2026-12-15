cmake_minimum_required(VERSION 3.20)
project(Auralis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AURALIS_BUILD_TESTS "Build the Auralis unit tests" ON)
option(AURALIS_BUILD_EXAMPLES "Build the Auralis examples" ON)

# The Dear ImGui/BUI based rendering backend. Kept untouched and independent:
# none of the auralis_* libraries below may include or link it.
add_subdirectory(3rd-src/BUI)

# On macOS BUI presents through its CPU software rasterizer (bui_gpu), which is then
# on the hot path of every frame. A Debug build would compile it at -O0 and dominate
# the frame time (a 3456x2234 frame takes ~220 ms, < 5 FPS), so that third party
# raster library alone is optimized; every Auralis target keeps -g -O0 for debugging.
if(TARGET bui_gpu AND NOT MSVC)
  target_compile_options(bui_gpu PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()

set(AURALIS_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(AURALIS_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(auralis_warnings INTERFACE)
if(MSVC)
  target_compile_options(auralis_warnings INTERFACE /W4 /utf-8)
else()
  target_compile_options(auralis_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Declares one headless library. Everything under include/auralis is public,
# everything under src is private implementation detail.
function(auralis_add_library target)
  add_library(${target} STATIC ${ARGN})
  target_include_directories(${target} PUBLIC $<BUILD_INTERFACE:${AURALIS_INCLUDE_DIR}>)
  target_include_directories(${target} PRIVATE ${AURALIS_SRC_DIR})
  target_link_libraries(${target} PRIVATE auralis_warnings)
  set_target_properties(${target} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
endfunction()

# Reactive: properties, bindings, computed values, dirty scheduling.
# No other auralis module and no BUI/ImGui is visible from here.
auralis_add_library(auralis_reactive
    src/reactive/ReactiveScheduler.cpp
)

# Layout: pure geometry, no rendering, no widgets.
auralis_add_library(auralis_layout
    src/layout/LayoutTypes.cpp
    src/layout/Constraints.cpp
    src/layout/EdgeInsets.cpp
    src/layout/FlexLayout.cpp
    src/layout/LayoutEngine.cpp
)

# Styling: colors, text/box styles, themes.
auralis_add_library(auralis_styling
    src/styling/Color.cpp
    src/styling/Theme.cpp
)

# Rendering abstraction: renderer interface, input state, text metrics.
auralis_add_library(auralis_rendering
    src/rendering/InputContext.cpp
    src/rendering/TextMetrics.cpp
)
target_link_libraries(auralis_rendering PUBLIC auralis_layout auralis_styling)

# Core widget system: identity, tree, lifecycle.
auralis_add_library(auralis_core
    src/core/Application.cpp
    src/core/Widget.cpp
    src/core/WidgetId.cpp
    src/core/WidgetTree.cpp
)
target_link_libraries(auralis_core PUBLIC auralis_layout auralis_rendering auralis_reactive)

# Widget library: Phase 1 primitives and the Phase 5 modern components.
auralis_add_library(auralis_widgets
    src/widgets/TextWidget.cpp
    src/widgets/ButtonWidget.cpp
    src/widgets/FlexWidget.cpp
    src/widgets/BoxWidgets.cpp
    src/widgets/Builders.cpp
    src/widgets/StackWidget.cpp
    src/widgets/CardWidget.cpp
    src/widgets/ScaffoldWidget.cpp
    src/widgets/TextFieldWidget.cpp
    src/widgets/ToggleWidgets.cpp
    src/widgets/SliderWidget.cpp
    src/widgets/ComboBoxWidget.cpp
    src/widgets/ScrollWidgets.cpp
    src/widgets/OverlayWidgets.cpp
    src/widgets/ThemeProviderWidget.cpp
)
target_link_libraries(auralis_widgets PUBLIC
    auralis_core
    auralis_layout
    auralis_reactive
    auralis_styling
    auralis_rendering
)

# Aggregate: everything a headless application (or the tests) needs.
add_library(auralis_headless INTERFACE)
target_link_libraries(auralis_headless INTERFACE
    auralis_core
    auralis_layout
    auralis_reactive
    auralis_rendering
    auralis_styling
    auralis_widgets
)

# BUI / Dear ImGui backend. The only module that may include imgui.h / BUI_kit.h.
add_library(auralis_backend_imgui STATIC
    src/backend/imgui/ImGuiRenderer.cpp
    src/backend/imgui/ImGuiInput.cpp
    src/backend/imgui/ImGuiBackend.cpp
)
target_include_directories(auralis_backend_imgui PUBLIC $<BUILD_INTERFACE:${AURALIS_INCLUDE_DIR}>)
target_include_directories(auralis_backend_imgui PRIVATE
    ${AURALIS_SRC_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/3rd-src/BUI/bindings/imgui/tests # bui_png.h
)
target_link_libraries(auralis_backend_imgui PRIVATE bui::imgui auralis_warnings)
target_link_libraries(auralis_backend_imgui PUBLIC auralis_headless)
set_target_properties(auralis_backend_imgui PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

# Self registration lives in its own object file, linked directly into every
# consumer: a static library member would otherwise be dropped by the linker and
# Application::create() would find no backend.
add_library(auralis_backend_imgui_registration OBJECT src/backend/imgui/Registration.cpp)
target_link_libraries(auralis_backend_imgui_registration PRIVATE auralis_backend_imgui)

# Everything an application needs: the headless framework plus the backend.
add_library(auralis INTERFACE)
target_link_libraries(auralis INTERFACE
    auralis_headless
    auralis_backend_imgui
    # Objects, not an archive member, so the registration is always on the link line.
    $<TARGET_OBJECTS:auralis_backend_imgui_registration>
    $<LINK_ONLY:auralis_backend_imgui_registration>
)

add_executable(Auralis main.cpp)

if(AURALIS_BUILD_TESTS)
  enable_testing()

  include(FetchContent)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
  set(BUILD_GTEST ON CACHE BOOL "" FORCE)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_Declare(googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG v1.15.2
      GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(googletest)

  add_executable(auralis_tests
      tests/core/WidgetIdTest.cpp
      tests/core/StylingTest.cpp
      tests/core/LayoutTypesTest.cpp
      tests/core/InputContextTest.cpp
      tests/layout/FlexLayoutEngineTest.cpp
      tests/reactive/ReactiveTest.cpp
      tests/widgets/FlexLayoutTest.cpp
      tests/widgets/ReconciliationTest.cpp
      tests/widgets/BoxWidgetsTest.cpp
      tests/widgets/TextButtonTest.cpp
      tests/widgets/WidgetTreeTest.cpp
      tests/widgets/ModernComponentsTest.cpp
      tests/core/ThemeAndAnimationTest.cpp
  )
  target_include_directories(auralis_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  target_link_libraries(auralis_tests PRIVATE auralis_headless auralis_warnings GTest::gtest_main)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # googletest 1.15 is not char8_t clean when built as C++20.
    target_compile_options(auralis_tests PRIVATE -Wno-character-conversion)
  endif()
  set_target_properties(auralis_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

  include(GoogleTest)
  gtest_discover_tests(auralis_tests TEST_PREFIX "Auralis.")

  # Backend smoke tests: real headless rendering through BUI/ImGui.
  add_executable(auralis_backend_tests
      tests/backend/BackendTest.cpp
      tests/backend/ImGuiBackendTest.cpp
  )
  target_include_directories(auralis_backend_tests PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/tests
      # Dear ImGui's public IO API, used to inject mouse input like a real backend
      # would. The archive itself already arrives through `auralis`.
      ${CMAKE_CURRENT_SOURCE_DIR}/3rd-src/BUI/bindings/imgui/extern/imgui
  )
  target_link_libraries(auralis_backend_tests PRIVATE
      auralis
      auralis_warnings
      GTest::gtest_main
  )
  set_target_properties(auralis_backend_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(auralis_backend_tests PRIVATE -Wno-character-conversion)
  endif()
  gtest_discover_tests(auralis_backend_tests TEST_PREFIX "AuralisBackend.")

  if(AURALIS_BUILD_EXAMPLES)
    foreach(example hello_world counter flex_layout reactive_binding dynamic_ui components dashboard)
      set(target auralis_example_${example})
      add_executable(${target} examples/${example}/main.cpp)
      target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples)
      target_link_libraries(${target} PRIVATE auralis auralis_warnings)
      set_target_properties(${target} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    endforeach()

    # Headless benchmark: it measures the framework itself, so it links the
    # headless libraries only (no window, no BUI/ImGui).
    add_executable(auralis_benchmark examples/benchmark/main.cpp)
    target_link_libraries(auralis_benchmark PRIVATE auralis_headless auralis_warnings)
    set_target_properties(auralis_benchmark PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  endif()
endif()
