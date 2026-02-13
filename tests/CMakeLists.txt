include(FetchContent)
set(CATCH2_VERSION v2.13.10)
FetchContent_Declare(
  Catch2
  URL https://ghfast.top/https://github.com/catchorg/Catch2/archive/refs/tags/${CATCH2_VERSION}.zip
  DOWNLOAD_EXTRACT_TIMESTAMP ON)
FetchContent_MakeAvailable(Catch2)

add_executable(hsm_tests
    test_main.cpp
    test_event.cpp
    test_state.cpp
    test_flat_transitions.cpp
    test_hsm_hierarchy.cpp
    test_guards.cpp
    test_internal_transitions.cpp
    test_self_transitions.cpp
    test_default_handler.cpp
    test_edge_cases.cpp)
target_link_libraries(hsm_tests Catch2::Catch2 hsm)
target_compile_options(hsm_tests PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
add_test(NAME hsm_tests COMMAND hsm_tests)
