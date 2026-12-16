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

    find_path(PostgreSQL_INCLUDE_DIR
        NAMES libpq-fe.h
        HINTS "C:/Program Files/PostgreSQL/19/include"
        PATH_SUFFIXES include
    )
    set(PostgreSQL_LIBPQ "C:/Program Files/PostgreSQL/19/bin/libpq.dll")
    if(NOT PostgreSQL_INCLUDE_DIR OR NOT EXISTS "${PostgreSQL_LIBPQ}")
        message(FATAL_ERROR "PostgreSQL libpq SDK not found")
    endif()

    add_library(phonebook_qt_support STATIC
        src/core/AppConfig.cpp
        src/storage/PostgresStorage.cpp
    )
    target_include_directories(phonebook_qt_support PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${PostgreSQL_INCLUDE_DIR}
    )
    target_compile_definitions(phonebook_qt_support PUBLIC
        PHONEBOOK_DEFAULT_STORAGE="${DEFAULT_STORAGE}"
    )
    target_link_libraries(phonebook_qt_support PUBLIC phonebook_core)
    target_link_libraries(phonebook_qt_support PUBLIC ${PostgreSQL_LIBPQ})

    add_executable(phonebook_qt
        src/qt/main.cpp
        include/phonebook/qt/ContactTableModel.h
        src/qt/ContactTableModel.cpp
        include/phonebook/qt/MainWindow.h
        src/qt/MainWindow.cpp
        include/phonebook/qt/ContactDialog.h
        src/qt/ContactDialog.cpp
    )
    target_link_libraries(phonebook_qt PRIVATE
        phonebook_core
        phonebook_qt_support
        Qt5::Widgets
    )
    add_custom_command(TARGET phonebook_qt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${PostgreSQL_LIBPQ}"
            "$<TARGET_FILE_DIR:phonebook_qt>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "C:/Qt/Qt5.14.2/5.14.2/mingw73_64/bin/Qt5Core.dll"
            "C:/Qt/Qt5.14.2/5.14.2/mingw73_64/bin/Qt5Gui.dll"
            "C:/Qt/Qt5.14.2/5.14.2/mingw73_64/bin/Qt5Widgets.dll"
            "$<TARGET_FILE_DIR:phonebook_qt>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "C:/Qt/Qt5.14.2/Tools/mingw730_64/bin/libgcc_s_seh-1.dll"
            "C:/Qt/Qt5.14.2/Tools/mingw730_64/bin/libstdc++-6.dll"
            "C:/Qt/Qt5.14.2/Tools/mingw730_64/bin/libwinpthread-1.dll"
            "$<TARGET_FILE_DIR:phonebook_qt>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "C:/Qt/Qt5.14.2/5.14.2/mingw73_64/plugins/platforms"
            "$<TARGET_FILE_DIR:phonebook_qt>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "C:/Program Files/PostgreSQL/19/bin"
            "$<TARGET_FILE_DIR:phonebook_qt>"
    )
endif()

enable_testing()
add_executable(phonebook_tests tests/phonebook_tests.cpp)
target_link_libraries(phonebook_tests PRIVATE phonebook_core)
add_test(NAME phonebook_core_tests COMMAND phonebook_tests)
