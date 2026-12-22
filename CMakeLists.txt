cmake_minimum_required(VERSION 3.21)
project(prunops VERSION 0.1.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Concurrent Qml Quick QuickControls2 Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB prunops_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM prunops_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(prunops_core STATIC ${prunops_sources})
target_include_directories(prunops_core PUBLIC src)
target_link_libraries(prunops_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Concurrent Qt6::Qml Qt6::Quick Qt6::QuickControls2)
target_compile_options(prunops_core PUBLIC
  $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>)

add_executable(prunops src/main.cpp src/resources.qrc)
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
