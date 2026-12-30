cmake_minimum_required(VERSION 3.25)
project(OmniverseLauncher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  imgui
  URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.9.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(
  imgui_dx11 STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(
  imgui_dx11 PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends
)

# Capture short git commit hash for diagnostics banner
set(OMNIVERSE_GIT_COMMIT "unknown")
find_package(Git QUIET)
if (Git_FOUND)
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE _git_hash
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  if (_git_hash)
    set(OMNIVERSE_GIT_COMMIT "${_git_hash}")
  endif ()
endif ()

set(OMNIVERSE_SHARED_CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../omniverse_recomp/src")

set(_omniverse_launcher_sources
  src/main.cpp
  "${OMNIVERSE_SHARED_CONFIG_DIR}/app_config.cpp"
)
if (WIN32)
  find_program(_win_rc_compiler NAMES llvm-rc rc HINTS "C:/Program Files/LLVM/bin")
  if (_win_rc_compiler)
    set(CMAKE_RC_COMPILER "${_win_rc_compiler}" CACHE FILEPATH "" FORCE)
    enable_language(RC)
    list(APPEND _omniverse_launcher_sources src/launcher.rc)
  endif ()
endif ()

add_executable(OmniverseLauncher WIN32 ${_omniverse_launcher_sources})

target_include_directories(OmniverseLauncher PRIVATE "${OMNIVERSE_SHARED_CONFIG_DIR}")

target_compile_definitions(
  OmniverseLauncher
  PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    OMNIVERSE_BUILD_VERSION="1.0.5"
    OMNIVERSE_GIT_COMMIT="${OMNIVERSE_GIT_COMMIT}"
)

target_link_libraries(
  OmniverseLauncher
  PRIVATE
    imgui_dx11
    d3d11
    dxgi
    dwmapi
    shell32
    ole32
    uuid
    user32
    gdi32
    winhttp
)
