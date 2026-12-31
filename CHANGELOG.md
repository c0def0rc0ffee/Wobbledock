# Changelog

One line per build, newest first. Dates are day, month, year.

## Not yet given a version

- On Cinnamon the start button has a picture: the Mint logo, or the theme's own menu icon where there is none. It had asked for a Plasma icon that other themes lack and shown a plain gear instead.
- On Cinnamon the system tray has the network, USB devices, volume, Bluetooth and battery, as on Plasma. A click opens Cinnamon's settings for it, or your files for USB. The wheel and a middle click work the volume.
- On Cinnamon the notifications bell works, with its list and Cinnamon's own do not disturb switch. It reads notifications as they arrive while the bell is on, and keeps them in memory only. Choosing one opens the program that sent it.
- On Cinnamon the panel can be moved out of the way while the dock runs, and is put back when it quits.
- The bell's list no longer says there are no notifications when there are, and its Clear button can be pressed.
- "Quit Wobbledock", in the dock's menu and the tray icon's menu, now asks "Are you sure?" first. Cancel is the button Enter and Escape press, so a slip on Quit no longer closes the docks.
- A notification with an unusual icon, such as a pipe in place of a picture or a name thousands of characters long, no longer holds the dock up.

## 3.6.4, 30/12/2026

- "Move Plasma's panel out of the way" has a choice of edge: "Hide the panel on:", beneath it in Placement, sends the panel to the top, bottom, left or right edge of its screen. The top unless you choose another, as before. Changing it while the panel is moved takes the panel to the new edge at once.

## 3.6.3, 16/12/2026

- The system tray now has the network, USB devices, volume, Bluetooth and battery on Plasma. Plasma keeps these inside its own panel, so the dock draws its own: a click opens Plasma's window for it, a right click its settings, and the wheel over the volume changes it. "Show status icons too", under "Show the system tray" in Docklets, switches them off.

## 3.6.2, 15/12/2026

- The menu of applications no longer fills with placeholder icons for applications whose icons are installed. Icons were looked up on drawing threads, where Plasma's icon loader answers at random that there is no such icon; they are now looked up on the main thread. The dock's own icons and the notifications list had the same fault and are fixed with it.

## 3.6.1, 10/12/2026

- Docks stacked on one edge, one further out than the other, now come out and hide together. Before, only the dock nearest the edge came out.

## 3.6.0, 10/12/2026

- A dock can stand off its screen edge by up to 200 pixels: "From the edge" in Placement. The gap counts as part of the dock, so a hiding dock stays out while the pointer is in it. "Hide when not in use" has two new settings, how long to wait before the dock comes out and before it hides.

## 3.5.0, 02/12/2026

- Wobbledock also runs on Cinnamon on X11, as on Linux Mint 22, from the same source: a dock on any edge, zoom and swing, pinned launchers and running applications, click to raise and minimise, the start button's menu with search, the clock, show desktop, the system tray and the settings window. Keep its own space, stay in front and stay behind windows place the dock as they should, with one limit: a dock can only keep space of its own on an edge that no other screen touches, and the settings window says so. Starting applications, reordering, pinning by drop, hiding when not in use and the rest are listed in the manual checks still to be made on Cinnamon.
- On Cinnamon the notifications bell is not available, because Cinnamon gives no way to watch its notifications, and the option to move Plasma's panel is not offered. The settings window says both.
- The glow round an icon looks a little different on Qt 6.4, which Mint has: a soft halo without the brightening.
- The menu of applications can be made wider and taller: pull the edge or the corner that faces away from the dock. Each dock remembers its menu's size, and Defaults puts it back.
- An application can be dragged out of the menu of applications and dropped on the dock to pin it there. The menu stays open, so several can be taken across. The grid is no longer scrolled by holding the button on an application and pulling; the wheel and the keys scroll it as before.
- A dock item can have a picture of your own in place of its icon, a picture of your own behind it, or both: right click an application on the dock, or the start button, and choose "Choose icon picture…" or "Choose background picture…". The same menu removes them.
- The menu of applications can have a picture of your own behind it: "Menu of applications" in Appearance in the settings window. The picture is dimmed so that names stay readable.
- Releases come in two kinds: the Plasma kind as before, and an X11 kind with "x11" in its file names, built on Mint. The updater only offers a copy the files of its own kind.

## 3.4.0, 01/12/2026

- Wobbledock looks once a day for a new release on GitHub and offers it in a notification, in About in the settings window and in the tray icon's menu. Update now installs it and restarts the dock: from the release zip with no password, or from the `.deb` through the desktop's password prompt. Every download is checked against the release's checksums first, and a copy installed any other way is only told. "Look for a new version once a day", under Updates in About, switches it off.

## 3.3.1, 01/12/2026

- The first published release: a `.deb`, a zip of the program with its install script, and a source zip, on the GitHub Releases page.
- The README shows the dock moving: zoom and swing, swing then bounce, a dock on a side edge, hiding when not in use, and the clock and notifications bell.
- `dev/demo-dock.sh` runs a demo dock pinned with well known applications, kept apart from your own settings, for recording; `dev/make-gifs.sh` turns the recordings into GIFs. `docs/SCREENSHOTS.md` has the shot list.

## 3.3.0, 30/11/2026

- The clock can show the time in figures instead of a face with hands, with the day and date underneath if you like. "Clock shows:" on the Docklets tab.
- Three new docklets, each switched on on the Docklets tab of a dock's settings and placed at either end: a show desktop button, the system tray, and a notifications bell.
- The system tray puts each tray icon on the dock beside your applications, growing and swinging like them. Click to open the program, right click for its menu, scroll for volume and the like.
- The notifications bell counts the notifications that arrive while the dock runs. Click it for the list, a Clear button and a do not disturb switch.
- A third clock style, "Wide time and date": the time and date across the room of two icons, readable even with small icons.
- A fourth clock style, "Extra wide time and date": the same across the room of three icons, with the time larger and the date beside it. The digital and wide clocks no longer have an orange border.
- Wobbledock's own icon in the system tray: a click for the settings, a middle click to hide or show every dock, and a right click for a menu with Settings, Add a dock and Quit. On unless switched off, under "The whole program, every dock" in Placement.
- An option to move Plasma's panel out of the way while Wobbledock runs: the panel with the task manager goes to the top edge, hides itself and is made 20 pixels thick. Its edge, hiding and thickness are remembered and put back when you quit Wobbledock or switch the option off.
- A fourth way for a dock to sit with windows, "Stay behind windows": windows are drawn over it, and it comes to the front only while you use it. Under Placement, "With windows".
- With more than one dock, the dock the settings window is showing flashes a blue outline three times when the window opens on it and when you switch to it, so you can see which it is. With the desktop's animations off it shows steadily instead.
- Which running applications show is now on the Docklets tab of the settings window.
- Two effects under the pointer, on the Effects tab: a soft glow round the icon the pointer is on, and a single hop as the pointer arrives on an icon. Both are off until you switch them on, and Defaults switches them off again.
- The settings window is in five sections, Placement, Appearance, Effects, Docklets and About, chosen from a list with pictures down its left side, so nothing needs scrolling and the window keeps one size. Defaults and Close stay at the foot. With more than one dock, choosing another in the box at the top shows its settings at once in the same window, on the same section; with one dock the box is hidden and Add a dock is at the foot of the list. Icon size is now under Appearance, and zoom, swing, glow and hop are together under Effects. Control and Page Down or Page Up move between sections.

## 3.2.0, 29/11/2026

- Docks on the left and right edges of the screen. "Screen edge" in a dock's settings now offers Bottom, Top, Left and Right. A dock on a side edge runs down the screen with the start button at the top, and does what any dock does: icons grow and swing, menus open beside it, it keeps its own space, stays in front or hides, and sits anywhere along its edge.
- The Defaults button no longer moves a dock to the bottom edge. It leaves the dock on whichever edge it is on, and still puts back its position along that edge.
- Going back to 3.1.0 or earlier loses a left or right setting: those versions read it as bottom.

## 3.1.0, 28/11/2026

- A clock for any dock: a round face with an hour hand and a minute hand, in the dock's own colours. Tick "Show a clock" under Appearance in a dock's settings. No dock has one until you do.
- "Clock at:" puts it at the right end of the dock or at the left end, after the start button. It grows under the pointer and swings like the icons beside it.
- Click the clock for a small panel with the time in figures and the day and date. Click again, click elsewhere on the dock or move away for a few seconds to close it.

## 3.0.1, 28/11/2026

- A slider for each dock, "Along the edge", under "Where the dock sits" in the settings window: from the left end of the edge to the right end, in the middle unless moved. Two docks on one edge can now be set side by side.
- At either end a dock stops short of the corner by the room its icons need to grow, so no icon is cut off by the edge of the screen. With zoom off it goes almost into the corner.
- The label for the bottom or top choice in the settings window is now "Screen edge".

## 3.0.0, 28/11/2026

- More than one dock. Add and remove docks under "Docks" in the settings window. Each dock has its own edge, screen, size, zoom, swing, background, pinned applications and start button.
- Removing a dock keeps its settings and pinned applications; adding a dock brings it back as it was.
- Running applications that are not pinned are now a choice of three for each dock: show all, show those on the dock's own screen, or show none. A new dock starts on "this screen".
- Your existing dock is the first dock and is unchanged. The first time this version opens your settings file it copies it beside itself as `wobbledockrc.before-3.0.0`.
- A choice, for each dock, of which side of an icon stays put while it swings: the screen edge as before, or the top, bottom, left or right. Under Swing in the settings window.
- Docks that share an edge of a screen both sit in the middle of it for now. A setting for where a dock sits along its edge is to follow.

## 2.3.0, 28/11/2026

- Type to search in the menu of applications. Start typing with the menu open and it lists what matches, best first. It looks at names, at what kind of application something is, and at its keywords, so "browser" finds your browser whatever it is called.
- The menu can be worked from the keyboard: arrow keys move, Tab goes between the groups and the applications, Enter starts, and Escape clears a search and then closes the menu.
- Restart and Shut Down buttons at the foot of the menu. Each asks the desktop to show its own confirmation screen, where you confirm or cancel; the dock does nothing to the machine itself.

## 2.2.0, 28/11/2026

- A start button at the left end of the dock. It opens a menu of every installed application, in the same groups as the desktop's own menu. Click an application to start it.
- The menu closes when you click the button again, click anywhere else, or press Escape.
- The button is on after an update. To remove it, untick "Show the start button" under Appearance in Settings.
- The menu is worked by pointer in this version. Search and arrow keys are to follow.

## 2.1.0, 27/11/2026

- Drag an application onto the dock to pin it. The icons part to show where it will land, and it lands there. An application already on the dock moves to the new place. An autohiding dock comes out for the drag and stays while it is held.
- Only installed applications can be pinned this way. A launcher on the Desktop counts when it stands for an installed application. Anything else is refused, and the desktop shows its no entry pointer.
- A Background setting: how solid the strip behind the icons is, from nothing to solid.
- A setting to show only pinned applications, leaving out those that are running but not pinned.

## 2.0.2, 26/11/2026

- The licence text now travels with the program: `LICENSE` in the zip, and a copyright file in the `.deb`.
- A shorter README, with the settings reference and the build steps moved to their own pages under `docs/`.

## 2.0.1, 26/11/2026

- Licensed under the GNU General Public License, version 3. The text is in `LICENSE` in the source.

## 2.0.0, 26/11/2026

- The product is renamed Wobbledock. The program, its launcher entry, icon, settings folder and packages all carry the new name. Settings from the old name are copied across the first time it runs.
- An application icon: a ring of orange dots that swell towards the top, like icons under the pointer, around an orange dot on a black disc. It shows in the application menu, in the settings window's title bar and in a new About section at the foot of the settings window, with the version.
- A banner at the top of the README.

Versions 1.2.0 and earlier were released under the name TuxDock.

## 1.2.0, 26/11/2026

- Icons swing as the pointer passes over them, like a pendulum that settles. On by default. It does not run when animations are switched off for the desktop.
- Zoom and swing can each be switched on or off, and the swing's lean, speed and settling adjusted, in the settings window or the settings file.
- A swing fades out within six seconds of its last push, however it is set.
- A zip and a `.deb`, both unsigned, built on Kubuntu 26.04 for machines with the same Qt and Plasma versions.

## 1.1.0, 26/11/2026

- Settings window, opened from the dock's right click menu, in place of editing the settings file by hand. The file still works and can be opened from the window.
- Three ways of sitting with windows: keep its own space, stay in front, or hide when not in use.
- The dock can be placed on the top or the bottom edge, and on a screen of your choosing.
- A zip and a `.deb`, both unsigned, built on Kubuntu 26.04 for machines with the same Qt and Plasma versions.

## 1.0.1, 26/11/2026

- First packaged build. A zip with the compiled program and a per user install script, and a `.deb`, both unsigned and both built on Kubuntu 26.04 for machines with the same Qt and Plasma versions.
- First milestone: a zooming dock on the bottom edge of Plasma's first screen, with pinned launchers, running marks, click to start or focus or minimise, drag to reorder, a right click menu, a settings file read live, and one dock per session.
