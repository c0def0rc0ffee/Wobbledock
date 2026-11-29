# Settings

Choose Settings from the dock's right click menu. Every change takes effect and is saved as you make it. Open settings file, at the foot of the window, opens the file itself.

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
| `mode` | How the dock sits with windows | `reserve`, `front`, `autohide` | `reserve` |
| `edge` | Which edge of the screen. On `left` or `right` the dock runs down the screen from the top | `bottom`, `top`, `left`, `right` | `bottom` |
| `position` | Where the dock sits along its edge, in per cent: 0 is the left end, 50 the middle, 100 the right end. On a side edge, the top end and the bottom end | 0 to 100, whole numbers | 50 |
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
| `showRunning` | Which applications that are running but not pinned get an icon. Pinned ones always have one | yes for all of them, `screen` for those on the dock's own screen, no for none | yes for the first dock, `screen` for any other |

## More than one dock

There can be several docks. Each has every setting above as its own, in a part of the file of its own: `[Dock]` for the first, `[Dock2]`, `[Dock3]` and so on for the rest. A part headed `[Docks]` lists the ones in use, in order:

```
[Docks]
inUse=Dock, Dock2
```

- A file with no `[Docks]` part means one dock, `[Dock]`, which is how every file was before there could be several.
- Docks are added and removed in the settings window, under "Docks". Removing a dock takes it out of the list and leaves its part in the file, so adding a dock later brings it back as it was.
- Two docks on the same edge of the same screen both start in the middle, one over the other. Set them apart with `position`, the "Along the edge" slider. Nothing stops two docks being set to the same place.
- At 0 and 100 a dock stops short of the corner by the room its icons need to grow, so a zoomed icon is never cut off by the edge of the screen. If a dock is too wide to move at all, it stays in the middle whatever `position` says.
- `startWithSession` belongs to the program, not to a dock. It is kept in `[Dock]`, where it always was.
- The first time a file from before several docks is opened, it is copied beside itself as `wobbledockrc.before-3.0.0`. That copy is made once and never written again.

## How values are read

- A number outside its range is pulled back into it. A value that is not a number becomes the default.
- A word that is not one of the choices becomes the default choice.
- `zoom`, `swing`, `showRunning`, `showStartButton` and `showClock` accept `true`, `yes`, `on` and `1` for yes, and `false`, `no`, `off` and `0` for no, in any letter case. Anything else becomes the default.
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

Tick "Show a clock" under Appearance for a dock to have one. It takes a place on the dock like an icon, at the right end or, by "Clock at:", at the left end after the start button, and grows and swings with its neighbours. It shows the machine's own local time and moves once a minute. A click on it opens a small panel with the time in figures and the day and date, in the desktop's own format; a second click, a click elsewhere on the dock, or moving the pointer away for a few seconds closes it.

- No dock has a clock until you tick it, and the Defaults button leaves the clock as it is.
- After the machine has been asleep the clock is meant to catch up within ten seconds. That is how it is built; it has not been tested, since testing it means putting a machine to sleep.
- Whether the clock follows a change of time zone made while the dock is running has not been tested. If it shows the old zone's time, quit the dock and start it again.

## The three modes

- `reserve`, "Keep its own space": windows resize to leave room, and the dock is always visible.
- `front`, "Stay in front": windows use the whole screen, and the dock is always visible, drawn over them.
- `autohide`, "Hide when not in use": windows use the whole screen. The dock slides off its edge when not in use and comes back when the pointer rests on that edge.

**If an autohiding dock will not come back**, set `mode=reserve` in the settings file and save. It should reappear straight away.

## Defaults

Defaults, in the settings window, puts back the sizes, the position along the edge, the screen, the mode, the background, the start button, the showing of running applications, and the zoom and swing, with the side icons swing from. Your pinned applications, the clock and the screen edge the dock is on are not changed. (Before 3.2.0, Defaults moved the dock to the bottom edge.)

## Starting at login

With `startWithSession` on, the dock keeps an entry in your autostart folder; switching it off marks that entry hidden rather than removing it. A dock started by `dev/run.sh` never writes that entry, whatever this setting says. A dock started from the application menu does.
