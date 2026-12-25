cmake_minimum_required (VERSION 3.14) 

project (expression-tree)

SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
SET(CMAKE_CXX_STANDARD 11) 
#SET(CMAKE_BUILD_TYPE Debug)
SET(CMAKE_BUILD_TYPE Release)

ADD_DEFINITIONS(-Wall)

ADD_EXECUTABLE (test_perf  test_perf.cpp expression_tree.cpp expression_tree.h expression_tree_common.h token_parser.cpp token_parser.h user_functions.cpp)

ENABLE_TESTING()
ADD_SUBDIRECTORY (tests)



