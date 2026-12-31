# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.24)
project(waldrich-shot VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(APP_ID lu.waldrich.Shot)

find_package(Qt6 6.9 REQUIRED COMPONENTS DBus Gui Quick LinguistTools Test)
find_package(KF6Config REQUIRED)
find_package(KF6WindowSystem REQUIRED)
qt_standard_project_setup(REQUIRES 6.9 I18N_TRANSLATED_LANGUAGES pt es)
include(GNUInstallDirs)

add_compile_definitions(QT_NO_CAST_FROM_ASCII QT_NO_KEYWORDS APP_ID="${APP_ID}" APP_VERSION="${PROJECT_VERSION}")
add_compile_options(-Wall -Wextra)

file(GLOB QML_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
qt_add_executable(waldrich-shot src/main.cpp)
set_source_files_properties(qml/Theme.qml qml/Tools.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(waldrich-shot
    URI WaldrichShot
    SOURCES src/shape.h src/shape.cpp src/board.h src/board.cpp src/views.h src/views.cpp src/desktop.h src/desktop.cpp src/frame.h src/frame.cpp src/session.h src/session.cpp
        src/config.h src/config.cpp src/grab.h src/grab.cpp src/portal.h src/portal.cpp
    QML_FILES ${QML_FILES}
)
target_include_directories(waldrich-shot PRIVATE src)
target_link_libraries(waldrich-shot PRIVATE Qt6::Quick Qt6::DBus KF6::ConfigCore KF6::WindowSystem)
qt_add_resources(waldrich-shot "names" PREFIX "/" BASE i18n FILES i18n/names.txt)
qt_add_resources(waldrich-shot "icon" PREFIX "/" BASE data FILES data/icon.svg)
qt_add_translations(waldrich-shot TS_FILES i18n/waldrich-shot_pt.ts i18n/waldrich-shot_es.ts RESOURCE_PREFIX /i18n)

# The name of the app in the language of whoever opens the menu.
file(STRINGS i18n/names.txt lines ENCODING UTF-8)
list(TRANSFORM lines REPLACE "^([^=]+)=(.*)$" "Name[\\1]=\\2")
list(JOIN lines "\n" NAMES)
configure_file(data/waldrich-shot.desktop.in ${APP_ID}.desktop @ONLY)
install(TARGETS waldrich-shot)
install(FILES ${CMAKE_BINARY_DIR}/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/icon.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME ${APP_ID}.svg)

enable_testing()
qt_add_executable(tst_board tests/tst_board.cpp src/shape.h src/shape.cpp src/board.h src/board.cpp)
target_include_directories(tst_board PRIVATE src)
target_link_libraries(tst_board PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME board COMMAND tst_board)
set_tests_properties(board PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
qt_add_executable(tst_look tests/tst_look.cpp src/desktop.h src/desktop.cpp)
target_include_directories(tst_look PRIVATE src)
target_link_libraries(tst_look PRIVATE Qt6::Gui Qt6::Qml Qt6::Test KF6::ConfigCore)
add_test(NAME look COMMAND dbus-run-session -- $<TARGET_FILE:tst_look>) # on a bus of its own, away from the desktop
