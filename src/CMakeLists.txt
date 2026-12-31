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
    AppList.cpp AppList.h DockList.cpp DockList.h DockStore.cpp DockStore.h TrayRules.cpp TrayRules.h StatusRules.cpp StatusRules.h PanelRules.cpp PanelRules.h
    UpdateRules.cpp UpdateRules.h WindowMatch.cpp WindowMatch.h DesktopRules.cpp DesktopRules.h ItemImages.cpp ItemImages.h
    IconNames.cpp IconNames.h NoticeFeed.cpp NoticeFeed.h CinnamonPanelRules.cpp CinnamonPanelRules.h)
target_include_directories(wobbledocksettings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(wobbledocksettings PUBLIC Qt6::Core)

qt_add_executable(wobbledock
    main.cpp
    FrameMeter.cpp FrameMeter.h
    ScreenFollower.cpp ScreenFollower.h
    Surfaces.cpp Surfaces.h
    ProgramTray.cpp ProgramTray.h
    QuitPrompt.cpp QuitPrompt.h
    PlasmaPanel.cpp PlasmaPanel.h
    CinnamonPanel.cpp CinnamonPanel.h
    Updater.cpp Updater.h
)

# Since 3.5.0 (PLAN.md section 25) the program runs on Plasma on Wayland and
# on X11 desktops such as Cinnamon. Each optional piece is looked for here and
# a flag is defined for each one found; which session the program is in is
# decided when it starts, never by these flags alone.
#
# The layer shell, for a dock surface on Wayland. Linked, not only loaded as a
# QML module, because ScreenFollower and DockSurface talk to it in C++.
find_package(LayerShellQt QUIET)
# X11: xcb and its shape extension for the input region, and Qt's private
# GUI headers for marking a window as a dock through Qt's X11 interface.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(WOBBLEDOCK_XCB QUIET IMPORTED_TARGET xcb xcb-shape)
endif()
find_package(Qt6 QUIET COMPONENTS GuiPrivate)
# KDE's tray item, for the program's own tray icon. Without it Qt's own
# QSystemTrayIcon stands in, which speaks the same protocol.
find_package(KF6StatusNotifierItem QUIET)

set(WOBBLEDOCK_HAVE_LAYERSHELL ${LayerShellQt_FOUND})
if(WOBBLEDOCK_XCB_FOUND AND TARGET Qt6::GuiPrivate)
    set(WOBBLEDOCK_HAVE_X11 ON)
else()
    set(WOBBLEDOCK_HAVE_X11 OFF)
endif()
if(NOT WOBBLEDOCK_HAVE_LAYERSHELL AND NOT WOBBLEDOCK_HAVE_X11)
    message(FATAL_ERROR "Wobbledock needs the layer shell (Plasma on Wayland) or xcb, xcb-shape and Qt's private GUI headers (X11). "
                        "See docs/BUILDING.md.")
endif()

# Which kind of build this is, which decides which release files are its own
# (UpdateRules::BuildKind). A build with the layer shell is the Plasma kind,
# as every release before 3.5.0 was; one without is the X11 kind.
if(WOBBLEDOCK_HAVE_LAYERSHELL)
    set(_kind plasma)
else()
    set(_kind x11)
endif()
# Forced on every configure, so a build folder configured before the layer
# shell was installed or removed never keeps a kind that no longer matches
# what it builds; build-zip.sh names the release files from it.
set(WOBBLEDOCK_BUILD_KIND "${_kind}" CACHE STRING "plasma or x11. Worked out from what was found on every configure." FORCE)
if(NOT WOBBLEDOCK_BUILD_KIND MATCHES "^(plasma|x11)$")
    message(FATAL_ERROR "WOBBLEDOCK_BUILD_KIND must be plasma or x11")
endif()
message(STATUS "Wobbledock: ${WOBBLEDOCK_BUILD_KIND} build, layer shell ${WOBBLEDOCK_HAVE_LAYERSHELL}, X11 ${WOBBLEDOCK_HAVE_X11}, "
               "KDE tray item ${KF6StatusNotifierItem_FOUND}, Qt ${Qt6_VERSION}")

# Files that differ by Qt version. QML cannot set a property that its Qt does
# not have, so the few places that need a newer Qt come in two versions and
# the right one is built in under the name and type the other files use.
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    set(_popup_base qml/versioned/InScenePopup.qt68.qml)
    set(_menu_base qml/versioned/InSceneMenu.qt68.qml)
else()
    set(_popup_base qml/versioned/InScenePopup.qt64.qml)
    set(_menu_base qml/versioned/InSceneMenu.qt64.qml)
endif()
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    set(_glow qml/versioned/IconGlow.qt65.qml)
    set(_rounded qml/versioned/RoundedImage.qt65.qml)
else()
    set(_glow qml/versioned/IconGlow.qt64.qml)
    set(_rounded qml/versioned/RoundedImage.qt64.qml)
endif()
set_source_files_properties(${_popup_base} PROPERTIES QT_RESOURCE_ALIAS qml/InScenePopup.qml QT_QML_SOURCE_TYPENAME InScenePopup)
set_source_files_properties(${_menu_base} PROPERTIES QT_RESOURCE_ALIAS qml/InSceneMenu.qml QT_QML_SOURCE_TYPENAME InSceneMenu)
set_source_files_properties(${_glow} PROPERTIES QT_RESOURCE_ALIAS qml/IconGlow.qml QT_QML_SOURCE_TYPENAME IconGlow)
set_source_files_properties(${_rounded} PROPERTIES QT_RESOURCE_ALIAS qml/RoundedImage.qml QT_QML_SOURCE_TYPENAME RoundedImage)

# The KDE task manager's adapter is only compiled where the module is
# installed, so a build without it never meets an import it cannot resolve
# (PLAN.md section 25.11 item 5). The module is found by its qmldir.
find_path(WOBBLEDOCK_TASKMANAGER_QMLDIR qmldir
    PATHS ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_QML} /usr/lib/x86_64-linux-gnu/qt6/qml /usr/lib/aarch64-linux-gnu/qt6/qml /usr/lib/qt6/qml
    PATH_SUFFIXES org/kde/taskmanager NO_DEFAULT_PATH)
set(_task_qml)
if(WOBBLEDOCK_TASKMANAGER_QMLDIR)
    set(_task_qml qml/KdeTasks.qml)
elseif(WOBBLEDOCK_BUILD_KIND STREQUAL "plasma")
    # A Plasma build without it would have no window list at all on Wayland.
    message(FATAL_ERROR "Wobbledock: the layer shell was found but Plasma's task manager QML module (org.kde.taskmanager) was not. "
                        "Install plasma-workspace, or remove the layer shell development files to make the X11 build.")
endif()
# ThemeIconProvider.cpp and .h are still in this folder but no longer built:
# since phase 2 icons are drawn by IconItem, which also takes the icon objects
# the task manager hands over. The files are kept until their owner decides.

# The URI is the name the QML files import and the name main.cpp loads the
# first page from. Change all three together.
qt_add_qml_module(wobbledock
    URI Wobbledock
    VERSION 1.0
    # Stated, not left to the Qt policy, so that Qt 6.4, which predates the
    # policy, puts the files where Qt 6.5 and later do and main.cpp finds them.
    RESOURCE_PREFIX /qt/qml
    SOURCES
        DockSurface.cpp DockSurface.h
        Platform.cpp Platform.h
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
        StatusHub.cpp StatusHub.h
        Notices.cpp Notices.h
        ImagePicker.cpp ImagePicker.h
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
        ${_popup_base}
        ${_menu_base}
        ${_glow}
        ${_rounded}
        ${_task_qml}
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
# The session bus is used for asking the desktop to show its own restart or
# shut down confirmation screen (see SessionActions.h), and since 3.3.0 for
# the docklets: KWin's show desktop (ShowDesktop.h), the system tray
# (TrayHost.h) and Plasma's notification server (Notices.h).
find_package(Qt6 REQUIRED COMPONENTS DBus)
# The program's own tray icon's menu (ProgramTray.h) and the question asked
# before quitting (QuitPrompt.h) are drawn with widgets.
find_package(Qt6 REQUIRED COMPONENTS Widgets)
# The updater (Updater.h) asks GitHub for the latest release over HTTPS.
# Qt's TLS support is a plugin in the same system package as the library.
find_package(Qt6 REQUIRED COMPONENTS Network)
target_link_libraries(wobbledock PRIVATE wobbledockcore wobbledocksettings Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::DBus
    Qt6::Network)
target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_BUILD_KIND_${WOBBLEDOCK_BUILD_KIND})
if(WOBBLEDOCK_HAVE_LAYERSHELL)
    target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_HAVE_LAYERSHELL)
    target_link_libraries(wobbledock PRIVATE LayerShellQt::Interface)
endif()
if(WOBBLEDOCK_HAVE_X11)
    target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_HAVE_X11)
    target_sources(wobbledock PRIVATE X11Tasks.cpp X11Tasks.h X11Atoms.cpp X11Atoms.h)
    target_link_libraries(wobbledock PRIVATE PkgConfig::WOBBLEDOCK_XCB Qt6::GuiPrivate)
endif()
if(KF6StatusNotifierItem_FOUND)
    target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_HAVE_KSNI)
    target_link_libraries(wobbledock PRIVATE KF6::StatusNotifierItem)
endif()
if(WOBBLEDOCK_TASKMANAGER_QMLDIR)
    target_compile_definitions(wobbledock PRIVATE WOBBLEDOCK_HAVE_KDE_TASKS)
endif()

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
