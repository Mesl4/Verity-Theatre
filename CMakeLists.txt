cmake_minimum_required(VERSION 3.16)
project(Verity LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
option(VERITY_BUILD_TESTS "Build smoke tests" OFF)
if(VERITY_BUILD_TESTS)
    enable_testing()
endif()
qt_standard_project_setup()   # включает AUTOMOC / AUTORCC / AUTOUIC

qt_add_executable(Verity
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.h
    mainwindow.cpp
    mainwindow_pages.cpp
    mainwindow_dialogs.cpp
    uihelpers.h
    addeventdialog.h
    addeventdialog.cpp
    formdialog.h
    formdialog.cpp
    spectacledetaildialog.h
    spectacledetaildialog.cpp
    dialogstyle.h
    domain.h
    logindialog.h
    logindialog.cpp
    usersession.h
    databasemanager.h
    databasemanager.cpp
)

qt_add_resources(Verity "resources"
    PREFIX "/icons"
    FILES
        icons/chevron-down.svg
        icons/chevron-up.svg
)

target_link_libraries(Verity PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

if(VERITY_BUILD_TESTS)
    add_subdirectory(tests)
endif()

include(GNUInstallDirs)
install(TARGETS Verity
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
