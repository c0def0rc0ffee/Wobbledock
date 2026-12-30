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
    # The tests are written against Plasma's defaults, whatever desktop the
    # build runs on (LauncherList::defaults, PLAN.md section 25.11 item 4).
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "XDG_CURRENT_DESKTOP=KDE")
endfunction()

wobbledock_add_test(tst_zoomcurve wobbledockcore)
wobbledock_add_test(tst_zoomcurve_settled wobbledockcore)
wobbledock_add_test(tst_edgeposition wobbledockcore)
wobbledock_add_test(tst_dockslots wobbledockcore)
wobbledock_add_test(tst_spec_docklets_slots wobbledockcore)
wobbledock_add_test(tst_clockhands wobbledockcore)
wobbledock_add_test(tst_edgeframe wobbledockcore)
wobbledock_add_test(tst_autohide wobbledockcore)
wobbledock_add_test(tst_swing wobbledockcore)
wobbledock_add_test(tst_launcherlist wobbledocksettings)
wobbledock_add_test(tst_launcherdrop wobbledocksettings)
wobbledock_add_test(tst_applist wobbledocksettings)
wobbledock_add_test(tst_applistsearch wobbledocksettings)
wobbledock_add_test(tst_docklist wobbledocksettings)
wobbledock_add_test(tst_docklist_edges wobbledocksettings)
wobbledock_add_test(tst_docklist_stacks wobbledocksettings)
wobbledock_add_test(tst_dockstore wobbledocksettings)
wobbledock_add_test(tst_dockstore_stacks wobbledocksettings)
wobbledock_add_test(tst_docksettings wobbledocksettings)
wobbledock_add_test(tst_docksettings_watch wobbledocksettings)
wobbledock_add_test(tst_docksettings_placement wobbledocksettings)
wobbledock_add_test(tst_docksettings_position wobbledocksettings)
wobbledock_add_test(tst_docksettings_edgegap wobbledocksettings)
wobbledock_add_test(tst_docksettings_clock wobbledocksettings)
wobbledock_add_test(tst_docksettings_edges wobbledocksettings)
wobbledock_add_test(tst_docksettings_swing wobbledocksettings)
wobbledock_add_test(tst_docksettings_effects wobbledocksettings)
wobbledock_add_test(tst_docksettings_appearance wobbledocksettings)
wobbledock_add_test(tst_docksettings_docklets wobbledocksettings)
wobbledock_add_test(tst_trayrules wobbledocksettings)
wobbledock_add_test(tst_statusrules wobbledocksettings)
wobbledock_add_test(tst_spec_statusrules wobbledocksettings)
wobbledock_add_test(tst_panelrules wobbledocksettings)
wobbledock_add_test(tst_spec_panelrules wobbledocksettings)
wobbledock_add_test(tst_spec_paneledge wobbledocksettings)
wobbledock_add_test(tst_spec_updaterules wobbledocksettings)
wobbledock_add_test(tst_updaterules wobbledocksettings)
wobbledock_add_test(tst_spec_trayrules wobbledocksettings)
wobbledock_add_test(tst_spec_docklets_settings wobbledocksettings)
wobbledock_add_test(tst_spec_wideclock wobbledocksettings wobbledockcore)
wobbledock_add_test(tst_spec_extrawideclock wobbledocksettings wobbledockcore)
wobbledock_add_test(tst_spec_behindmode wobbledocksettings)
wobbledock_add_test(tst_desktopmotion wobbledocksettings)
# PLAN.md section 25: the X11 rules, written from the specification alone.
wobbledock_add_test(tst_spec_windowmatch wobbledocksettings)
wobbledock_add_test(tst_spec_desktoprules wobbledocksettings)
wobbledock_add_test(tst_spec_buildkind wobbledocksettings)
wobbledock_add_test(tst_spec_itemimages wobbledocksettings)
# What Cinnamon needs of its own, written from the specification alone.
wobbledock_add_test(tst_spec_iconnames wobbledocksettings)
wobbledock_add_test(tst_spec_noticefeed wobbledocksettings)
wobbledock_add_test(tst_spec_cinnamonpanelrules wobbledocksettings)
wobbledock_add_test(tst_spec_cinnamon wobbledocksettings)
wobbledock_add_test(tst_spec_startmenu_settings wobbledocksettings)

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

# The power requests are part of the program as well. The test sets the
# switch that forbids sending before anything else, and ctest sets it too, so
# no request can leave a test run whatever a test does.
find_package(Qt6 REQUIRED COMPONENTS DBus)
qt_add_executable(tst_sessionactions tst_sessionactions.cpp ../src/SessionActions.cpp ../src/SessionActions.h)
target_include_directories(tst_sessionactions PRIVATE ../src)
target_link_libraries(tst_sessionactions PRIVATE Qt6::DBus Qt6::Qml Qt6::Test)
add_test(NAME tst_sessionactions COMMAND tst_sessionactions)
set_tests_properties(tst_sessionactions PROPERTIES ENVIRONMENT "WOBBLEDOCK_NO_POWER=1")

# The icon item is part of the program too. It needs Qt Quick for its base
# class, but no window is opened and no engine started, so it runs offscreen.
find_package(Qt6 REQUIRED COMPONENTS Quick)
qt_add_executable(tst_iconitem tst_iconitem.cpp ../src/IconItem.cpp ../src/IconItem.h)
target_include_directories(tst_iconitem PRIVATE ../src)
target_link_libraries(tst_iconitem PRIVATE wobbledocksettings Qt6::Quick Qt6::Qml Qt6::Test)
add_test(NAME tst_iconitem COMMAND tst_iconitem)
set_tests_properties(tst_iconitem PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
