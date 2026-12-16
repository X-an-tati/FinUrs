cmake_minimum_required(VERSION 3.21)

project(FinUrs VERSION 3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Sql
    Widgets
)

add_executable(FinUrs
    main.cpp

    include/Database.h
    include/Transaction.h
    include/MainWindow.h
    include/FinanceChart.h

    src/Database.cpp
    src/Transaction.cpp
    src/MainWindow.cpp
    src/FinanceChart.cpp
)

target_include_directories(FinUrs PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(FinUrs PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Sql
    Qt6::Widgets
)

if(MINGW)
    target_link_options(FinUrs PRIVATE -mwindows)
endif()

if(MSVC)
    target_compile_options(FinUrs PRIVATE /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(FinUrsTests tests/database_tests.cpp src/Database.cpp src/Transaction.cpp)
    target_include_directories(FinUrsTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(FinUrsTests PRIVATE Qt6::Core Qt6::Sql)
    if(MSVC)
        target_compile_options(FinUrsTests PRIVATE /utf-8)
    endif()
    add_test(NAME FinUrsDatabase COMMAND FinUrsTests)
endif()
