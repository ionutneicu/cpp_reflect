# Create a header-only library for the reflection framework
add_library(cpp_reflect INTERFACE)

# Specify include directories
target_include_directories(cpp_reflect INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Require C++20
target_compile_features(cpp_reflect INTERFACE cxx_std_20)

# Optional: Build example usage demo
add_executable(example_usage example_usage.cpp)
target_link_libraries(example_usage PRIVATE cpp_reflect)
