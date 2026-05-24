cmake_minimum_required(VERSION 3.16)

project(CurrencyTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Charts)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Include directories for header files
include_directories(src)

# Define project source files (removed unused files)
set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/Converter.cpp
    src/Converter.h
    resources.qrc
)

# Create the executable
if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${PROJECT_SOURCES})
else()
    add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
endif()

# Link required Qt6 libraries
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets Qt6::Network Qt6::Charts)

# Copy local files to the build directory for Windows
if(WIN32)
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/rates.json" DESTINATION ${CMAKE_BINARY_DIR})
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/Montserrat-Bold.ttf" DESTINATION ${CMAKE_BINARY_DIR})
endif()