cmake_minimum_required(VERSION 3.16)
project(asymptotic_framework)

set(CMAKE_CXX_STANDARD 20)

# Gurobi is found through the GUROBI_HOME environment variable
# (e.g. /opt/gurobi1302/linux64).
if (NOT DEFINED ENV{GUROBI_HOME})
    message(FATAL_ERROR "Please set the GUROBI_HOME environment variable.")
endif ()
set(GUROBI_HOME $ENV{GUROBI_HOME})

add_executable(asymptotic_framework
        main.cpp
        graph.cpp
        tsp_p.cpp
        gap_hat.cpp)

target_include_directories(asymptotic_framework PRIVATE ${GUROBI_HOME}/include)

# The C++ interface (static) must come before the C library (shared).
target_link_libraries(asymptotic_framework PRIVATE
        ${GUROBI_HOME}/lib/libgurobi_c++.a
        ${GUROBI_HOME}/lib/libgurobi130${CMAKE_SHARED_LIBRARY_SUFFIX})  # .so on Linux, .dylib on macOS
