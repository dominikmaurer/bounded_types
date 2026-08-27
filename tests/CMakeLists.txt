include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)

include(GoogleTest)

add_executable(bounded_types_test
    bounded_integer_test.cpp
)

target_link_libraries(bounded_types_test PRIVATE
    bounded_types::bounded_types
    GTest::gtest_main
    Threads::Threads
)

set_target_properties(bounded_types_test PROPERTIES CXX_EXTENSIONS OFF)
gtest_discover_tests(bounded_types_test)
