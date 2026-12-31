# Manual checklist

What cannot be tested automatically. Each line is checked by a person, with the date
it was last seen working. An unchecked line is unverified and must be looked at again
before a release depends on it.

## Surface

- [x] The dock appears on the first screen in Plasma's order. 26/11/2026, screenshot.
- [x] A maximised window stops at the top of the strip. 26/11/2026, owner and screenshot.
- [ ] Clicks pass through the empty space above the strip to the window behind.
- [ ] Icons swell under a real pointer and shrink back when it leaves.
- [ ] Reordering screens in System Settings moves the dock.
- [ ] Unplugging the dock's screen moves the dock to another.

## Launchers and windows

- [x] Left click on a launcher with no window starts it. 26/11/2026, owner.
- [x] Left click on a running application brings it forward. 26/11/2026, owner.
- [x] Left click on the application at the front minimises it. 26/11/2026, owner.
- [ ] Left click on an application with several windows brings one forward.
- [ ] Middle click starts another instance.
- [ ] An application that is starting shows in the dock before its window appears.

## Menu

- [x] Right click opens the menu above the strip. 26/11/2026, owner and log.
- [x] Pin to dock, Unpin from dock, Close and Edit settings file each work. 26/11/2026, log.
- [ ] New instance works.
- [ ] Quit Wobbledock asks "Are you sure you want to quit Wobbledock?" and closes the dock only on its Quit Wobbledock button.
- [ ] Cancel, Escape, Enter and closing the question's window each leave the dock running.
- [ ] Choosing Quit Wobbledock again while the question is open brings that one forward; no second one opens.
- [ ] The menu closes about a second after the pointer leaves the dock.
- [ ] A pin survives a restart of the dock.

## Reorder

- [x] Dragging an icon moves it smoothly and the others slide aside. 26/11/2026, owner.
- [x] The new order is saved. 26/11/2026, settings file.
- [ ] The new order survives a restart of the dock.
- [ ] A drag does not also launch the icon.

## Settings and session

- [ ] Changing `baseSize` in the settings file resizes the dock at once.
- [ ] Starting a second dock does nothing.  (Tested by script on 26/11/2026, not by hand.)
- [ ] With `startWithSession=true` the dock starts after logging in. Never run for real.
- [ ] With `startWithSession=false` it does not.

## Placement and autohide

- [x] Top edge: strip against the top, marks above the icons, menu below. 26/11/2026, screenshot.
- [x] A named screen: the dock appears there. 26/11/2026, screenshot and owner.
- [x] In front: the dock is drawn over a window that keeps the whole screen. 26/11/2026, screenshot.
- [x] Autohide hides and comes back, and the two delays feel right. 26/11/2026, owner.
- [ ] Hovering, clicking and dragging on the top edge.
- [ ] Autohide on the top edge.
- [ ] A dock set well off its edge (say 60 pixels) on each edge: drawn there, the gap holds a hiding dock up, a menu and the clock's panel open beside it, and "Keep its own space" keeps room for the gap as well.
- [ ] "Wait before showing" and "Wait before hiding" at both ends of their range feel as set.
- [x] Two hiding docks stacked on the top edge (one at 0 pixels, one at 118): the edge brings out both together. 10/12/2026, owner, on 3.6.1.
- [ ] With two stacked docks both out: the pointer on either keeps both out, both hide together, each dock's icons take clicks and zoom, and the inner dock's right click menu can be used in full.
- [ ] The dock stays in view while an icon is dragged in autohide.
- [ ] A window's own controls along the dock's edge can be reached beside the strip.
- [ ] A pointer that is not moving when the dock appears.
- [ ] A named screen unplugged and plugged back in.
- [ ] Where the dock sits beside Plasma's own panel on the same edge. Cannot be checked on a machine with no such panel.

## Settings window

- [x] Opens from the menu and changes the dock. 26/11/2026, owner.
- [x] Looks and works right after the accessibility changes. 26/11/2026, owner.
- [ ] Every control from the keyboard alone, and Escape closes it.
- [ ] Arrow keys move between the grouped buttons.
- [ ] The focus ring is easy to see.
- [ ] A screen reader reads the sections, the groups and the slider values sensibly.
- [ ] The layout at a large font size.
- [ ] Settings chosen twice brings the open window forward.
- [ ] An autohiding dock stays in view while the window is open.
- [ ] Defaults leaves the pinned applications alone. (Unit tested; not tried by hand.)
- [ ] A screen plugged in or unplugged while the window is open.

## Swing

- [x] Icons swing as the pointer passes. 26/11/2026, owner.
- [x] The Zoom and Swing sections of the settings window work as wanted. 26/11/2026, owner.
- [ ] Raising the lean above the limit carries the limit up, seen happening in the settings file. (The owner's file ended with the two equal on 26/11/2026, which fits, but nobody watched it change.)
- [ ] Leaning over a neighbour looks right.
- [ ] The swing on a top dock.
- [x] "Icons swing from": the choices tried on a top dock and a bottom dock, and one dock's choice leaving another dock's alone. 28/11/2026, on the owner's word; the settings file showed each dock with its own choice.
- [ ] Coming down onto an icon from above pushes nothing until the pointer moves sideways.
- [ ] A pointer trembling on the boundary between two icons does not push both repeatedly.
- [ ] Zoom off with swing on; both off.
- [ ] A slider moved while icons are swinging takes effect on the next push.
- [x] With animations switched off in System Settings the settings window greys the swing tick box and shows its line of text. 26/11/2026, real setting, picture drawn by the window.
- [ ] With animations switched off in System Settings the icons themselves do not swing, seen by a person.
- [ ] Switching animations back on brings the swing back, after the settings window is next opened.

## Dragging an application in

- [x] An application dragged from the application menu onto the dock opens a gap that follows the hand, and lands in it. 27/11/2026, by the owner and in the log.
- [x] An application already on the dock, dragged in again, moves to the gap with no second copy. 27/11/2026, by the owner and in the log.
- [x] Something that is not an installed application shows the desktop's no entry pointer, opens no gap and pins nothing. 27/11/2026, by the owner; the refusal is in the log.
- [x] With "Hide when not in use", a drag held at the dock's edge brings the dock out. 27/11/2026, by the owner and in the log.
- [x] A launcher on the Desktop that is a link to an installed application pins that application. 27/11/2026, on the owner's word; not in the log.
- [ ] A hand that waits still at the edge for the hidden dock, then drops without moving, lands under the hand and not at the end. Fixed after the first trial, not tried since.
- [ ] A drag held still over the dock for more than ten seconds, then moved again: the dock stays and the gap follows. Fixed after the first trial, not tried since.
- [ ] A drag that leaves without dropping closes the gap.
- [ ] An application that is running but not pinned, dragged in, becomes pinned and moves to the gap.
- [ ] A drop next to an application with several windows.
- [ ] A launcher on the Desktop that is a copy, not a link.
- [ ] With animations switched off in System Settings the gap jumps open and shut.
- Known limit: an application that is neither running nor pinned can only be pinned by dragging, so someone who cannot drag cannot pin it.
- Known limit: a refused drag gives no message beyond the desktop's own pointer.

## Background and running applications

- [x] The Background slider at 0, 50 and 100 per cent: the strip fades, the icons, marks and menu do not. 27/11/2026, on the owner's word.
- [x] "Show running applications that are not pinned" off: an application that is running and not pinned has no icon; a pinned one that is running keeps its icon and its mark, and a click brings its window forward. 27/11/2026, on the owner's word.
- [ ] With it off, the strip is as wide as the icons that remain, and zoom, drag to reorder and dragging an application in all work on those icons.
- [ ] With it off, unpinning a running application makes its icon go at once.
- [ ] Switching it back on brings the icons back in their old places.
- [x] Defaults puts the slider back to 72 per cent and the switch back on. 27/11/2026, on the owner's word, before the slider and tick box were made to follow Defaults after being moved by hand; not tried since.
- [ ] With the strip at 0 per cent over a light wallpaper, the running marks can still be seen, by their dark edge.
- Known limit: with the switch off, "Pin" in the right click menu can never be reached, so dragging is the only way to pin. The settings window says so beside the switch.

## Start button

Each with the button on and with it switched off in the settings.

- [x] The dock stays centred and the strip fits when the button is switched on and off. 28/11/2026, on the owner's word.
- [x] The button shows the desktop's application menu icon, and grows and swings with its neighbours. 28/11/2026, on the owner's word.
- [x] A left click on the first real icon acts on that icon; a right click on it opens that icon's menu. 28/11/2026, on the owner's word.
- [x] A right click on the button opens the dock's own menu, with Settings and Quit. 28/11/2026, on the owner's word.
- [x] The button cannot be dragged, and dragging the first icon to the far left leaves it after the button. 28/11/2026, on the owner's word.
- [x] An application dragged in at the far left lands first among the icons, after the button. 28/11/2026, on the owner's word.
- [ ] All of the above with "Show running applications that are not pinned" switched off.
- [ ] An application dragged onto a dock that holds the button and nothing else is pinned.
- [ ] Defaults switches the button back on.

## Menu of applications

- [x] A click on the start button opens the menu beside the dock, lined up with the button, on the dock's screen. 28/11/2026, by the owner, dock on the top edge of a second screen, after two fixes.
- [ ] The same with the dock on the bottom edge, and in each of the three ways of sitting with windows.
- [ ] The groups and what is in them look like the desktop's own menu.
- [ ] A click on a group shows its applications; a long group scrolls.
- [x] A click on an application starts it, closes the menu, and the application shows as running on the dock. 28/11/2026: started and closed, by the owner and in the log; the running mark not asked about.
- [x] A second click on the start button closes the menu and does not open it again. 28/11/2026, in the log.
- [x] A click on the desktop or on another window closes the menu. 28/11/2026, in the log.
- [ ] Escape closes the menu.
- [ ] After the menu has closed, typing goes to the window that had it before.
- [ ] With "Hide when not in use", the dock stays up while the menu is open and hides after it closes.
- [ ] An application installed while the dock is running is in the menu the next time it opens.
- Known limit: the menu is worked by pointer. Arrow keys, Enter and search come in a later version.
- Known limit: the menu closes when anything else takes the keyboard, since that is how a click elsewhere is noticed.

## Menu of applications: search and keyboard

With a keyboard only, after opening the menu with the pointer.

- [x] On opening, the first application has an outline, and typing a few letters lists matches from every group, best first. 28/11/2026, on the owner's word.
- [ ] A search for a kind of application, such as "browser", finds one whose name does not say so.
- [ ] Backspace takes letters off; Escape clears the search and brings the groups back; Escape again closes the menu.
- [x] Arrow keys move the outline through the applications a cell or a row at a time, and the list scrolls to follow. 28/11/2026, on the owner's word; the scrolling not asked about.
- [ ] Left from the first column, and Tab, move to the groups; Up and Down there show each group as it is reached; Right, Enter or Tab go back across.
- [ ] Enter starts the application with the outline and closes the menu.
- [ ] Home and End go to the first and last item of whichever side has the keyboard.
- [ ] The full name of the application with the outline shows along the foot.
- [ ] After the menu closes, typing goes to the window that had it before.
- [ ] A click in the search box lets the text be edited in place.
- [ ] A search that finds nothing says so.

## Menu of applications: Restart and Shut Down

- [x] In a development run each button closes the menu, sends nothing, and writes one line to the log. 28/11/2026, by the owner and in the log.
- [ ] In an installed build, Restart shows the desktop's own restart confirmation screen, and cancelling it leaves everything as it was. Tried by the owner only.
- [ ] The same for Shut Down. Tried by the owner only.
- [ ] Tab from the applications reaches Restart, with a white outline; Right moves to Shut Down; Tab again goes on to the groups; Shift and Tab go the other way round.
- [ ] On an outlined power button, a typed letter goes to the search and the outline leaves the button; Space does nothing; only Enter asks.
- [ ] The two buttons are not shown on a desktop without the log out service.

## Several docks

- [x] With one dock, everything is as it was before there could be several, and the settings file is unchanged byte for byte. 28/11/2026: the file by comparison, the look on the owner's word.
- [x] A second dock listed in the settings file appears, on its own edge, with its own pinned applications, size and start button. 28/11/2026, by the owner, from a scratch copy of the settings.
- [x] "Add a dock" in the settings window adds a dock, and the settings window opens on it. 28/11/2026, on the owner's word, the dock added being one removed earlier that came back; a wholly new, empty dock has not been seen by a person.
- [ ] "Remove this dock" takes the dock away; "Add a dock" then brings it back as it was, pinned applications included.
- [x] The box at the top of the settings window, with the button beside it, goes to another dock's settings, and the title says which dock. 28/11/2026, on the owner's word. Since 3.3.0 there is no button: a pick from the list, or Enter on the box, moves the one window to that dock in place.
- [ ] The only dock cannot be removed.
- [ ] Running applications: "Show all", "Show those on this screen" and "Show none" each do what they say, per dock.
- [x] Two docks on one edge sit side by side when one keeps its own space, set apart with the "Along the edge" slider, and each works as a dock: zoom, swing, menus, clicks. 28/11/2026, on the owner's word, on the first form of the change; not shown by the log to have been tried again after the binding loop was fixed.
- [x] "Along the edge": the dock follows the slider; at each end it stops short of the corner and no zoomed icon is cut off; "Middle" is where the dock was before. 28/11/2026, on the owner's word, on the first form of the change; not shown by the log to have been tried again after the binding loop was fixed.
- [ ] A hidden dock at an end comes out when the pointer touches the edge under it, and not from elsewhere along the edge.
- [x] A start menu opened from a dock at each end opens at that dock and stays on the screen. 28/11/2026, on the owner's word, on the first form of the change; not shown by the log to have been tried again after the binding loop was fixed.
- [ ] Dragging an application onto a dock at an end: the gap opens and nothing is cut off.
- [ ] Defaults puts the dock back in the middle and the slider with it.
- [ ] With two docks side by side on one edge and one dock's right click menu open: a click on the other dock only closes the menu, and the menu does not close by itself while the pointer rests on the other dock. Expected from the code, since an open menu gives its dock the whole surface; to be seen, and judged, by a person.
- [ ] A dock on each of two screens, each showing only its own screen's running applications.
- [ ] "Start when I log in" switched in one dock's settings shows the same in every dock's.
- Known limit: adding or removing a dock makes every dock's window again, so all of them blink once.
- Known limit: where a Plasma panel shares an edge with docks of which one keeps its own space, the docks beside the reserving one sit over the panel.

## Docks on the left and right edges

- [x] A test strip on the left and on the right edge is placed as asked and keeps its own space: a maximised window 3440 wide became 3330 beside a strip 110 deep. 29/11/2026, measured by a test program on the owner's screen.
- [x] A turned icon is as sharp as a plain one: identical pixel for pixel, 1725 icon pixels compared. 29/11/2026, measured from the real drawing.
- [x] A dock set to the left edge runs down it, icons upright and sharp, strip against the edge. 29/11/2026, on the owner's word; set in the settings file with the owner's leave.
- [x] A right click on a side dock opens the menu beside the strip, level with the icon clicked. 29/11/2026, by the log: five times, each 74 pixels in from the edge and at the click's height.
- [x] An application dragged from another program onto a side dock opens a gap and is pinned where dropped. 29/11/2026, by the log.
- [x] The settings window opens from a side dock. 29/11/2026, by the log.
- [x] The start button on a side dock opens the menu of applications beside the dock, level with the button. 29/11/2026, on the owner's word and by the log, on the screen where nothing takes space along the top.
- [ ] The same on a screen where a panel takes space along the top. In doubt: the menu may be out of line by the panel's depth.
- [x] A dock on the right edge: drawn down the edge, its right click menu to its left and level with the icon clicked, the menu of applications opened from its start button to its left. 29/11/2026, on the owner's word for the look; by the log for the two menus (the right click menu 164 pixels across a surface 390 wide, which is just left of the strip, and at the click's height).
- [ ] Left click starts or raises the application clicked, on a side dock. A left click writes nothing to the log.
- [ ] Dragging an icon up or down a side dock to reorder it.
- [ ] Zoom and swing on a side dock, and each of the five swing sides as seen on the screen.
- [ ] A hiding dock on a side edge: slides off its edge and comes back from the strip at that edge.
- [ ] The "Along the edge" slider on a side dock moves it up and down and says "Top end" and "Bottom end". 29/11/2026: the owner moved a side dock's position to 2, near the top end, and the dock ran there without complaint; the words on the slider have not been confirmed.
- [ ] The clock and its panel on a side dock.
- [ ] A side dock beside a dock along the bottom or top: which gives way at the corner. In the test the side strip stopped at the bottom strip.
- [ ] Two docks on one side edge, set apart with the slider.
- [ ] Defaults on a side dock leaves it on its edge and puts back the rest.
- [ ] A dock with more applications than fit down the side at full size.
- [ ] Top and bottom docks are as they were in 3.1.0, by a person on a list. 29/11/2026: looked right to the owner; the log clean.

## Clock

- [x] The face in a test window at 16, 32, 48, 96 and 256 pixels and five times of day: approved. 28/11/2026, by the owner.
- [x] "Show a clock" puts a clock on the dock with the right time. 28/11/2026, on the owner's word; switched on in the settings file with the owner's leave.
- [x] It grows and swings with its neighbours. 28/11/2026, on the owner's word.
- [x] The applications beside it answer to the right left and right clicks. 28/11/2026, on the owner's word.
- [x] "Clock at:" the left end puts it after the start button, which still shows. 28/11/2026, on the owner's word; the settings file showed the place changed.
- [x] A right click on the clock gives the dock's own menu, Settings and Quit only. 28/11/2026, on the owner's word.
- [x] A click opens the panel with the time and the date; a second click closes it. 28/11/2026, on the owner's word; the log shows it opened and closed twice.
- [ ] The panel for a clock at the right end, and on a bottom dock, stays on the screen.
- [ ] The panel closes on a click elsewhere and when the pointer leaves the dock.
- [ ] The minute hand steps on as the minute turns, watched.
- [ ] The clock with the start button switched off, at the left end and at the right.
- [ ] Reordering by drag cannot carry an icon past the clock at either end.
- [ ] A drag from another program never opens its gap outside the clock.
- [ ] A dock without a clock is as it was in 3.0.1.
- [ ] Two docks, one with a clock and one without.
- [ ] After the machine has been asleep the clock is right within ten seconds. Not tried: it means putting the machine to sleep.
- [ ] A change of time zone while the dock runs. Not tried: it means changing system settings.
- [ ] The date changes at midnight in the panel.
- [ ] A screen reader reads the clock as "Clock" with the time, and the panel's two lines.

## Digital clock

- [ ] "The time in figures" shows the right time, and the short day and date under it.
- [ ] With the date unticked the time fills the tile.
- [ ] A twelve hour format, with AM or PM, fits the tile.
- [ ] It stays sharp as it grows under the pointer, and on a side dock it stands upright.

## Wide clock

- [x] The face reads at 32, 48 and 96 pixel icons, wide and upright, with and without the date. 1st December 2026, picture of the face drawn on its own.
- [ ] On the dock it spans exactly two icons and the gap, and grows with the zoom without leaving a gap or overlapping its neighbours.
- [ ] It hops once, not twice, as the pointer crosses it; the glow covers it all.
- [ ] Reordering and the drop gap never land inside it.
- [ ] On a side dock it is two icons tall and reads upright.

## Extra wide clock

- [x] The face reads at 32, 48 and 72 pixel icons, wide and upright, with and without the date and with AM or PM, and the digital and wide faces have no border. 1st December 2026, picture of the faces drawn on their own.
- [ ] On the dock it spans exactly three icons and the two gaps, and grows with the zoom without leaving a gap or overlapping its neighbours.
- [ ] It hops once, not three times, as the pointer crosses it; the glow covers it all.
- [ ] Reordering and the drop gap never land inside it.
- [ ] On a side dock it is three icons tall and reads upright.

## Stay behind windows

- [ ] A window dragged over the dock is drawn over it.
- [ ] Moving the pointer onto a visible part of the dock brings it to the front; icons grow over the window.
- [ ] A menu or panel opened from it shows in front, and the dock stays in front while it is open.
- [ ] Moving away, the dock goes back behind after a moment, without flickering as the pointer brushes its edge.
- [ ] Windows still use the whole screen: nothing is reserved.
- [x] The dock starts behind windows and rises when its menu opens. 1st December 2026, throwaway dock with the protocol log: the layer was set to the top when the menu opened.

## Tray icon

- [x] The icon registers in the system tray as "Wobbledock". 1st December 2026, throwaway dock, read from the tray's list on the bus.
- [ ] It shows the Wobbledock icon, and its tooltip says what the clicks do.
- [ ] A click opens the settings; with the window open, a click brings it forward.
- [ ] A middle click hides every dock, and a second brings them back as they were.
- [ ] The menu: Settings, Add a dock, Hide the docks or Show the docks to match, Quit Wobbledock.
- [ ] Unticking "Show an icon in the system tray" takes it away at once, and ticking brings it back.

## Plasma's panel

- [ ] Ticking the box moves the panel with the task manager to the top edge, autohiding, 20 pixels thick.
- [ ] "Hide the panel on:" is greyed out until the box is ticked. With it ticked, each of the four edges moves the panel there at once, autohiding and 20 pixels thick, on the left and right edges too.
- [ ] After changing the edge, quitting or unticking the box still puts the panel back as it was before it was first moved.
- [ ] `plasmaPanelEdge` changed in the settings file while running moves the panel and the box follows.
- [ ] Unticking puts back its edge, hiding and thickness as they were.
- [ ] Quit Wobbledock from the tray or the dock's menu puts it back.
- [ ] Logging out and in with the box ticked: the panel stays out of the way, and quitting afterwards still puts it back as it was before.
- [ ] Plasma restarted while ticked: the panel is moved out of the way again.

## Dock flash from Settings

- [ ] With two docks, opening Settings from a dock flashes that dock's outline three times.
- [ ] Switching dock in the box flashes the newly chosen dock, not the old one.
- [ ] Adding a dock flashes the new dock.
- [ ] With one dock nothing flashes.
- [ ] With the desktop's animations off the outline shows steadily for about a second and a half and does not flash.
- [ ] An autohiding dock comes into view and the flash is seen.

## Show desktop

- [ ] A click shows the desktop; a second brings the windows back.
- [ ] The mark shows while the desktop is showing, also when shown by Plasma's own shortcut.
- [ ] At the left end it sits next to the start button; at the right end it is last.

## System tray

- [ ] The same items show as in Plasma's own tray, less the ones Plasma tucks away. 30th November 2026: nine of eleven items were Active on this machine, and the dock registered as a host; the icons themselves have not been looked at.
- [ ] Left click opens each program, or its menu for a program that only offers a menu.
- [ ] Right click opens the menu; entries work; a submenu opens with Back. 30th November 2026: two real menus were read correctly by a scratch probe using the dock's parsing; nothing was clicked.
- [ ] Greyed out entries cannot be chosen; ticks and radio marks show.
- [ ] The wheel on a volume icon changes the volume.
- [ ] An icon whose picture changes (a download, an unread count) updates on the dock.
- [ ] A program that quits takes its icon off the dock; one that starts adds it.
- [ ] Killing and restarting Plasma's tray watcher brings the tray back.
- [ ] A program that wants an activation token brings its window forward on a click.
- [ ] Two docks with a tray show the same items, and the host is registered once.

## Status icons in the tray

- [x] Network, volume, Bluetooth and battery show on Plasma with the right icons. 16/12/2026, throwaway dock, screenshot.
- [x] A press on the network icon opens Plasma's window; a press on the volume swaps to that one; a second press closes it. 16/12/2026, pressed through the accessibility interface.
- [x] The devices icon comes and goes with a USB stick, and the others follow a change of signal, charge and connection. 16/12/2026, stand-in services on a private bus, not real hardware.
- [ ] The same with a real USB stick, and it can be ejected from the window.
- [ ] The wheel over the volume changes it and a middle click mutes it, with a real mouse. 16/12/2026: the code was driven directly against a stand-in for `pactl` only.
- [ ] A right click opens the right page of System Settings for each icon.
- [ ] Unticking the box in Docklets takes the icons away at once, and ticking it brings them back.

## Notifications bell

- [x] Plasma passes each notification to the dock as a watcher. 30th November 2026, bus monitor: a test notification reached the dock's watcher object from Plasma's notification server.
- [ ] The count goes up with each notification and clears when the list is opened.
- [ ] The list shows the program, time, heading and text, newest first.
- [ ] Clicking a notification that has a default action brings its program forward.
- [ ] Clear empties the list.
- [ ] Do not disturb holds popups back, the bell's picture changes, and switching it off lets them through.
- [ ] Do not disturb switched on in Plasma's own tray shows on the bell with the note.
- [ ] Quitting the dock with do not disturb on lets Plasma show popups again.
- [ ] Restarting Plasma keeps the bell working.

## Settings window sections

- [x] Each of the five sections fits an 860 by 900 window without scrolling, and the window keeps one size from section to section. 1st December 2026, pictures of every section.
- [ ] At the narrowest window, 700 pixels, the docklets go one to a row and no words are cut off; the same at a larger system text size.
- [ ] The section list looks right in a dark colour scheme, and its pictures are the theme's own.
- [ ] Up and down arrows move through the section list, with an outline round the chosen one while it has the keyboard.
- [ ] Control and Page Down or Page Up, and Control and Tab, move between sections.
- [x] With one dock the dock chooser is hidden and Add a dock is at the foot of the list; with two the chooser and Remove this dock show at the top. 1st December 2026, pictures of both.
- [ ] Adding a second dock from the foot of the list, then removing it, brings the window back to the one dock layout.
- [x] Choosing another dock in the box moves the one window to its settings in place, on the same section. 1st December 2026, a test run that switched from dock 1 to dock 2 mid way and pictured both.
- [ ] Switching docks by the keyboard: the arrow keys in the closed box move dock by dock, and the keyboard stays on the box.
- [ ] Settings opened from the second dock's right click menu show the second dock, and an autohiding dock stays out while its settings are showing and not while another's are.
- [ ] Tab moves through the controls of the section showing only, and a control that takes the focus is scrolled into view on a short screen.
- [ ] A screen reader names the sections and reads the dock chooser's description.

## Glow and hop

- [ ] The glow follows the pointer from icon to icon, docklets and start button included.
- [ ] The glow swings and grows with its icon, and is not cut off at the icon's edge.
- [ ] The hop goes away from the screen edge on all four edges.
- [ ] A large icon (256 pixels under the pointer) hops without being cut off.
- [ ] No glow or hop during a drag, with a menu open, or while hidden.
- [ ] With desktop animations off, no hop, and the settings window says why.

## Icon

- [ ] The icon shows beside Wobbledock in the application menu.
- [ ] The icon shows in the settings window's title bar.
- [ ] The About section at the foot of the settings window shows the mark, the name and the right version.
- [ ] The README banner as GitHub shows it.

## Cinnamon on X11 (3.5.0)

Checked on Linux Mint 22.3, Cinnamon 6.6, two side by side screens, on Mesa's
software OpenGL because the NVIDIA driver needed a restart after an upgrade.

- [x] The dock starts, draws with a see through background, and shows pinned launchers and running applications with the desktop's icon theme. 02/12/2026, screenshot.
- [x] Bottom, top, left and right edges place the dock at that edge of its screen, turned on a side edge. 02/12/2026, screenshots and xwininfo.
- [x] Keep its own space sets a strut on the bottom, top and left edges, and refuses one on the right edge, where the second screen lies. 02/12/2026, xprop.
- [x] Only the dock takes clicks; the rest of its window lets them through, and zoomed icons are drawn whole. 02/12/2026, shape query.
- [x] Stay behind windows puts the dock behind normal windows and keeps it off the task bar. 02/12/2026, stacking order and xprop.
- [ ] Stay behind windows brings the dock to the front while it is used, and back behind after.
- [ ] Hide when not in use slides away and comes back when a real pointer rests on the edge.
- [x] The start menu opens above the dock, takes the keyboard, and search filters as typed. 02/12/2026, test click and screenshot.
- [ ] Escape and a click elsewhere close the start menu.
- [x] Each open window shows under the right application: Nemo, Brave, GNOME Terminal, Teams, Betterbird, WhatsApp and the rest of the seven open. 02/12/2026, row log.
- [x] Left click on a minimised application brings it forward; left click again minimises it. 02/12/2026, test clicks.
- [ ] Left click on a launcher with no window starts it.
- [ ] Middle click starts another instance; Close in the menu closes the windows.
- [ ] Drag an application in from Nemo or the menu to pin it.
- [x] Show desktop shows the desktop and puts the windows back. 02/12/2026, test clicks and xprop.
- [x] The system tray shows the tray items. 02/12/2026, screenshot.
- [ ] Two tray items showed a gear in place of their icon; find out whether Plasma shows them the same.
- [ ] Restart and Shut Down show Cinnamon's own confirmation, and Cancel cancels. To be checked by the owner only.
- [ ] Switching Cinnamon's animations off keeps the swing still.
- [ ] The program's own tray icon appears and its menu works.
- [x] On the NVIDIA driver after the restart, the dock starts, draws and quits cleanly, as a dock kept above with its strut. 02/12/2026, screenshot and xprop.
- [x] A first start with no settings file pins the file manager, the browser, GNOME Terminal and Cinnamon's settings, not Konsole and System Settings. 02/12/2026, screenshot.
- [ ] The rest of the lines above again on the NVIDIA driver, with a real pointer.
- [ ] Plasma on Wayland, first: the 3.5.0 Plasma build compiles, and the dock and the start menu come up as layer shell surfaces (anchored at the edge, keeping their space) while the settings window is an ordinary window (PLAN.md section 25.13).
- [ ] Plasma on Wayland: every check above this section, again, on the 3.5.0 Plasma build.

## Cinnamon's icons, bell and panel (after 3.6.4)

Checked on Linux Mint 22.3, Cinnamon 6.6, on the NVIDIA driver, with a test dock apart from the owner's.

- [x] The start button shows the Mint logo, and the network, volume and bell icons show. 30/12/2026, picture of the dock's window.
- [x] The bell counts new notifications and a click lists them. 30/12/2026, test click.
- [ ] The list no longer says "No notifications" above them, and Clear works, on a screen. The model was checked on its own on 30/12/2026.
- [x] Do not disturb follows and changes Cinnamon's own setting. 30/12/2026, through the model, not by a click.
- [ ] Choosing a notification opens the program that sent it.
- [x] The panel moves to the chosen edge, and comes back when the option is unticked and when the dock quits. 30/12/2026, by its settings.
- [ ] A click and a right click on each status icon open the right window, and the wheel changes the volume.
- [ ] USB, Bluetooth and battery icons, on a computer that has them.
- [ ] A screen reader's press on the bell opens its list. It did not on 30/12/2026, on a dock whose bell had not been clicked yet.
- [ ] Plasma on Wayland: icons, bell and panel as before.

## Menu size, dragging out and pictures (3.5.0)

None of this has been seen on a screen yet. It was written on 4th December 2026 on a machine where the program could not be linked, for want of the `qt6-base-private-dev` package; the unit tests pass and the QML compiles, and that is all that is known.

- [ ] Bottom dock: pulling the menu's top edge, right edge and top right corner changes its size smoothly, with no judder, and the pointer shows the resize shapes over them.
- [ ] The same on a top dock (bottom and right), a left dock (right and bottom) and a right dock (left and bottom).
- [ ] The size is still there when the menu is closed and opened again, and after the dock is restarted.
- [ ] A click beside the menu, on the clear part of its window, closes the menu and lands on the window underneath.
- [ ] Defaults puts the menu back to 640 by 480.
- [ ] Dragging an application from the menu onto the dock pins it where it is dropped, with the gap opening as for a drag from Dolphin, and the icon follows the pointer.
- [ ] The menu stays open after the drop, and still closes on a click elsewhere afterwards.
- [ ] Two applications dragged across one after the other, with no click in between, both pin.
- [ ] An application dragged from the menu and one pinned from its window's right click menu are the same item to the dock: a picture given to one shows on the other, and it is not pinned twice.
- [ ] With the start button far along the dock, towards the right end of the screen, the menu can be made narrower and then wider again.
- [ ] The file chooser for a picture does not stop the dock or the settings window answering while it is open.
- [ ] A plain click on an application still starts it, and a drag let go off the dock starts nothing and pins nothing.
- [ ] A drag from the menu onto a dock that hides when not in use.
- [ ] The wheel still scrolls the grid of applications.
- [ ] Right click on a pinned application: "Choose icon picture…" opens the desktop's file chooser, and the picture chosen replaces the icon at once. It grows, swings, hops and glows as an icon does.
- [ ] "Choose background picture…" puts the picture behind the icon with rounded corners, and the icon is drawn a little smaller on it.
- [ ] Both "Remove" entries appear only when there is something to remove, and remove it.
- [ ] The same on the start button, and on a dock on a side edge, where the pictures must stand upright.
- [ ] A picture whose file is then renamed: the item goes back to its ordinary look, with nothing in the log but one warning, and the picture returns when the file does.
- [ ] A very large photograph as a background does not stall the dock.
- [ ] Settings, Appearance, "Menu of applications": Choose picture puts it behind the menu, dimmed, inside the menu's rounded corners, and Remove picture takes it away.
- [ ] Names in the menu are readable over a bright picture.
- [ ] All of the above on Cinnamon on X11 with Qt 6.4, where the rounded corners are cut a different way.

## Updates

Tried on 1st December 2026 against a pretend release 9.9.9 served on this machine, with a harness driving the updater and no display: the zip update downloaded, checked, unpacked, kept `wobbledock.previous`, ran `install.sh` and started the new program; a wrong checksum, a new program that would not start, a zip with a `../` entry and a zip holding a link were each refused with the program left as it was, and a quit asked for during the install was held until it had finished. The `.deb` script's second checksum was tried as the user with a stand in for apt-get: a swapped file was refused. Redirects to hosts other than GitHub's are covered by unit tests only. GitHub's real answer for 3.3.1 was read as up to date.

- [ ] With the next real release, a zip install updates from the notification's Update now and comes back as the new version, with its settings and pinned applications as they were.
- [ ] A `.deb` install: Update now brings up the desktop's password prompt; cancelling it says nothing was installed; giving it installs and restarts the dock.
- [ ] The notification shows Update now, Release notes and Not this version, and each does what it says.
- [ ] Not this version stops the notification at the next start; Check now still shows the version.
- [ ] Unticking "Look for a new version once a day" stops the daily check.
- [ ] After an update with "Move Plasma's panel out of the way" ticked, the panel ends up moved, not left in its usual place.
