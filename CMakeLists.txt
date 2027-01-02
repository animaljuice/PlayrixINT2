cmake_minimum_required(VERSION 3.21)
project(match3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ---- GLFW (window/input, all platforms) ----
# Sources are downloaded once into third_party/ and shared by every build dir / IDE.
set(GLFW_VERSION 3.4)
set(GLFW_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw-${GLFW_VERSION})
if(NOT EXISTS ${GLFW_DIR}/CMakeLists.txt)
    set(_glfw_zip ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw-${GLFW_VERSION}.zip)
    message(STATUS "Downloading GLFW ${GLFW_VERSION}...")
    file(DOWNLOAD
        https://github.com/glfw/glfw/releases/download/${GLFW_VERSION}/glfw-${GLFW_VERSION}.zip
        ${_glfw_zip}
        EXPECTED_HASH SHA256=b5ec004b2712fd08e8861dc271428f048775200a2df719ccf575143ba749a3e9
        SHOW_PROGRESS)
    file(ARCHIVE_EXTRACT INPUT ${_glfw_zip} DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
    file(REMOVE ${_glfw_zip})
endif()

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
# X11 only on Linux (works under XWayland too) - fewer system packages required.
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
add_subdirectory(${GLFW_DIR} ${CMAKE_BINARY_DIR}/glfw EXCLUDE_FROM_ALL)

find_package(OpenGL REQUIRED)

# ---- Dear ImGui (GLFW + OpenGL3 backends) ----
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
if(APPLE)
    target_compile_definitions(imgui PUBLIC GL_SILENCE_DEPRECATION)
endif()

# ---- Game logic ----
# Deliberately not linked to ImGui, so it can be tested without a window.
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.h
)
add_library(match3_core STATIC ${CORE_SOURCES})
target_include_directories(match3_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---- Game ----
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp
)
list(REMOVE_ITEM GAME_SOURCES ${CORE_SOURCES})
add_executable(match3
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/main.cpp
    ${GAME_SOURCES}
)
target_include_directories(match3 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(match3 PRIVATE match3_core imgui)

# ---- Tests ----
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.h
)
add_executable(match3_tests
    ${TEST_SOURCES}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/view/step_animation.cpp # the only part of the view without ImGui
)
target_link_libraries(match3_tests PRIVATE match3_core)
add_test(NAME match3_tests COMMAND match3_tests)

foreach(target match3 match3_core match3_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()
if(MSVC)
    target_compile_options(imgui PRIVATE /utf-8)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT match3)
endif()

set_target_properties(match3 match3_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    XCODE_SCHEME_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)
