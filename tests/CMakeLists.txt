enable_testing()

add_executable(dummy_test main_tests.cpp)

add_test(NAME DummyTest COMMAND dummy_test)
