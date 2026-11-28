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
- [ ] Quit Wobbledock closes the dock.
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

## Icon

- [ ] The icon shows beside Wobbledock in the application menu.
- [ ] The icon shows in the settings window's title bar.
- [ ] The About section at the foot of the settings window shows the mark, the name and the right version.
- [ ] The README banner as GitHub shows it.
