cmake_minimum_required(VERSION 3.14)
project(hsm VERSION 1.0.0 LANGUAGES CXX)

# --- Core: header-only interface library ---
add_library(hsm INTERFACE)
target_include_directories(hsm INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(hsm INTERFACE cxx_std_14)

# --- Options ---
option(HSM_BUILD_EXAMPLES "Build examples" ON)
option(HSM_BUILD_TESTS "Build tests" ON)

if(HSM_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(HSM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# --- Install ---
include(CMakePackageConfigHelpers)
install(TARGETS hsm EXPORT hsmTargets)
install(DIRECTORY include/hsm DESTINATION include)
install(EXPORT hsmTargets
    FILE hsmConfig.cmake
    NAMESPACE hsm::
    DESTINATION lib/cmake/hsm)
