cmake_minimum_required(VERSION 3.16)

project(FuelTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# CMake 3.x и 4.x используют разные имена переменных для подсказок путей.
if(DEFINED SQLITE3_INCLUDE_DIR)
    set(SQLite3_INCLUDE_DIR "${SQLITE3_INCLUDE_DIR}" CACHE PATH "SQLite3 include dir" FORCE)
endif()
if(DEFINED SQLITE3_LIBRARY)
    set(SQLite3_LIBRARY "${SQLITE3_LIBRARY}" CACHE FILEPATH "SQLite3 library" FORCE)
endif()

# MinGW из поставки Qt хранит sqlite3.h и libsqlite3.a в <mingw_root>/opt,
# который не входит в стандартные пути поиска CMake. Определяем этот каталог
# по расположению компилятора, чтобы Qt Creator настраивал проект без ручных флагов.
get_filename_component(_compiler_root "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(_compiler_root "${_compiler_root}" DIRECTORY)

if(NOT DEFINED SQLite3_INCLUDE_DIR OR SQLite3_INCLUDE_DIR MATCHES "NOTFOUND")
    find_path(_sqlite_qt_include NAMES sqlite3.h
        HINTS "${_compiler_root}/opt/include"
        NO_DEFAULT_PATH
    )
    if(_sqlite_qt_include)
        set(SQLite3_INCLUDE_DIR "${_sqlite_qt_include}" CACHE PATH "SQLite3 include dir" FORCE)
    endif()
endif()

if(NOT DEFINED SQLite3_LIBRARY OR SQLite3_LIBRARY MATCHES "NOTFOUND")
    find_library(_sqlite_qt_library NAMES sqlite3
        HINTS "${_compiler_root}/opt/lib"
        NO_DEFAULT_PATH
    )
    if(_sqlite_qt_library)
        set(SQLite3_LIBRARY "${_sqlite_qt_library}" CACHE FILEPATH "SQLite3 library" FORCE)
    endif()
endif()

find_package(SQLite3 REQUIRED)

if(NOT TARGET SQLite3::SQLite3) # CMake < 4.3
    add_library(SQLite3::SQLite3 ALIAS SQLite::SQLite3)
endif()

# Общая библиотека позволяет подключить один и тот же код к приложению и тестам.
add_library(FuelTracker_core STATIC
    src/Database.cpp
    src/FuelPurchase.cpp
    src/FuelRepository.cpp
    src/Input.cpp
    src/Menu.cpp
    src/UserRepository.cpp
)

target_include_directories(FuelTracker_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(FuelTracker_core
    PUBLIC SQLite3::SQLite3
)

add_executable(FuelTracker
    src/main.cpp
)

target_link_libraries(FuelTracker
    PRIVATE FuelTracker_core
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
