cmake_minimum_required(VERSION 3.20)

project(MarketReplay VERSION 0.1.0 LANGUAGES CXX)

add_library(marketreplay_core STATIC
        src/version.cpp
        src/order_book.cpp
        src/order_event.cpp
        src/order_event_csv.cpp
)

target_include_directories(marketreplay_core PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_features(marketreplay_core PUBLIC cxx_std_20)

set_target_properties(marketreplay_core PROPERTIES
        CXX_EXTENSIONS OFF
)

add_executable(marketreplay
        src/main.cpp
)

target_link_libraries(marketreplay PRIVATE
        marketreplay_core
)

set_target_properties(marketreplay PROPERTIES
        CXX_EXTENSIONS OFF
)

add_executable(marketreplay_benchmark benchmarks/replay_benchmark.cpp)
target_link_libraries(marketreplay_benchmark PRIVATE marketreplay_core)
set_target_properties(marketreplay_benchmark PROPERTIES CXX_EXTENSIONS OFF)

add_custom_target(run_benchmark
        COMMAND $<TARGET_FILE:marketreplay_benchmark>
        DEPENDS marketreplay_benchmark
        USES_TERMINAL
        VERBATIM
)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.17.0
            GIT_SHALLOW TRUE
    )

    if(MSVC)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    endif()

    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    add_executable(marketreplay_tests
            tests/version_test.cpp
            tests/order_test.cpp
            tests/order_book_test.cpp
            tests/order_book_depth_test.cpp
            tests/order_event_test.cpp
            tests/order_event_csv_test.cpp
    )
    target_link_libraries(marketreplay_tests PRIVATE
            marketreplay_core
            GTest::gtest_main
    )

    set_target_properties(marketreplay_tests PROPERTIES
            CXX_EXTENSIONS OFF
    )

    target_compile_definitions(marketreplay_tests PRIVATE
        MARKETREPLAY_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )

    include(GoogleTest)
    gtest_discover_tests(marketreplay_tests)

    add_test(NAME marketreplay_benchmark_correctness COMMAND marketreplay_benchmark)

    add_test(
            NAME marketreplay_cli_smoke
            COMMAND marketreplay
    )

    set_tests_properties(marketreplay_cli_smoke PROPERTIES
            PASS_REGULAR_EXPRESSION "MarketReplay 0\\.1\\.0 ready"
    )
    foreach(case IN ITEMS
            sample invalid_args missing_argument extra_argument missing_file malformed
            header_only empty_file buy_only removed_all
            depth depth_one_sided depth_empty missing_depth unknown_option
            invalid_depth_0 invalid_depth_-1 invalid_depth_+2 invalid_depth_1.5
            invalid_depth_2x invalid_depth_18446744073709551616)
        add_test(NAME marketreplay_cli_${case}
            COMMAND "${CMAKE_COMMAND}"
                "-DPROGRAM=$<TARGET_FILE:marketreplay>"
                "-DCASE=${case}"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/order_events.csv"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cli-tests/${case}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    endforeach()
endif()
