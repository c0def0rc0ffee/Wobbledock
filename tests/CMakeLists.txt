# <summary>
# Unit tests. Each one is a Qt Test program registered with ctest, which is
# the gate for every build.
# </summary>
# <remarks>
# Tests link the two libraries only, never the application, so they run with
# no display and no compositor. Each test that writes files does so in its
# own temporary folder.
# </remarks>
find_package(Qt6 REQUIRED COMPONENTS Test)

# <summary>Declares one test program and registers it with ctest.</summary>
# <param name="name">Target name; the source file is the same name with .cpp.</param>
# <param name="ARGN">Libraries to link besides Qt Test.</param>
function(wobbledock_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

wobbledock_add_test(tst_zoomcurve wobbledockcore)
wobbledock_add_test(tst_zoomcurve_settled wobbledockcore)
wobbledock_add_test(tst_autohide wobbledockcore)
wobbledock_add_test(tst_swing wobbledockcore)
wobbledock_add_test(tst_launcherlist wobbledocksettings)
wobbledock_add_test(tst_launcherdrop wobbledocksettings)
wobbledock_add_test(tst_applist wobbledocksettings)
wobbledock_add_test(tst_docksettings wobbledocksettings)
wobbledock_add_test(tst_docksettings_watch wobbledocksettings)
wobbledock_add_test(tst_docksettings_placement wobbledocksettings)
wobbledock_add_test(tst_docksettings_swing wobbledocksettings)
wobbledock_add_test(tst_docksettings_effects wobbledocksettings)
wobbledock_add_test(tst_docksettings_appearance wobbledocksettings)
wobbledock_add_test(tst_desktopmotion wobbledocksettings)

# The swing's QML element is part of the program, not of a library, so its
# source is compiled into this one test directly. It needs Qt Qml only for
# the registration macro in its header; no engine is started.
find_package(Qt6 REQUIRED COMPONENTS Qml)
qt_add_executable(tst_swingcontroller tst_swingcontroller.cpp ../src/SwingController.cpp ../src/SwingController.h)
target_link_libraries(tst_swingcontroller PRIVATE wobbledockcore Qt6::Qml Qt6::Test)
add_test(NAME tst_swingcontroller COMMAND tst_swingcontroller)

# The pinned filter is part of the program as well and is built the same way.
qt_add_executable(tst_pinnedfilter tst_pinnedfilter.cpp ../src/PinnedFilter.cpp ../src/PinnedFilter.h)
target_include_directories(tst_pinnedfilter PRIVATE ../src)
target_link_libraries(tst_pinnedfilter PRIVATE Qt6::Gui Qt6::Qml Qt6::Test)
add_test(NAME tst_pinnedfilter COMMAND tst_pinnedfilter)

# The menu's list model is part of the program too. It leans on the launcher
# drop bridge for the session's application folders, so that is built in.
qt_add_executable(tst_applistmodel tst_applistmodel.cpp ../src/AppListModel.cpp ../src/AppListModel.h
    ../src/LauncherDrop.cpp ../src/LauncherDrop.h)
target_include_directories(tst_applistmodel PRIVATE ../src)
target_link_libraries(tst_applistmodel PRIVATE wobbledocksettings Qt6::Qml Qt6::Test)
add_test(NAME tst_applistmodel COMMAND tst_applistmodel)
