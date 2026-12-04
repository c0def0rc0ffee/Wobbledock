# <summary>
# Top level build for Wobbledock. The version comes from the VERSION file, which
# is the single source of truth; nothing else may state it.
# </summary>
# <remarks>
# Never configure inside the project folder: the folder is synced between
# machines and a build tree embeds absolute paths. The dev scripts build under
# the user's cache directory. An in source configure is refused below.
# </remarks>
cmake_minimum_required(VERSION 3.21)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" WOBBLEDOCK_VERSION LIMIT_COUNT 1)
string(STRIP "${WOBBLEDOCK_VERSION}" WOBBLEDOCK_VERSION)

# The release build stamps the version it is about to become, because the
# VERSION file is only moved on once the whole build has succeeded. Nothing
# else may set this.
set(WOBBLEDOCK_VERSION_OVERRIDE "" CACHE STRING "Version to stamp in place of the VERSION file. Set by the release build only.")
if(WOBBLEDOCK_VERSION_OVERRIDE)
    set(WOBBLEDOCK_VERSION "${WOBBLEDOCK_VERSION_OVERRIDE}")
endif()

# C is needed as well as C++: the Wayland protocol glue for the screen order is
# generated as a C file, and without the C language enabled it is silently
# left out and the link fails.
project(Wobbledock VERSION ${WOBBLEDOCK_VERSION} LANGUAGES C CXX)

if(CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR OR CMAKE_BINARY_DIR MATCHES "^${CMAKE_SOURCE_DIR}/")
    message(FATAL_ERROR "Build outside the project folder. Use the scripts in dev/.")
endif()

# Keep the source and build folders out of the compiled program. Without
# this, file names in assertions and debug records carry the builder's home
# path into the binary, and the binary ships.
add_compile_options(
    "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
    "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
# Qt 6.4 is the floor since 3.5.0, so that the X11 build uses Linux Mint 22's
# own packages (PLAN.md section 25). Anything newer that the code uses is
# guarded by version, never taken away from the Plasma build.
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    # Unchanged from 3.4.0 for the Plasma build: the same Qt policies.
    qt_standard_project_setup(REQUIRES 6.8)
elseif(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    qt_standard_project_setup(REQUIRES 6.5)
else()
    qt_standard_project_setup()
endif()

enable_testing()
add_subdirectory(src)
add_subdirectory(tests)

# The phase 0 proof (PLAN.md section 6). Off by default: it is evidence, not
# part of the product, and is never packaged.
option(WOBBLEDOCK_BUILD_PHASE0 "Build the phase 0 proof program" OFF)
if(WOBBLEDOCK_BUILD_PHASE0)
    add_subdirectory(dev/phase0)
endif()
