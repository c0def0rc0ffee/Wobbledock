# Things that will catch you out

Each one cost time to find. The reason is given so the rule is not softened later.
Measurements behind them are in the work record, which is kept outside this repository.

## The desktop and the window list

1. **The dock sees no windows unless KWin trusts the binary.** KWin gives the window
   list only to a program whose installed launcher entry asks for it, and it matches
   the entry to the program by the binary's real path. Move the binary and the
   permission is lost until the entry is rewritten. `dev/run.sh` copies the binary to
   one stable path for this reason. See `data/wobbledock.desktop.in`.
2. **Qt's primary screen is not the user's.** On Wayland it is simply the first screen
   the compositor announced. The user's choice comes from Plasma's
   `kde_output_order_v1` protocol. See `src/OutputOrder.h`.
3. **Setting the screen on the Qt window is not enough.** A layer shell surface also
   needs the layer shell library told which screen, or it appears on Qt's primary.
   See `src/ScreenFollower.cpp`.
4. **A layer shell surface cannot change screen while it exists.** Hide it, move it,
   show it.
5. **A popup window menu loses clicks.** Opened from a surface that takes no keyboard
   focus, its items did not fire reliably. The menu is therefore drawn inside the
   dock's own surface. See `src/qml/DockMenu.qml`.

## Building

6. **Enable C as well as C++.** The generated Wayland protocol glue is a C file. With
   only C++ enabled it is silently left out and the link fails on
   `kde_output_order_v1_interface`.
7. **Never build inside the project folder.** It is synced between machines and a
   build tree embeds absolute paths. The dev scripts build under the cache directory
   and CMake refuses an in source build.
8. **Do not add `plasma-workspace-dev` to the build packages on a whim.** On a desktop
   that is not fully up to date it upgrades part of the running Plasma and leaves the
   rest behind.
9. **A package list refresh can fail for reasons that are not ours.** One dead third
   party source makes `apt-get update` return an error. The install script warns and
   carries on.

## The program

10. **The settings file watcher must be put back after every change.** Many editors
    save by writing a new file and renaming it over the old one. The watch stays
    listed but points at the old file and never fires again. See
    `DockSettings::watchFile`.
11. **Qt tells a changed settings file by size and modification time.** Two saves of
    identical size inside the same clock tick look like one. No person does this; a
    test can.
12. **Hover events stop while a mouse button is held.** During a drag the zoom is fed
    from the drag handler, not the hover handler.
13. **Icons must only animate their position while reordering.** At any other time
    they follow the zoom exactly, or the zoom feels rubbery.
14. **The launcher list has one owner, the settings file.** The task manager library
    saves nothing. The list is handed to it once at start; after that its changes are
    written back. Never bind the two together both ways.
15. **A development build must not register itself to start at login.** `dev/run.sh`
    sets `WOBBLEDOCK_NO_AUTOSTART`.

## Testing

16. **The frame meter cannot tell a short pause from a slow frame.** Gaps under a
    quarter of a second with nothing being drawn are counted as frames. Measure with
    the zoom sweep running so drawing is continuous.
17. **The pretend pointer proves the program's wiring, not the compositor.** Only a
    person at the mouse proves a real click or drag.
18. **Tests written by the author of the code pass too easily.** A test audit that
    breaks the code on purpose is what showed which tests could not fail.

## Milestone 2: placement, autohide and the settings window

19. **A hidden dock is slid out from under the pointer's own coordinates.** Its hover
    test can read true while nothing is visible there, which would show it again at
    once. Only a showing dock may count as having the pointer over it. See the
    `AutoHideController` in `src/qml/Dock.qml`.
20. **The edge strip belongs to the window, not the dock.** It must not slide with the
    dock, or a hidden dock takes its own way back with it.
21. **The input region has three states**, and getting any of them wrong either
    swallows clicks meant for other windows or leaves the dock unreachable: the whole
    surface while the menu is open, the edge strip alone while hidden, and otherwise
    the dock's rectangle moved by the slide, plus the strip. See `src/qml/Main.qml`.
22. **A window declared inside another in QML becomes its child.** The dock is a layer
    shell surface and cannot have an ordinary window as a child, so the settings
    window is given no parent window.
23. **Do not destroy a window from inside its own closing handler.** The settings
    window is unloaded a moment later.
24. **A slider stops following its binding once dragged.** The settings window puts
    its sliders right by hand when a value changes from elsewhere.
25. **A scrolling area does not bring a focused control into view.** Without help, Tab
    can put the focus on a control the user cannot see.
26. **Choices that exclude one another need a button group**, not just bindings that
    happen to keep one ticked. Without the group a screen reader hears unrelated
    buttons and the arrow keys do nothing.
27. **Nothing may be explained only in a tooltip.** A tooltip is never seen from the
    keyboard.
28. **Reserved space of zero is not minus one.** Zero reserves nothing but keeps clear
    of other panels; minus one ignores them. The dock uses zero.
29. **A window's "active" state is not proof it takes typing.** It is the precondition.
30. **A picture a window draws of itself has no window background.** Light text for a
    dark desktop looks faint in it, which says nothing about how it reads on screen.

## Milestone 3: the swing

31. **Rotate the picture, not the icon.** Rotating the whole icon swings its running
    mark and its click area with it. See `src/qml/DockIcon.qml`.
32. **QML rotates clockwise.** On a bottom dock that leans the free end right; on a top
    dock the free end is the other end, so the angle is reversed there.
33. **A pointer on a boundary must not push two icons over and over.** The tracker
    gives every icon a slot with no space between slots, and a boundary only counts
    once passed by 3 pixels. See `swingTrack` in `src/qml/Dock.qml`.
34. **Only the pointer moving may push.** A window opening changes which icon is under
    a still pointer; that is not a push.
35. **An icon's corner dips towards the screen edge as it leans.** What is drawn is
    held to the angle that keeps the corner on the surface for the icon's size.
36. **The speed limit must hold after every advance, not only after a push.** Found by
    a test written from the plan: an icon held at its limit and pushed inwards could
    otherwise pass through upright faster than any push allows.
37. **Qt reads almost any word as true.** Only an empty value, 0 and false are false,
    so "no" and "off" would mean yes. Yes or no settings are read by `cleanYesNo` in
    `src/DockSettings.cpp`, which is strict.
38. **A swing cannot change shape in mid air.** New numbers from the settings are
    taken up the next time the icon is still.
39. **Never still the swing on a guess.** Only a present key equal to zero in the
    desktop's file counts as "animations off". Checked against Plasma 6.6 on 26th
    November 2026: with the animation speed at Instant the key is written as 0, and
    at the default speed the key is removed from the file altogether.
40. **Do not write a plural as "swing(s)".** Use two whole strings.

## Milestone 6: dragging an application in, and the two settings

41. **A drag from another program brings no pointer or hover events.** Only drag
    events arrive, so autohide is told about a drag separately, as if the pointer
    were over the dock or on its edge.
42. **The desktop reports a drag's movement, not its staying still.** Never close
    anything on "no event for a moment": a hand at rest sends nothing. The only
    timer is a ten second net for a drag lost without a leave.
43. **The window list will pin a launcher that does not exist.** Every refusal is
    the dock's own, in `src/LauncherList.cpp`; never pass it an address that has not
    been through the rule.
44. **Pin and place is several steps on the window list.** `pinAt` in
    `src/qml/TaskSource.qml` holds the save until the last one, and must let go of
    it whatever happens, or nothing is saved again until a restart.
45. **Row numbers come in two kinds.** The dock numbers the rows it shows; the
    window list numbers all of them. With running applications switched off the
    two differ, and only `TaskSource.qml` may turn one into the other.
46. **A declined drag is what draws the no entry pointer.** The dock cannot set the
    pointer during a drag; it can only decline, and the desktop draws the rest.

## Milestone 7: the start button and the menu

47. **The start button is a slot, not a row.** The layout counts slots; the window
    list counts rows. A row's slot is its number plus `lead` in `src/qml/Dock.qml`.
    Anything new that turns a position into a row must take `lead` off, and
    anything that asks the layout about a row must add it.
48. **Never start an application with `gtk-launch` from the dock.** It leaves the
    application inside the dock's own session unit. `kioclient exec` with the
    launcher file gives it a unit of its own, as the desktop's own starts have.
49. **Never use the "exclusive" keyboard mode on any surface.** It takes all typing
    from every window. The menu's surface uses "on demand"; the dock's own surface
    takes no keyboard at all.
50. **No test, probe or check may call a shut down, restart, sleep or log out
    request.** Only the owner clicks the power row, and only through the desktop's
    own confirmation screen.
51. **A second surface needs its screen given twice, as two different objects.** To
    the window and to the layer shell library. With the window's screen alone the
    menu opened on the screen Qt calls primary, not the dock's; the dock itself had
    the same trap. And the library will not take the screen object a window
    reports: it logs "Unable to assign" and carries on without one. From QML, read
    the library's own screen off the dock's surface and pass that.
52. **Never list the requests of the desktop's log out or shut down services.**
    Listing them makes the session start the program behind the name. For the shut
    down service that program then holds its name for the rest of the session, and
    the desktop's log out helper takes the name being there to mean a shut down is
    already under way: it declines to show its confirmation screen, for the dock
    and for the desktop's own menu alike. This happened on 28th November 2026. To
    see whether a service is there, ask the session for the names it has and the
    names it can start; that starts nothing.
53. **A development run cannot use the power buttons.** `dev/run.sh` sets
    `WOBBLEDOCK_NO_POWER`, and with it the program only writes what it would have
    asked for. The buttons can be tried for real only from an installed build.
54. **In the menu the keyboard is on one item at a time.** The lists hand it to their
    current item. A key that item and its list have no use for travels up to the
    panel, which is where Escape, Tab, typing and Backspace are handled; so Escape
    works from everywhere.

## Milestone 8: several docks

55. **A reservation covers the whole edge, whatever the surface's width.** Seen on
    28th November 2026: a plain surface on that edge is placed beyond the reserved
    strip, and only a surface told to ignore reservations sits beside the reserving
    one. So on a shared edge one dock carries the reservation and the rest are told
    to ignore; `DockList::reservations` works out which.
56. **One object owns the settings file.** `DockStore` reads it, watches it, and is
    the only writer of the list of docks and of "start with the session". A dock's
    settings object writes its own part and nothing else. Never make a second store
    on the same file.
57. **No settings object is destroyed before the store is.** A dock taken out of
    use keeps its object, and gets the same one back if added again. Code may hold
    a dock's settings without fear of a dead pointer, but must not assume the dock
    is still in use: ask the store.
58. **The heading `General` belongs to the settings library.** A part asked for
    under that name is written as `[%General]`. The list of docks is in `[Docks]`.
59. **The first dock's part is written afresh at every start, and always was.**
    "Nothing new" for an old file means no new part and no new key, not no write.
    A test holds the store to the same bytes as the version before several docks.
60. **A second surface needs its screen from the layer shell library's own record**
    (see 51), and each dock's window needs a screen follower of its own, which
    `Surfaces` makes as the window's child.
61. **Inside one timer, a name such as "restart" means that timer's own method.**
    A probe stopped after its first step because of this. Name things so that the
    clash cannot happen, and run a probe to its end before handing it over.
62. **Where the row starts is worked out inside the layout object, not by a function
    called from QML.** The first version called a function with the layout's own
    values as arguments, and Qt reported a binding loop on `originX` at every start.
    Why that form loops was not established; the plain value from the layout does
    not. "Binding loop" does not contain the word warning or error, so search a log
    for it by name.
63. **The settings library does not notice a file rewritten at the same length within
    one millisecond.** It cannot happen with a hand edit, but a test that rewrites a
    file twice must make the second a different length.
64. **Which slot of a dock is what comes from the slot map, never from arithmetic in
    the drawing code.** The start button's own visibility was once written as "lead
    is 1", which was true only while nothing else could sit before the rows; a clock
    at the left end would have hidden the button.
65. **A popup is not an item.** A name for screen readers set on a `Popup` itself is
    refused with a line in the log; set it on the popup's content.
66. **Qt's timers do not count time the machine spends asleep.** The clock looks at
    the time at least every ten seconds for that reason, and redraws only when the
    minute has changed. Known of Qt, not tested here.
67. **A dock on a side edge is the same dock turned a quarter turn.** `Dock.qml` goes
    on believing it is a bottom or a top dock; `Main.qml` turns it, and each picture
    is turned back. Pointer positions inside a turned item arrive in its own frame,
    so nothing in the dock needed changing for clicks or drags. "atTop" is true for
    the right edge as well as the top.
68. **A popup placed from inside a turned item lands in the wrong place.** It stays
    upright, but its position is carried through the turn and its size is not. For a
    turned dock the menu and the clock's panel belong to the surface itself.
69. **Turning rectangles is Qt's job.** `mapToItem` with four numbers turns a
    rectangle exactly. It also takes in any slide on the item asked, so the hiding
    slide is added once, and the edge strip is turned through the item that does not
    slide.
70. **A window measured against a strip on another screen measures nothing.** With
    two screens, a plain window opens where the desktop likes; even the control
    showed no effect until both were forced onto one screen.
71. **Defaults leaves the screen edge alone since 3.2.0.** Tests from before said it
    went back to the bottom; they were changed on the owner's decision, with a note
    in each.

## 3.3.0: docklets

72. **Plasma's notification watcher interface is not published.** The object
    `/NotificationWatcher`, the interface `org.kde.NotificationWatcher` and the
    arguments of its `Notify` were read from libnotificationmanager 6.6.6 on 30th
    November 2026 and seen working with a bus monitor. A later Plasma can change
    them without notice; the bell then stays at nought. Check it again after a
    Plasma upgrade.
73. **Only one object may sit on a bus path per program.** Two docks with a bell or
    a tray would each try to register; `NoticeHub` and `TrayHub` exist so that one
    object per program does the talking and each dock only reads from it.
74. **A tray item's address is a bus name and a path run together.** Ayatana items
    use a long path, KDE items `/StatusNotifierItem`, and an entry with no slash
    means the usual path. `TrayRules::addressOf` is the one place that reads it.
75. **A dbusmenu row's roles are called enabled and checked.** A QML delegate that
    declares them as required properties shadows the item's own `enabled`; read
    them through `model` instead, as `TrayMenu.qml` does.

## 3.5.0: Cinnamon on X11

76. **Qt 6.4's `QWindow::setMask` on X11 sets the bounding shape, not the input
    shape.** It cuts off the drawing of an icon zoomed into the headroom as well as
    letting clicks through. Measured with `xcb_shape_get_rectangles` on 2nd December
    2026. On X11 `InputMask` sets the input shape with xcb-shape and leaves the
    bounding shape whole. Wayland is unchanged.
77. **Qt 6.4 makes the dock's native window afresh when it is first shown on some
    edges, without a surface event.** The top and left edges showed it: the shape and
    window properties went to the old window and the new one had none. `InputMask`
    and `DockSurface` compare the native window's id on every expose and apply
    everything again when it has changed.
78. **An X event mask is per connection and per window, and Qt's connection is ours.**
    Selecting property changes on a client window with `XCB_CW_EVENT_MASK` replaces
    the mask Qt set when that window is one of this program's own, such as the start
    menu, and Qt then never hears its focus or keys. `X11Atoms::watch` adds to the
    current mask, the root window's included.
79. **Muffin keeps a dock type window above normal ones whatever its state says.**
    `_NET_WM_STATE_BELOW` on a `_NET_WM_WINDOW_TYPE_DOCK` window did nothing. "Stay
    behind windows" on X11 makes the dock an ordinary frameless window kept below,
    off the task bar and pager, while it is behind, and a dock again when it comes
    to the front.
80. **A strut is only honoured on an edge of the whole screen area.** Struts are
    measured from the root window's edges, so a right edge strut on the left of two
    side by side monitors would take the whole second monitor. `DockSurface` refuses
    to set one where another screen lies beyond the edge, logs it once, and the
    settings window says so.
81. **Qt 6.4 QML cannot set a property its Qt does not have, even in a branch that
    never runs.** `popupType` (6.8), `uniformCellWidths` (6.6) and `MultiEffect`
    (6.5) are the cases. The popups and the glow come in a file per Qt version,
    chosen by CMake under one name; `uniformCellWidths` is set from script only
    where it exists.
82. **`_NET_WM_PID` cannot be trusted alone.** Some browsers and sandboxed programs
    report 2 or a number from another namespace. `WindowMatch::pidTrusted` needs a
    pid above 2 and `WM_CLIENT_MACHINE` equal to this machine before the command line
    is read, and the command line never picks an entry by itself.
83. **The tests run as if on Plasma.** `LauncherList::defaults` and the start menu
    follow `XDG_CURRENT_DESKTOP`, so `tests/CMakeLists.txt` sets it to `KDE` for
    every test; the X11 rules are tested with their desktop names passed in.
84. **A carriage return escape in QML breaks the build on Qt 6.10.** A string
    holding `\r` in a binding is written into the compiled QML's C++ as a raw
    carriage return inside `QStringLiteral`, and the compiler stops with
    "unterminated argument list". Found on 4th December 2026 in the start menu's
    drag data, which now carries one address and no line ending.
85. **`QUrl::toLocalFile` keeps another machine's name.** `file://host/a.png`
    comes back as `//host/a.png`, which `QDir::cleanPath` then turns into
    `/host/a.png`, a path on this machine. `ItemImages::cleanPath` refuses any
    `file:` address with a host before asking for the local path. Found by the
    specification tests.
86. **The start menu's window is larger than the menu.** It is all the room the
    screen has for the menu, with the panel drawn against the side nearest the
    dock and `InputMask` letting the pointer through the rest. A layer shell
    surface is resized or moved a moment after it is asked to be, so a window
    that changed under a held edge would report the pointer in the old
    coordinates and judder. So neither its size nor its margins depend on the
    panel: the panel's place in line with the start button is an offset inside
    the window. A first version tied the window to the panel's margin, and a
    menu far along the dock could then be made narrower but never wider again.

## 3.6.1: stacked docks

87. **Where surfaces overlap, only the top one hears the pointer.** Two hidden
    docks stacked on one edge both wait on the same 2 pixel strip, so only one
    of them ever saw the edge, and once that one showed it covered the strip
    for good. Which surface is on top is the compositor's choice and cannot be
    relied on. So the settings store passes each stacked dock's edge touch and
    hold to the others (`DockStore::stackOnEdge`, `stackHeld`), and a farther
    dock cuts the nearer showing docks out of its input region
    (`stackCovers`). See PLAN.md section 27.
88. **What a dock tells its stack is its own doing only.** `heldHere` and
    `edgeHere` in `Dock.qml` never include what the dock heard from the
    stack, or two docks would hold each other up for ever.
89. **Two `onShownChanged` handlers in one QML object do not build.** The
    compiler stops with "Property value set multiple times"; add to the one
    that is there. `dev/build.sh --no-tests` piped to nothing hides this, and
    an offscreen run then quietly uses the binary from before.

## 3.6.2: icons and threads

90. **Never look an icon up while painting.** A `QQuickPaintedItem` paints on its
    window's render thread, and every dock and menu window has its own.
    `QIcon::fromTheme` there goes to Plasma's icon loader, which answers "no such
    icon" at random for icons that are installed, even when no two paints overlap:
    it showed around the time another window closed. The menu of applications then
    came up full of placeholders, while icons already looked up were fine.
    `IconItem` looks up and rasterises in `updatePolish`, on the GUI thread, and
    its `paint` only draws the result. `QSG_RENDER_LOOP=basic`, which paints on the
    GUI thread, is a quick way to tell whether a fault is of this kind.

## 3.6.3: status icons

91. **Plasma's network, device, volume, Bluetooth and battery icons are not tray
    items.** They are widgets its panel loads into itself, and never register
    with the watcher, so a tray host cannot list them. The dock draws its own
    (`StatusHub`) and opens the real widget with `plasmawindowed`.
92. **`plasmawindowed` runs once.** A second copy hands its request to the first
    and leaves, so the process just started is not the one showing the window.
    `StatusHub` ends the first before it starts the next.
93. **`pactl` refuses a runtime folder whose `pulse` is a link.** A test dock given
    a runtime folder of its own needs `PULSE_SERVER` set to the real socket, or it
    has no volume icon.

## Cinnamon's icons, notifications and panel

94. **Breeze's icon names are not everyone's.** `start-here-kde`,
    `network-unavailable`, `notifications` and others are missing from Mint's
    themes. Qt cuts a name short at its hyphens until something fits, so a
    missing name can also come back as a vaguer icon: compare the icon's own
    `name()` with what was asked. `IconNames` lists the stand ins, tried on any
    desktop but Plasma. A symbolic one is black in some themes, so `IconItem`
    colours it.
95. **Cinnamon's notifications can be read, though it offers no way to watch
    them.** The session bus lets a program of the same user monitor it, and
    `busctl --user monitor --json=short` does. A rule on the sender takes in all
    of the `cinnamon` program, which owns several names, so its other replies
    arrive too and are dropped. The Notify call does not hold the notification's
    number; the reply does.
96. **A notification's icon is whatever its sender wrote.** Opening a path that is
    a pipe never returns, and a name with 100,000 hyphens took Qt 6 seconds.
    `cleanIcon` in `Notices.cpp` lets neither through.
97. **A gsettings write can land after its caller has given up.** Seen once as a
    panel left hidden for good after the dock quit, on a machine busy with a
    build; the cause is inferred, not traced, and a stand in `gsettings` with late
    writes was used to test the cure. `CinnamonPanel` waits three seconds, always
    writes when putting back, reads back what it wrote, and keeps its record
    until that agrees.
