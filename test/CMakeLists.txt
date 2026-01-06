# Create reflection test executable
add_executable(reflect_tests
    reflection_test.cpp
)

# Link against the reflection library and GTest
target_link_libraries(reflect_tests
    PRIVATE
        cpp_reflect
        GTest::gtest
        GTest::gtest_main
)

# Create serialization test executable
add_executable(serialization_tests
    serialization_test.cpp
)

# Link against the reflection library and GTest
target_link_libraries(serialization_tests
    PRIVATE
        cpp_reflect
        GTest::gtest
        GTest::gtest_main
)

# Enable CMake's test runner to discover Google Test tests
include(GoogleTest)
gtest_discover_tests(reflect_tests)
gtest_discover_tests(serialization_tests)
