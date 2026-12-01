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
