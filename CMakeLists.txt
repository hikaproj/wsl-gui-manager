cmake_minimum_required(VERSION 3.16)
project(WSLGuiManager VERSION 1.1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

set(CORE_SOURCES
  src/core/text_codec.cpp
  src/core/wsl_commands.cpp
  src/core/wsl_parser.cpp
  src/core/config_ini.cpp
  src/core/template_store.cpp
  src/core/app_settings.cpp
  src/core/tray_model.cpp
  src/core/i18n.cpp
  src/core/process_runner.cpp
  src/core/theme.cpp
  src/core/ui_layout.cpp
)

add_library(wslgm_core STATIC ${CORE_SOURCES})
target_include_directories(wslgm_core PUBLIC src src/core)
if(MSVC)
  target_compile_options(wslgm_core PRIVATE /utf-8 /W3)
else()
  target_compile_options(wslgm_core PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

option(WSLGM_BUILD_TESTS "Build portable core unit tests" ON)
if(WSLGM_BUILD_TESTS)
  enable_testing()
  add_executable(wslgm_tests tests/test_main.cpp)
  target_link_libraries(wslgm_tests PRIVATE wslgm_core)
  if(MSVC)
    target_compile_options(wslgm_tests PRIVATE /utf-8 /W3)
  endif()
  add_test(NAME wslgm_tests COMMAND wslgm_tests)
endif()

if(WIN32)
  if(MSVC)
    set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /nologo /I \"${CMAKE_SOURCE_DIR}\"")
  endif()

  set(UI_SOURCES
    src/ui/fluent.cpp
    src/ui/ui_util.cpp
    src/ui/main.cpp
    src/ui/dialogs.cpp
    src/ui/page_dashboard.cpp
    src/ui/page_install.cpp
    src/ui/page_transfer.cpp
    src/ui/page_templates.cpp
    src/ui/page_mount.cpp
    src/ui/page_config.cpp
    src/ui/page_system.cpp
    src/ui/page_settings.cpp
  )
  add_executable(WSLGuiManager WIN32 ${UI_SOURCES} src/resources/app.rc)
  target_include_directories(WSLGuiManager PRIVATE src src/core src/ui src/resources ${CMAKE_SOURCE_DIR})
  target_compile_definitions(WSLGuiManager PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00 WINVER=0x0A00)
  target_link_libraries(WSLGuiManager PRIVATE wslgm_core comctl32 shell32 shlwapi advapi32 ole32 oleaut32 uuid comdlg32 gdi32 user32 gdiplus dwmapi uxtheme)
  if(MSVC)
    target_compile_options(WSLGuiManager PRIVATE /utf-8 /W3)
    # The manifest (PerMonitorV2, common controls v6, supportedOS) is embedded from app.rc.
    # Disable the linker's default manifest so CVTRES does not see a duplicate MANIFEST resource.
    target_link_options(WSLGuiManager PRIVATE /SUBSYSTEM:WINDOWS /MANIFEST:NO)
  else()
    target_compile_options(WSLGuiManager PRIVATE -Wall -Wextra -Wno-unused-parameter)
    target_link_options(WSLGuiManager PRIVATE -municode -mwindows -static -static-libgcc -static-libstdc++ $<$<CONFIG:Release>:-s>)
  endif()
  set_target_properties(WSLGuiManager PROPERTIES OUTPUT_NAME "WSL-GUI-Manager")
endif()
