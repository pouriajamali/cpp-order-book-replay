cmake_minimum_required(VERSION 3.20)
project(order_book_replay VERSION 0.3.0 LANGUAGES CXX)

add_executable(order-book-replay src/main.cpp)
target_compile_features(order-book-replay PRIVATE cxx_std_20)
set_target_properties(order-book-replay PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(order-book-replay PRIVATE /W4)
else()
    target_compile_options(order-book-replay PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(scenario IN ITEMS duplicate gap recovery conflict sequence-limit malformed)
        add_test(NAME ${scenario} COMMAND "${CMAKE_COMMAND}"
            "-DPROGRAM=$<TARGET_FILE:order-book-replay>"
            "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${scenario}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-replay.cmake")
    endforeach()
    foreach(scenario IN ITEMS routes-isolated routes-shared)
        add_test(NAME ${scenario} COMMAND "${CMAKE_COMMAND}"
            "-DPROGRAM=$<TARGET_FILE:order-book-replay>"
            "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${scenario}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-routes.cmake")
    endforeach()
    foreach(scenario IN ITEMS routes-cross-update routes-cross-snapshot routes-malformed)
        add_test(NAME ${scenario} COMMAND "${CMAKE_COMMAND}"
            "-DPROGRAM=$<TARGET_FILE:order-book-replay>"
            "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${scenario}"
            "-DMODE=--route-quotes"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-routes.cmake")
    endforeach()
endif()
