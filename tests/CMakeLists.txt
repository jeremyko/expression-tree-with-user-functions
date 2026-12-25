# use installed googletest if exists, otherwise download it
FIND_PACKAGE (GTest CONFIG QUIET)

IF (NOT TARGET GTest::gtest)
    INCLUDE (FetchContent)
    SET (gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    SET (INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare (googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.17.0
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable (googletest)
ENDIF ()

ADD_EXECUTABLE (test_cases main.cpp testCases.cpp regression_test.cpp expression_cases_test.cpp register_function_test.cpp
                ../expression_tree.cpp ../token_parser.cpp ../user_functions.cpp)

# recent googletest requires c++17
SET_TARGET_PROPERTIES (test_cases PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
TARGET_INCLUDE_DIRECTORIES (test_cases PRIVATE ${PROJECT_SOURCE_DIR})
TARGET_LINK_LIBRARIES (test_cases PRIVATE GTest::gtest)

ADD_TEST (NAME test_cases COMMAND test_cases)
