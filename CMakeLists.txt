cmake_minimum_required(VERSION 3.21)
project(prunops VERSION 0.2.0 LANGUAGES C CXX)

set(PRUNOPS_VERSION_SUFFIX "-dev.1" CACHE STRING "Optional pre-release version suffix (e.g. -dev.1; empty on prod)")
set(PRUNOPS_FULL_VERSION "${PROJECT_VERSION}${PRUNOPS_VERSION_SUFFIX}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Concurrent Qml Quick QuickControls2 Test)

option(PRUNOPS_DEV_BUILD "Build with Dev branding and icon" OFF)
if(PRUNOPS_VERSION_SUFFIX MATCHES "dev")
  set(PRUNOPS_DEV_BUILD ON)
endif()

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB prunops_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM prunops_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(prunops_core STATIC ${prunops_sources})
target_include_directories(prunops_core PUBLIC src)
target_compile_definitions(prunops_core PUBLIC PRUNOPS_VERSION="${PRUNOPS_FULL_VERSION}")
if(PRUNOPS_DEV_BUILD)
  target_compile_definitions(prunops_core PUBLIC PRUNOPS_DEV_BUILD=1)
endif()
target_link_libraries(prunops_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Concurrent Qt6::Qml Qt6::Quick Qt6::QuickControls2)
target_compile_options(prunops_core PUBLIC
  $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>)

if(WIN32)
  set(PRUNOPS_WIN_RC share/prunops.rc)
  if(PRUNOPS_DEV_BUILD)
    set(PRUNOPS_WIN_RC share/prunops-dev.rc)
  endif()
  add_executable(prunops src/main.cpp src/resources.qrc ${PRUNOPS_WIN_RC})
  # Tiny zero-dependency root launcher for the portable Windows zip (spawns runtime\prunops-app.exe)
  add_executable(prunops_launcher WIN32 src/win_launcher.c ${PRUNOPS_WIN_RC})
  set_target_properties(prunops_launcher PROPERTIES OUTPUT_NAME "prunops-launcher")
  if(MINGW)
    target_compile_options(prunops_launcher PRIVATE -Wall -Wextra -municode)
    target_link_options(prunops_launcher PRIVATE -municode -mwindows -static-libgcc)
  endif()
else()
  add_executable(prunops src/main.cpp src/resources.qrc)
endif()
set_target_properties(prunops PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_libraries(prunops PRIVATE prunops_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(prunops_tests tests/prunops_tests.cpp src/resources.qrc)
target_link_libraries(prunops_tests PRIVATE prunops_core Qt6::Test)
add_test(NAME prunops_tests COMMAND prunops_tests)
set_tests_properties(prunops_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS prunops RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
  install(FILES share/prunops.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES share/prunops.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
  install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/prunops)
endif()
