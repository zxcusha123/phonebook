cmake_minimum_required(VERSION 3.16)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_CLI "Build CLI application (Task 1)" ON)
option(BUILD_QT "Build Qt GUI application (Task 2)" OFF)
set(DEFAULT_STORAGE "file" CACHE STRING "Default storage backend (file | postgres)")

add_library(phonebook_core STATIC
    src/core/PhoneNumber.cpp
    src/core/Contact.cpp
    src/core/ContactValidator.cpp
    src/core/ContactSearch.cpp
    src/core/ContactSort.cpp
    src/storage/FileStorage.cpp
)

target_include_directories(phonebook_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(BUILD_CLI)
    add_executable(phonebook_cli
        src/cli/main.cpp
    )
    target_link_libraries(phonebook_cli PRIVATE phonebook_core)
endif()

if(BUILD_QT)
    find_package(Qt5 5.14.2 REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)

    add_library(phonebook_qt_support STATIC
        src/core/AppConfig.cpp
        src/storage/PostgresStorage.cpp
    )
    target_include_directories(phonebook_qt_support PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_definitions(phonebook_qt_support PUBLIC
        PHONEBOOK_DEFAULT_STORAGE="${DEFAULT_STORAGE}"
    )
    target_link_libraries(phonebook_qt_support PUBLIC phonebook_core)

    add_executable(phonebook_qt
        src/qt/main.cpp
        src/qt/ContactTableModel.h
        src/qt/ContactTableModel.cpp
        src/qt/MainWindow.h
        src/qt/MainWindow.cpp
        src/qt/ContactDialog.h
        src/qt/ContactDialog.cpp
    )
    target_link_libraries(phonebook_qt PRIVATE
        phonebook_core
        phonebook_qt_support
        Qt5::Widgets
    )
endif()
