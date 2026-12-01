# <summary>
# The product: two small libraries holding the logic that is unit tested,
# and the wobbledock program built on them.
# </summary>
# <remarks>
# wobbledockcore is the zoom curve, the autohide rules, the swing motion, the
# order of a dock's slots, the arithmetic of the clock's hands and what a
# dock's screen edge means for its drawing, and has no Qt dependency at all.
# wobbledocksettings is the settings file, the launcher list rules, the list
# of applications for the start button's menu, the rules for having several
# docks, and the check for the desktop having animations switched off, and
# needs Qt Core only, as do the system tray's rules and the rules for moving
# Plasma's panel out of the way, which need no desktop, and since 3.4.0 the
# updater's rules (UpdateRules.h).
# Neither needs a display, so the tests stay small and fast.
# The QML is compiled into the binary. The layer shell and task manager QML
# modules are loaded from the system at run time and are not linked, which is
# why CMake warns that those plugins "will not be linked".
# </remarks>
add_library(wobbledockcore STATIC ZoomCurve.cpp ZoomCurve.h AutoHide.cpp AutoHide.h Swing.cpp Swing.h DockSlots.cpp DockSlots.h
    ClockHands.cpp ClockHands.h EdgeFrame.cpp EdgeFrame.h)
target_include_directories(wobbledockcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Settings, the launcher list rules and the desktop animations check. Qt Core
# only, no Qt Quick, so these are unit tested without a display as well.
add_library(wobbledocksettings STATIC DockSettings.cpp DockSettings.h LauncherList.cpp LauncherList.h DesktopMotion.cpp DesktopMotion.h
    AppList.cpp AppList.h DockList.cpp DockList.h DockStore.cpp DockStore.h TrayRules.cpp TrayRules.h PanelRules.cpp PanelRules.h
    UpdateRules.cpp UpdateRules.h)
target_include_directories(wobbledocksettings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(wobbledocksettings PUBLIC Qt6::Core)

qt_add_executable(wobbledock
    main.cpp
    FrameMeter.cpp FrameMeter.h
    ScreenFollower.cpp ScreenFollower.h
    Surfaces.cpp Surfaces.h
    ProgramTray.cpp ProgramTray.h
    PlasmaPanel.cpp PlasmaPanel.h
    Updater.cpp Updater.h
)
# ThemeIconProvider.cpp and .h are still in this folder but no longer built:
# since phase 2 icons are drawn by IconItem, which also takes the icon objects
# the task manager hands over. The files are kept until their owner decides.

# The URI is the name the QML files import and the name main.cpp loads the
# first page from. Change all three together.
qt_add_qml_module(wobbledock
    URI Wobbledock
    VERSION 1.0
    SOURCES
        DockLayout.cpp DockLayout.h
        InputMask.cpp InputMask.h
        IconItem.cpp IconItem.h
        AutoHideController.cpp AutoHideController.h
        ScreenList.cpp ScreenList.h
        SwingController.cpp SwingController.h
        LauncherDrop.cpp LauncherDrop.h
        PinnedFilter.cpp PinnedFilter.h
        AppListModel.cpp AppListModel.h
        SessionActions.cpp SessionActions.h
        DockParts.cpp DockParts.h
        ShowDesktop.cpp ShowDesktop.h
        TrayHost.cpp TrayHost.h
        Notices.cpp Notices.h
    QML_FILES
        qml/Root.qml
        qml/Main.qml
        qml/Dock.qml
        qml/DockIcon.qml
        qml/ClockFace.qml
        qml/ClockPanel.qml
        qml/DigitalFace.qml
        qml/WideFace.qml
        qml/TrayMenu.qml
        qml/NoticePanel.qml
        qml/TaskSource.qml
        qml/DockMenu.qml
        qml/SettingsWindow.qml
        qml/StartMenu.qml
)

target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_VERSION="${WOBBLEDOCK_VERSION}")

# Plasma's screen order (see OutputOrder.h). The protocol description comes
# from the plasma-wayland-protocols package. Without it the program still
# builds and falls back to Qt's primary screen, with a warning at configure
# time here and once at run time, so the difference is never silent.
find_package(PlasmaWaylandProtocols QUIET)
find_package(Qt6 QUIET COMPONENTS WaylandClient)
if(PlasmaWaylandProtocols_FOUND AND Qt6WaylandClient_FOUND)
    qt6_generate_wayland_protocol_client_sources(wobbledock
        FILES "${PLASMA_WAYLAND_PROTOCOLS_DIR}/kde-output-order-v1.xml")
    target_sources(wobbledock PRIVATE OutputOrder.cpp OutputOrder.h)
    target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_HAVE_OUTPUT_ORDER)
    target_link_libraries(wobbledock PRIVATE Qt6::WaylandClient)
    message(STATUS "Wobbledock: following the desktop's screen order")
else()
    message(WARNING "Wobbledock: plasma-wayland-protocols or Qt6 WaylandClient not found. "
                    "The dock will use the first screen Qt reports, not the desktop's first screen.")
endif()
# Linked, not only loaded as a QML module, because ScreenFollower has to tell
# the layer shell library which screen to use.
find_package(LayerShellQt REQUIRED)
# The session bus is used for asking the desktop to show its own restart or
# shut down confirmation screen (see SessionActions.h), and since 3.3.0 for
# the docklets: KWin's show desktop (ShowDesktop.h), the system tray
# (TrayHost.h) and Plasma's notification server (Notices.h).
find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
# The program's own tray icon (ProgramTray.h) is KDE's StatusNotifierItem,
# whose menu is drawn with widgets.
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(KF6StatusNotifierItem REQUIRED)
# The updater (Updater.h) asks GitHub for the latest release over HTTPS.
# Qt's TLS support is a plugin in the same system package as the library.
find_package(Qt6 REQUIRED COMPONENTS Network)
target_link_libraries(wobbledock PRIVATE wobbledockcore wobbledocksettings Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::DBus
    Qt6::Network LayerShellQt::Interface KF6::StatusNotifierItem)

# Install rules, used by the release build for the .deb. The launcher entry is
# written with the program's full installed path, because KWin matches the
# entry to the program by that path.
install(TARGETS wobbledock RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
set(WOBBLEDOCK_EXEC "${CMAKE_INSTALL_FULL_BINDIR}/wobbledock")
# The template's comment header explains the placeholder and is for people
# reading the source. It is stripped here, as the two install scripts strip
# it, so the installed entry does not carry a note about a substitution that
# has already happened.
set(_entry_template ${CMAKE_SOURCE_DIR}/data/wobbledock.desktop.in)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_entry_template})
file(READ ${_entry_template} _entry)
string(REGEX REPLACE "#[^\n]*\n" "" _entry "${_entry}")
string(CONFIGURE "${_entry}" _entry @ONLY)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/wobbledock.desktop "${_entry}")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/wobbledock.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
# The application icon, as the one scalable file, where the desktop looks for
# application icons. The launcher entry names it "wobbledock".
install(FILES ${CMAKE_SOURCE_DIR}/data/icons/wobbledock.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
