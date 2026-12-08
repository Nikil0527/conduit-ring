include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2)
FetchContent_Declare(
  rapidcheck
  GIT_REPOSITORY https://github.com/emil-e/rapidcheck.git
  GIT_TAG 2c3c4365aca21ef4e612768fdc95b1ce8b39a651
  SYSTEM)
FetchContent_MakeAvailable(googletest rapidcheck)

find_package(Threads REQUIRED)
include(GoogleTest)

set(conduit_warnings -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)

add_executable(conduit_tests test_mutex_queue.cpp test_spsc.cpp test_history.cpp)
target_link_libraries(conduit_tests PRIVATE conduit::conduit GTest::gtest_main)
target_compile_options(conduit_tests PRIVATE ${conduit_warnings})
gtest_discover_tests(conduit_tests)

add_executable(stress_spsc stress_spsc.cpp)
target_link_libraries(stress_spsc PRIVATE conduit::conduit GTest::gtest_main Threads::Threads)
target_compile_options(stress_spsc PRIVATE ${conduit_warnings})
gtest_discover_tests(stress_spsc)

add_executable(property_spsc property_spsc.cpp)
target_link_libraries(property_spsc PRIVATE conduit::conduit rapidcheck GTest::gtest_main)
target_compile_options(property_spsc PRIVATE ${conduit_warnings})
gtest_discover_tests(property_spsc PROPERTIES ENVIRONMENT "RC_PARAMS=max_success=10000")
