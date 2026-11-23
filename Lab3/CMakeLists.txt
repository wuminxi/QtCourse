cmake_minimum_required(VERSION 3.16)

project(HospitalSystem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Sql)

qt_add_executable(HospitalSystem WIN32
    main.cpp
    database.cpp
    database.h
    logindialog.cpp
    logindialog.h
    mainwindow.cpp
    mainwindow.h
    patientpage.cpp
    patientpage.h
    patientdelegate.cpp
    patientdelegate.h
    patientdialog.cpp
    patientdialog.h
    recordpage.cpp
    recordpage.h
    capture.cpp
    capture.h
    testrunner.cpp
    testrunner.h
    res.qrc
)

target_link_libraries(HospitalSystem PRIVATE Qt6::Widgets Qt6::Sql)

if(WIN32)
    set_target_properties(HospitalSystem PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
