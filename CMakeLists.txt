cmake_minimum_required(VERSION 3.16)
project(asymptotic_framework)

set(CMAKE_CXX_STANDARD 20)

# Gurobi: use GUROBI_HOME if set (in the environment or with -DGUROBI_HOME=...),
# otherwise look in the default install locations. IDEs such as CLion do not
# read the shell profile, so the fallback search matters there.
if (NOT GUROBI_HOME AND DEFINED ENV{GUROBI_HOME})
    set(GUROBI_HOME $ENV{GUROBI_HOME})
endif ()
if (NOT GUROBI_HOME)
    file(GLOB _gurobi_candidates
            /Library/gurobi*/macos_universal2
            /opt/gurobi*/linux64
            /opt/gurobi*/armlinux64)
    if (_gurobi_candidates)
        list(SORT _gurobi_candidates COMPARE NATURAL ORDER DESCENDING)  # newest first
        list(GET _gurobi_candidates 0 GUROBI_HOME)
    endif ()
endif ()
if (NOT GUROBI_HOME OR NOT EXISTS ${GUROBI_HOME}/include/gurobi_c++.h)
    message(FATAL_ERROR
            "Gurobi not found. Install the Gurobi Optimizer (the conda/pip package "
            "has no C++ headers) or set GUROBI_HOME, e.g. "
            "/Library/gurobi1302/macos_universal2.")
endif ()
set(GUROBI_HOME ${GUROBI_HOME} CACHE PATH "Gurobi installation directory")
message(STATUS "Using Gurobi from ${GUROBI_HOME}")

add_executable(asymptotic_framework
        main.cpp
        graph.cpp
        tsp_p.cpp
        gap_hat.cpp)

# Pick up whichever version of the C library is installed (libgurobi130, 140, ...).
file(GLOB GUROBI_C_LIBRARY ${GUROBI_HOME}/lib/libgurobi[0-9][0-9]*${CMAKE_SHARED_LIBRARY_SUFFIX})
if (NOT GUROBI_C_LIBRARY)
    message(FATAL_ERROR "No libgurobiXXX${CMAKE_SHARED_LIBRARY_SUFFIX} in ${GUROBI_HOME}/lib.")
endif ()
list(FILTER GUROBI_C_LIBRARY EXCLUDE REGEX "_light")  # size-limited variant
list(GET GUROBI_C_LIBRARY 0 GUROBI_C_LIBRARY)

target_include_directories(asymptotic_framework PRIVATE ${GUROBI_HOME}/include)

# The C++ interface (static) must come before the C library (shared).
target_link_libraries(asymptotic_framework PRIVATE
        ${GUROBI_HOME}/lib/libgurobi_c++.a
        ${GUROBI_C_LIBRARY})
