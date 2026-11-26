# Changelog

One line per build, newest first. Dates are day, month, year.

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
