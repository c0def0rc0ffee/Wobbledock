# Settings

Choose Settings from the dock's right click menu. Every change takes effect and is saved as you make it. Open settings file, at the foot of the window, opens the file itself.

The window has five sections, chosen from the list down its left side: Placement (screen, edge, place along it, distance from it, how the dock sits with windows and the waits for hiding, and, for every dock, starting at login, the tray icon and, on Plasma and Cinnamon, the desktop's own panel), Appearance (start button, icon size, background), Effects (zoom, swing, glow and hop), Docklets (clock, show desktop, system tray, notifications bell, and which running applications show) and About. Add a dock is at the foot of the list. Once there is more than one dock, the dock chooser and Remove this dock appear at the top; with one dock they are hidden, since there is nothing to choose or remove. Choosing another dock in the box shows its settings at once in the same window, on the same section: there is one settings window for every dock. So you can see which dock the settings are for, that dock flashes a blue outline three times when the window opens on it and whenever you switch to it. With the desktop's animations switched off it shows the outline steadily for a moment instead of flashing. Defaults, Open settings file and Close stay at the foot. With the list chosen, the up and down arrows move between sections; Control and Page Down or Page Up, or Control and Tab, do so from anywhere in the window.

The settings window is built to be worked from the keyboard alone once it is open, but that has not yet been checked by hand (see [MANUAL-CHECKS.md](MANUAL-CHECKS.md)).

## The settings file

The settings live in a plain text file, `~/.config/wobbledock/wobbledockrc`, in one group for each dock: `[Dock]` for the first, `[Dock2]` for the second, and so on (see "More than one dock" below). The dock writes it every time it starts, so a missing or out of range value is put right where you can see it.

Edits to the file are read while the dock runs, whether or not the settings window is open. This is covered by unit tests but not yet checked by hand.

| Key | Meaning | Range | Default |
|---|---|---|---|
| `launchers` | Pinned launchers, in dock order | | file manager, browser, Konsole, System Settings |
| `baseSize` | Icon size at rest, in pixels | 16 to 128 | 48 |
| `maxSize` | Icon size under the pointer, in pixels | `baseSize` to 256 | 96 |
| `spread` | How far from the pointer icons are still enlarged, in pixels | 20 to 600 | 150 |
| `startWithSession` | Keep an entry that starts the dock when you log in | `true` or `false` | `true` |
| `mode` | How the dock sits with windows | `reserve`, `front`, `autohide`, `behind` | `reserve` |
| `edge` | Which edge of the screen. On `left` or `right` the dock runs down the screen from the top | `bottom`, `top`, `left`, `right` | `bottom` |
| `position` | Where the dock sits along its edge, in per cent: 0 is the left end, 50 the middle, 100 the right end. On a side edge, the top end and the bottom end | 0 to 100, whole numbers | 50 |
| `edgeDistance` | How far the dock stands off its screen edge, in pixels. The gap under the dock counts as part of it: a pointer there keeps a hiding dock out, and a click there goes to the dock | 0 to 200, whole numbers | 6 |
| `showDelay` | With `mode=autohide`, how long the pointer must rest on the screen edge before the dock comes out, in milliseconds | 0 to 2000, whole numbers | 150 |
| `hideDelay` | With `mode=autohide`, how long the dock waits once it is out of use before it hides, in milliseconds | 100 to 5000, whole numbers | 600 |
| `screen` | Which screen, by the name the desktop gives it | a screen name, or empty | empty, the desktop's first screen |
| `zoom` | Icons grow under the pointer | yes or no | yes |
| `swing` | Icons swing as the pointer passes | yes or no | yes |
| `swingLean` | How far one push leans an icon, in degrees | 2 to 30 | 14 |
| `swingPeriod` | How long one full swing takes, in milliseconds | 300 to 2000 | 700 |
| `swingDamping` | How soon a swing settles; lower keeps going longer | 0.02 to 0.6 | 0.18 |
| `swingLimit` | The most an icon may ever lean, in degrees. Settings file only | `swingLean` to 45 | 16 |
| `swingFrom` | Which side of an icon stays put while it swings. `edge` is the side nearest the dock's screen edge, and follows the dock if it is moved | `edge`, `top`, `bottom`, `left`, `right` | `edge` |
| `backgroundOpacity` | How solid the strip behind the icons is, in per cent. At 0 it is not drawn. The icons are not affected | 0 to 100, whole numbers | 72 |
| `showStartButton` | A start button at the left end of the dock, or the top end on a side edge | yes or no | yes |
| `showClock` | A clock on the dock: a round face with an hour hand and a minute hand | yes or no | no |
| `clockPlace` | Which end of the dock the clock sits at. At the left end it comes after the start button. On a side edge `left` is the top end and `right` the bottom. Kept while the clock is off | `left`, `right` | `right` |
| `clockStyle` | How the clock is drawn: a face with hands, the time in figures, or the time and date in figures across two slots or, larger, across three | `analogue`, `digital`, `wide`, `extrawide` | `analogue` |
| `clockDate` | The day and date with the time on the digital and both wide clocks. Not used by the face with hands | yes or no | yes |
| `showDesktopButton` | A show desktop button | yes or no | no |
| `desktopPlace` | Which end of the dock the show desktop button sits at. Kept while the button is off | `left`, `right` | `right` |
| `showTray` | The system tray, one icon for each item | yes or no | no |
| `trayStatus` | The dock's own icons for the network, USB devices, volume, Bluetooth and battery, in the tray. Plasma and Cinnamon. Kept while the tray is off | yes or no | yes |
| `trayPlace` | Which end of the dock the tray sits at. Kept while the tray is off | `left`, `right` | `right` |
| `showNotifications` | A notifications bell | yes or no | no |
| `notificationsPlace` | Which end of the dock the bell sits at. Kept while the bell is off | `left`, `right` | `right` |
| `hoverGlow` | A glow round the icon under the pointer | yes or no | no |
| `hoverBounce` | An icon hops once as the pointer arrives on it | yes or no | no |
| `showRunning` | Which applications that are running but not pinned get an icon. Pinned ones always have one | yes for all of them, `screen` for those on the dock's own screen, no for none | yes for the first dock, `screen` for any other |
| `startMenuWidth` | How wide the menu of applications is, in pixels. Held to what the screen has room for when the menu opens | 440 to 2000 | 640 |
| `startMenuHeight` | How tall the menu of applications is, in pixels. Held in the same way | 300 to 1400 | 480 |
| `startMenuBackground` | A picture drawn behind the menu of applications, as a full path. Empty for the menu's own dark background | a path starting with `/` | empty |
| `itemIcons` | Dock items that show a picture of your own in place of their icon. See "Pictures of your own" below | a list of `key=/path` entries | empty |
| `itemBackgrounds` | Dock items that show a picture of your own behind their icon | a list of `key=/path` entries | empty |

## More than one dock

There can be several docks. Each has every setting above as its own, in a part of the file of its own: `[Dock]` for the first, `[Dock2]`, `[Dock3]` and so on for the rest. A part headed `[Docks]` lists the ones in use, in order:

```
[Docks]
inUse=Dock, Dock2
```

- A file with no `[Docks]` part means one dock, `[Dock]`, which is how every file was before there could be several.
- Docks are added with Add a dock, at the foot of the list of sections in the settings window, and removed with Remove this dock, at the top once there is more than one. Removing a dock takes it out of the list and leaves its part in the file, so adding a dock later brings it back as it was.
- Two docks on the same edge of the same screen both start in the middle, one over the other. Set them apart with `position`, the "Along the edge" slider. Nothing stops two docks being set to the same place.
- **Stacked docks move as one.** Docks on the same edge of the same screen that overlap along it, such as one set further from the edge than the other with "From the edge", count as one stack. Resting the pointer on the edge brings out every hidden dock of the stack; while the pointer is over any of them, or one of them has a menu open, all of them stay out; and they hide together. Each still uses its own two waits. A dock that does not hide (in any mode but "Hide when not in use") still counts: using it brings out the hiding docks stacked with it. Where two stacked docks are both showing, the one nearer the edge takes the pointer over its own area, and the farther one only beyond it, so neither can take the other's clicks. Docks side by side on one edge, not overlapping, stay apart as before.
- At 0 and 100 a dock stops short of the corner by the room its icons need to grow, so a zoomed icon is never cut off by the edge of the screen. If a dock is too wide to move at all, it stays in the middle whatever `position` says.
- `startWithSession` belongs to the program, not to a dock. It is kept in `[Dock]`, where it always was.
- The program's other settings, since 3.3.0, are in a part of their own, `[Program]`: `trayIcon` (`true` or `false`, `true` unless set) for its icon in the system tray, and `hidePlasmaPanel` (`true` or `false`, `false` unless set) for moving Plasma's panel out of the way, with `plasmaPanelEdge` (`top`, `bottom`, `left` or `right`, `top` unless set or for any other word) for the edge it hides on. Since 3.4.0 it also holds `checkForUpdates` (`true` or `false`, `true` unless set) and `skippedUpdate`, the version you said "Not this version" to; see "Updates" below. `plasmaPanelSaved` is the program's own record of what that panel was, to put it back; leave it alone.
- The first time a file from before several docks is opened, it is copied beside itself as `wobbledockrc.before-3.0.0`. That copy is made once and never written again.

## How values are read

- A number outside its range is pulled back into it. A value that is not a number becomes the default.
- A word that is not one of the choices becomes the default choice.
- `zoom`, `swing`, `showRunning`, `showStartButton`, `showClock`, `clockDate`, `showDesktopButton`, `showTray`, `trayStatus`, `showNotifications`, `hoverGlow` and `hoverBounce` accept `true`, `yes`, `on` and `1` for yes, and `false`, `no`, `off` and `0` for no, in any letter case. Anything else becomes the default.
- `startWithSession` is read more loosely: only `false`, `0` or an empty value switch it off. `no` and `off` count as on, so write `false`.
- Raising `swingLean` above `swingLimit` carries the limit up with it.
- A screen name that matches no connected screen is kept. The dock is designed to use the desktop's first screen until that screen is plugged in; this has not yet been checked by hand.

## Zoom and swing

Zoom and swing are independent: either, both or neither may be on. With zoom off the icons stay one size, and `maxSize` and `spread` are kept but not used.

Icons swing from the side nearest the dock's screen edge unless you choose another under "Icons swing from". Swinging from the left or the right side leans less than the other choices, most of all with large icons: an icon is never allowed to lean past the edge of the screen, and pivoted on its side it reaches further.

If animations are switched off for the whole desktop (System Settings, animation speed at Instant), the swing is meant not to run, whatever `swing` says, and your setting is kept for when they are switched back on. The settings window then greys out the swing switch and says why. Wobbledock reads this from Plasma's own settings when it starts and each time the settings window opens, so a change made while the dock runs is picked up the next time Settings is opened.

## Docks on the left and right edges

Choose Left or Right under "Screen edge" for a dock that runs down the side of the screen. The start button is at the top end, the applications follow, and the clock sits at whichever end it is set to. Icons grow towards the middle of the screen, and the menus, the clock's panel and the menu of applications open beside the dock.

- Every setting keeps its meaning along the dock. `position` 0 is the top end of the edge and 100 the bottom end. `clockPlace` `left` is the top end, after the start button, and `right` the bottom end. The settings window says "top end" and "bottom end" for a side dock.
- `swingFrom` is as you see it on the screen, whichever edge the dock is on: `left` is the icon's left side.
- A screen is less tall than it is wide, so a dock with many applications may have its icons made smaller to fit down a side where they fitted along the bottom.
- Where a dock on a side edge meets one along the bottom or the top that also keeps its own space, one of them stops at the other. In a test with strips it was the side one that stopped; with real docks this has not been checked.
- The menu of applications is placed level with the start button. On a screen where a panel takes space along the top this has not been checked, and the menu may sit out of line by the panel's depth.
- Going back to version 3.1.0 or earlier loses the setting: those versions read `left` and `right` as `bottom`, and write that back the first time they save.

What has and has not been tried by a person on side edges is listed in [MANUAL-CHECKS.md](MANUAL-CHECKS.md), under "Docks on the left and right edges".

## The clock

Tick "Show a clock" on the Docklets tab for a dock to have one. It takes a place on the dock like an icon, at the right end or, by "Clock at:", at the left end after the start button, and grows and swings with its neighbours. It shows the machine's own local time and moves once a minute. A click on it opens a small panel with the time in figures and the day and date, in the desktop's own format; a second click, a click elsewhere on the dock, or moving the pointer away for a few seconds closes it.

- No dock has a clock until you tick it, and the Defaults button leaves the clock as it is.
- After the machine has been asleep the clock is meant to catch up within ten seconds. That is how it is built; it has not been tested, since testing it means putting a machine to sleep.
- Whether the clock follows a change of time zone made while the dock is running has not been tested. If it shows the old zone's time, quit the dock and start it again.

### The digital clock

Choose "The time in figures" under "Clock shows:" for a clock that shows the time as numbers, in the desktop's own format, on a dark tile in the clock face's colours. "Show the day and date with the time" adds a short day and date beneath, such as "Mon 30", in the desktop's own language. It is laid out once and scaled as it grows under the pointer, so it costs no more than the face with hands. A click opens the same panel as the other clock.

### The wide clock

Choose "Wide time and date" for a clock as long as two icons and the gap between them, with the time large and the day, date and month under it, such as "Tue 1 Dec". The extra width keeps it readable with small icons. It takes two places on the dock, so each half grows with the zoom like its neighbours and the clock stretches with them. On a dock down the side of the screen it is two places tall instead, with the time, the day and the date stacked so each still reads across. "Show the day and date with the time" works for it as for the digital clock.

### The extra wide clock

Choose "Extra wide time and date" for the same clock across three icons and the gaps between them. The time is larger: it takes the full depth of the dock on the left, with the day over the date and month beside it on the right. Without the date the time has the whole tile. On a dock down the side of the screen it is three places tall, stacked as the wide clock is, with more room for each line.

## Docklets

On the Docklets tab a dock can have three more things beside its applications, each off until ticked, each with a box for which end it sits at. They are not applications: they cannot be dragged or pinned, and a right click on the button or the bell gives the dock's own menu.

The order is fixed. At the right end, from the applications outwards: the tray, the clock, the bell, the show desktop button. At the left end it is the mirror, after the start button: the show desktop button, the bell, the clock, the tray. So the tray always sits next to the applications and the show desktop button always at the very end. Defaults leaves all of them alone, as it does the clock.

All three were written for Plasma. Since 3.5.0, on Cinnamon on X11 the show desktop button and the tray work as well, and since the version after 3.6.4 so does the bell. On any other desktop the button does nothing and the tray and the bell stay empty, each saying so once in the log.

### Show desktop

A click moves every window aside to show the desktop; another brings them back. While the desktop is showing the button wears the active mark, so you can tell which way the next click goes. It asks KWin to do this, and shows KWin's own state, so it is right however the desktop was shown. On X11 without KWin, such as Cinnamon, it asks the window manager the standard X11 way and reads the state back the same way.

### The system tray

The icons programs put in the system tray, one on the dock for each, beside the applications, growing and swinging like them. The desktop's own panel keeps its tray too, on Plasma and on Cinnamon; the dock shows the same items.

- A left click opens the program, or its menu if that is all it offers. A middle click does the program's second action, if it has one. The wheel is passed to the item, which is how volume icons are turned up and down.
- A right click opens the item's menu, drawn inside the dock. A submenu opens in its place, with Back at the top.
- An item that says it has nothing to tell you just now (its status is "Passive") is left out, as Plasma's panel tucks such items away. There is no setting to show them yet.
- An item asking for attention wears the active mark and shows its attention picture if it has one.
- Not done: some programs ask for a token before they will bring their window to the front on Wayland. The dock does not give one, so with those programs a click may only make the window ask for attention. It has not been seen yet, and is in the backlog.

#### Network, USB, volume, Bluetooth and battery

Plasma's own icons for these are widgets inside its panel, not tray items, so no other tray can show them. On Plasma the dock draws its own, after the programs' items, with "Show status icons too" ticked under "Show the system tray". They are on unless you untick them.

- Each shows only when there is something to show: the devices icon while a USB stick, a card or a disc is in, Bluetooth when the computer has an adapter, the battery when it has one.
- On Cinnamon a left click opens Cinnamon's settings for the network, sound or power, the Bluetooth manager, or your files for USB. A right click opens the network connections editor, the disks tool or the volume control where they are installed. The rest of this list about Plasma's windows does not apply there.
- A left click opens Plasma's own widget for it in a window, and a second click closes it. Only one such window is open at a time, and KWin decides where it goes.
- A right click opens its page of System Settings.
- The wheel over the volume changes it by 5% a notch, up to 100%, and a middle click mutes it. Turning it up unmutes it.
- The battery wears the active mark at 10% or less while it is not charging.
- The volume icon needs `pactl`, from the `pulseaudio-utils` package. Without it there is no volume icon and the log says so once.
- A phone connected for its files does not bring up the devices icon.

### The notifications bell

A bell with a count in its corner of the notifications that have arrived since you last looked. A click opens a list of them, newest first, with the program, the time, the heading and the text. Opening the list clears the count.

- On Cinnamon the dock reads notifications from the session bus, using systemd's `busctl`, only while a dock has a bell. They are kept in memory, never written to a file, and forgotten when the bell is switched off or the dock stops. "Do not disturb" there is Cinnamon's own switch, so it stays as you leave it when the dock stops. Clicking a notification opens the program that sent it, where it says which that is, not the exact message.
- The bell sees only what arrives while the dock runs. It does not read Plasma's own history, and it keeps at most 50.
- Clicking a notification whose program is still waiting for an answer does what clicking it in Plasma's popup would, which usually brings the program forward.
- "Clear" forgets every notification the dock holds. It does not touch Plasma's own history.
- "Do not disturb" asks Plasma to hold notifications back until you switch it off, or until the dock stops. The bell's picture changes while it is on, and says so if it was switched on somewhere else.
- How it works, for anyone who needs to know: Plasma passes a copy of each notification to any program that registers to watch them. That was checked working on this machine on 30th November 2026 with Plasma 6.6. It is not a published interface, so a later Plasma could change it; the bell would then stay at nought and the rest of the dock carries on.

## Under the pointer

Two effects that follow the pointer, on the Effects tab, each off until ticked, for each dock:

- "Glow round the icon under the pointer" draws a soft blue halo round whichever icon the pointer is on, the start button and the docklets included. It moves with the icon as it grows and swings.
- "Make an icon hop as the pointer arrives on it" lifts each icon once, away from the screen edge, as the pointer arrives on it, and lets it land with two small bounces. A hop already under way finishes before another can start, so a pointer moving to and fro does not make it judder. If animations are switched off for the whole desktop the hop does not run, and the settings window says so.

Neither runs while you drag an icon, while a menu or a panel is open, or while the dock is hidden. Both work alongside the zoom and the swing.

## The four modes

- `reserve`, "Keep its own space": windows resize to leave room, and the dock is always visible.
- `front`, "Stay in front": windows use the whole screen, and the dock is always visible, drawn over them.
- `behind`, "Stay behind windows": windows use the whole screen and are drawn over the dock. The dock does not hide; where no window covers it, it shows, and a window that covers it hides it completely: move or minimise the window, or show the desktop, to reach it. While you use it (the pointer on it, one of its menus or panels open, the settings window on it, or a drag under way) it comes to the front, so growing icons and menus are not hidden, and it goes back behind a moment after you move away. A dock that hides is always in front when it shows, so this only applies to this mode.
- `autohide`, "Hide when not in use": windows use the whole screen. The dock slides off its edge when not in use and comes back when the pointer rests on that edge. "Wait before showing" and "Wait before hiding", under the four modes in the settings window, set how long each takes; they are greyed out in the other modes.

**Distance from the edge.** "From the edge", under "Where the dock sits", sets how far the dock stands off its screen edge, from touching it to 200 pixels. The gap between the dock and the edge counts as part of the dock, across the dock's own width: while the pointer is in it a hiding dock stays out, the icons grow as they do over the dock, and a click there goes to the dock rather than to a window behind it. A hidden dock still comes back from the screen edge itself, not from where it stood. With "Keep its own space" the space kept includes the gap.

**If an autohiding dock will not come back**, set `mode=reserve` in the settings file and save. It should reappear straight away.

## The menu's size

Open the menu of applications and pull the edge that faces away from the dock, or the corner, to make it wider or taller. Above a bottom dock those are the top and right edges; below a top dock, the bottom and right; beside a dock on the left, the right and bottom; beside one on the right, the left and bottom. The pointer changes shape over them. There is no way to change the size from the keyboard other than editing `startMenuWidth` and `startMenuHeight` in the settings file.

- The menu grows away from the dock and, along it, away from the start button as far as the edge of the screen. A size set larger than that in the settings file makes it slide back along the dock to stay on the screen.
- The size is kept for each dock, in `startMenuWidth` and `startMenuHeight`. On a screen too small for it the menu opens as large as fits, and the kept size is left alone.
- Not yet checked by hand on a screen, on Plasma or on Cinnamon: see `docs/MANUAL-CHECKS.md`.

## Dragging an application to the dock

Hold the button on an application in the menu and move: it comes away as a drag of its launcher file, and dropping it on the dock pins it where it is dropped, exactly as a launcher dragged from a file manager is. The menu stays open afterwards. Dropped anywhere else that takes a launcher file, such as the desktop, it is whatever that place makes of it; nothing is ever moved, only copied.

Because a press on an application may now be the start of a drag, holding the button on an application and pulling no longer scrolls the grid. The wheel and the arrow keys do, as before.

## Pictures of your own

Right click an application on the dock, or the start button, for "Choose icon picture…" and "Choose background picture…". The first shows your picture in place of the icon, whole and never stretched out of shape. The second puts your picture behind the icon as a tile with rounded corners, and the icon is then drawn a little smaller so the tile shows round it. An item can have either or both, and the same menu removes each. The picture behind the menu of applications is chosen under "Menu of applications" in Appearance, and is dimmed so that names can be read on it.

- Any kind of picture Qt can read on your machine will do: PNG, JPEG, SVG and usually WebP.
- A folder, a device or anything else that is not an ordinary file is never read as a picture.
- Only the path is kept, never a copy of the picture. If the file is moved, or is on a drive that is not there, the item looks as it would without it and the setting is kept for when the file comes back.
- A picture belongs to the application, by its launcher's name, on that dock. Unpinning the application keeps its pictures for if it is pinned again. A window that belongs to no installed application cannot have one. The clock, the tray's items and the other docklets cannot either.
- In the file each list holds one entry for each item: the item's key, `=`, and the picture's full path. The key is the launcher's address, such as `applications:org.kde.dolphin.desktop`, or `wobbledock:start` for the start button. An entry whose path does not start with `/`, a second entry for the same key, and anything past 500 entries are dropped when the file is read. Only a file on this machine is taken, never an address on the network.
- Defaults leaves every picture alone.

## Defaults

Defaults, in the settings window, puts back the sizes, the size of the menu of applications, the position along the edge, the distance from the edge, how long it waits before showing or hiding, the screen, the mode, the background, the start button, the showing of running applications, and the zoom and swing, with the side icons swing from. The glow and the hop go back to off. Your pinned applications, the clock and the other docklets, the screen edge the dock is on and every picture you have chosen are not changed. (Before 3.2.0, Defaults moved the dock to the bottom edge.)

## Starting at login

With `startWithSession` on, the dock keeps an entry in your autostart folder; switching it off marks that entry hidden rather than removing it. A dock started by `dev/run.sh` never writes that entry, whatever this setting says. A dock started from the application menu does.

## The tray icon

With "Show an icon in the system tray" ticked, under "The whole program, every dock" in Placement, Wobbledock puts its own icon in the system tray. A click opens the settings. A middle click hides every dock, and a second brings them back; nothing in the settings changes, and the docks come back as they were. A right click gives a menu: Settings, Add a dock, Hide the docks or Show the docks, and Quit Wobbledock. It is also a way to the settings when no dock can be reached, such as a dock that stays behind windows under a window that covers it. Untick it and the icon goes at once.

## Plasma's panel

On Cinnamon the same option moves the panel holding the window list and sets it to hide itself; its thickness is left alone. What it was is remembered in `cinnamonPanelSaved`. If another panel has taken its old edge meanwhile, it stays where it is.

Plasma's own panel and a dock on the same edge get in each other's way: an autohiding panel pops up over the dock whenever the pointer touches that edge. Tick "Move Plasma's panel out of the way while Wobbledock runs" and the panel with the task manager in it moves to an edge of its screen, hides itself and is made 20 pixels thick, the thinnest Plasma allows. "Hide the panel on:", beneath the box, chooses the edge: top, bottom, left or right, the top unless you choose another. It is greyed out until the box is ticked. Plasma has no setting that hides a panel completely, so this is as far out of the way as it goes.

- Before anything is changed, the panel's edge, hiding and thickness are written to the settings file. Quitting Wobbledock, or unticking the box, puts all three back.
- Wobbledock stopped without quitting, as at logging out, leaves the panel where it is, so it is already out of the way at the next login. If the box has been unticked by then, the next start puts it back.
- Only a panel holding a task manager is moved; any other panel is left alone. If the chosen edge of that screen already has a panel, the main panel stays on the edge it is on and only hides itself and gets thinner.
- Choosing another edge while the panel is moved takes it to the new edge at once. What is put back afterwards is still the panel as it was before it was first moved.
- A panel already 20 pixels thick or thinner keeps its thickness.
- Changes you make to the panel yourself while it is moved are undone when it is put back.
- Do not clear `plasmaPanelSaved` by hand while the panel is moved: Wobbledock would then take the moved panel as the original.
- If the settings file cannot be written, the panel is not moved at all, since there would be nowhere to remember it.
- Before removing Wobbledock, untick the box or quit it, so the panel is put back. If it is too late for that, set the panel's edge, hiding and size again in Plasma's own panel settings.
- A dock of your own on the chosen edge shares it with the moved panel, which pops up there when the pointer touches that edge. Choose an edge with no dock on it.

## Updates

Once a day while it runs, the first time a minute and a half after it starts, Wobbledock asks GitHub for its latest release. The request names the program and its version and nothing else; there is no account and nothing is kept about you. If a newer version is out, a notification says so, once each time the dock starts, with Update now, Release notes and Not this version. The same choices are in About in the settings window, with Check now, and the tray icon's menu gains an entry for it.

Untick "Look for a new version once a day", under Updates in About, and nothing is asked again until you tick it or press Check now. In the file this is `checkForUpdates` in `[Program]`.

What Update now does depends on how Wobbledock was installed:

- **From the release zip** (the program is in `~/.local/share/wobbledock/bin`): it downloads the zip and the release's `SHA256SUMS`, and goes no further unless the zip matches its checksum. It checks the list of files in the zip, refusing one that holds links or would unpack to more than 500 MB, before unpacking it into a folder of its own, then runs the new program with `--version` to prove it starts on your machine and is the version promised. Only then does it keep your present program beside the new one as `wobbledock.previous`, run the zip's own `install.sh` and restart the dock. No password is needed. If any step before `install.sh` fails, your program is as it was; at most `wobbledock.previous` has been refreshed with the same program. To go back, quit the dock, copy `wobbledock.previous` over `wobbledock` in that folder and start it again.
- **From the `.deb`** (the program is `/usr/bin/wobbledock`): it downloads the `.deb` and checks its checksum the same way, then, through the desktop's password prompt, copies it where only the system can write, checks the checksum again on that copy, and has the system's package tool install it. So nothing on your account can swap the file while the prompt is open. Cancel the prompt and nothing is installed. Then it restarts the dock.
- **Any other way**, a build from source included: nothing is changed. It only tells you a new version is out and offers the release page.

Quitting Wobbledock while an update is installing is held back until the install has finished, so it is never cut short; the settings window says so. Logging out is not held back.

Not this version stops the notification and the offer for that one version only; the next release is offered as usual. Check now shows a version you passed over, so you can still install it. To forget the choice, remove `skippedUpdate` from the file.

The checksum proves the file arrived whole. It comes from the same GitHub release as the file, so it does not prove who made it: the trust is in the download coming over HTTPS from the project's own GitHub releases. Wobbledock takes only a release whose files are listed under the project's own GitHub address, and follows a download on only to GitHub's own file servers. Releases are not signed, and the `--version` run proves only that the new program starts, not where it came from.

The update from the `.deb` has not yet been tried with a real release (see [MANUAL-CHECKS.md](MANUAL-CHECKS.md), "Updates").
