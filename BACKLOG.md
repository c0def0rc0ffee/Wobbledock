# Wobbledock backlog

**Do not build anything on this list without asking.** These are ideas parked for
later. Order is not priority.

## Dock behaviour

- Hide only when a window overlaps the dock. (Plain autohide already exists.)
- (Done: docks on the left and right screen edges.)
- (Done: more than one dock, added and removed in the settings window, each on the screen and edge of its choice.)
- (Done: where a dock sits along its edge, so that two docks can share one.)
- Keeping two docks on one edge from being set on top of each other. They overlap if their positions are the same.
- The start menu of a dock that sits beside a shallower dock holding the reserved space on the same edge can open over its own dock by the difference in depth. Needs two docks on one edge, set differently and of unequal size.
- Names for docks.
- Separators and spacers between icons.
- (Done: an application can be dragged onto the dock to pin it.) Dragging a file or a folder in is not done.
- (Done: a start button that opens a menu of applications, worked by pointer.)
- (Done: type to search, and arrow keys, Enter and Tab, in the menu of applications.)
- (Done: Restart and Shut Down in the menu, through the desktop's own confirmation screen.) Sleep and the session choices are not done.
- The menu of applications: favourites, meaning the applications pinned on the dock.
- The menu of applications: a right click on an application to pin it to the dock.
- (Done: drag an application from the menu of applications onto the dock to pin it; the menu's size can be changed; pictures of your own for dock items and behind the menu.)
- Pictures of your own for the docklets (show desktop button, notifications bell). Only applications and the start button can have them so far.
- A way to open the menu of applications from the keyboard.
- The menu of applications and the dock's own menu: text and sizes that follow the system's font size.
- A way to pin an application without dragging, for someone who cannot drag.
- Drop a file on an icon to open it with that application.
- Folders and stacks that fan out.

## Appearance

- Skins: a documented, original skin format for the dock background and indicators.
- Follow the Plasma colour scheme and blur.
- Icon reflections, bounce on launch, attention animation. (Done in 3.3.0: a glow and a hop under the pointer.)
- Labels above the icon under the pointer.

## Windows

- Window previews on hover.
- A list of windows when an application has several.
- Badges (unread counts) and progress on icons.
- Per virtual desktop and per activity filtering.

## Docklets

- (Done: a clock, with a face or in figures.)
- (Done: a show desktop button, the system tray and a notifications bell, 3.3.0.)
- Calendar, weather, battery, bin, system monitor.
- (Done: battery, network, volume, USB devices and Bluetooth, as icons in the tray, on Plasma.)
- The status icons: Cinnamon, where a click needs something other than Plasma's widgets to open.
- The status icons: a phone connected for its files, which is not a drive to UDisks.
- The system tray: the XDG activation token some programs need before they will bring their window forward on Wayland.
- The system tray: the older org.freedesktop.StatusNotifierWatcher name, for desktops other than Plasma.
- The system tray: a setting to show Passive items as well.
- The notifications bell: Plasma's own history, not only what arrived while the dock ran.
- A documented way to add third party docklets.

## Tabbed docks

- A tabbed dock holding groups of shortcuts, files and docklets.

## Application

- (Done: the settings window now exists.)
- Starting Wobbledock a second time opens the settings window. This is also the only way someone who cannot use a pointer could reach the settings, since the dock itself is pointer only.
- Working the dock itself from the keyboard.
- A setting for the autohide delays. Built in 3.6.0: `showDelay` and `hideDelay`.
- Translations.
- Package formats other than `.deb`.
- (Done in 3.5.0: X11 sessions, on Cinnamon. Plasma's own X11 session is untested.)
- Other Wayland desktops that offer layer shell and a window list.
