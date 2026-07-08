cmake_minimum_required(VERSION 3.20)
project(EduPlatform VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# MSVC 需要额外标志才能正确编译 Qt 6
if(MSVC)
    add_compile_options(/Zc:__cplusplus /permissive- /utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Multimedia MultimediaWidgets)

set(HEADERS
    include/networkmanager.h
    include/mainwindow.h
    include/sidebarwidget.h
    include/loginwidget.h
    include/registerwidget.h
    include/profilewidget.h
    include/teacherwidget.h
    include/studentwidget.h
    include/videoplayerwidget.h
    include/discussionwidget.h
)

set(SOURCES
    src/main.cpp
    src/networkmanager.cpp
    src/mainwindow.cpp
    src/sidebarwidget.cpp
    src/loginwidget.cpp
    src/registerwidget.cpp
    src/profilewidget.cpp
    src/teacherwidget.cpp
    src/studentwidget.cpp
    src/videoplayerwidget.cpp
    src/discussionwidget.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)
