qt_add_executable(VeritySmokeTest
    smoke.cpp
    ${CMAKE_SOURCE_DIR}/mainwindow.cpp
    ${CMAKE_SOURCE_DIR}/mainwindow_pages.cpp
    ${CMAKE_SOURCE_DIR}/mainwindow_dialogs.cpp
    ${CMAKE_SOURCE_DIR}/databasemanager.cpp
    ${CMAKE_SOURCE_DIR}/addeventdialog.cpp
    ${CMAKE_SOURCE_DIR}/formdialog.cpp
    ${CMAKE_SOURCE_DIR}/spectacledetaildialog.cpp
    ${CMAKE_SOURCE_DIR}/logindialog.cpp
    ${CMAKE_SOURCE_DIR}/mainwindow.h
    ${CMAKE_SOURCE_DIR}/databasemanager.h
    ${CMAKE_SOURCE_DIR}/uihelpers.h
    ${CMAKE_SOURCE_DIR}/dialogstyle.h
    ${CMAKE_SOURCE_DIR}/domain.h
)
target_include_directories(VeritySmokeTest PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(VeritySmokeTest PRIVATE Qt6::Widgets Qt6::Sql)
add_test(NAME verity_smoke COMMAND VeritySmokeTest)
