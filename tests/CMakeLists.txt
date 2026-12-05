include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2)
FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)
include(GoogleTest)

set(conduit_warnings -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)

add_executable(conduit_tests test_mutex_queue.cpp test_spsc_naive.cpp)
target_link_libraries(conduit_tests PRIVATE conduit::conduit GTest::gtest_main)
target_compile_options(conduit_tests PRIVATE ${conduit_warnings})
gtest_discover_tests(conduit_tests)

add_executable(stress_spsc stress_spsc.cpp)
target_link_libraries(stress_spsc PRIVATE conduit::conduit GTest::gtest_main Threads::Threads)
target_compile_options(stress_spsc PRIVATE ${conduit_warnings})
gtest_discover_tests(stress_spsc)
