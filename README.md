<p align="center"><img src="data/icons/wobbledock-banner.svg" width="100%" alt="Wobbledock banner: the Wobbledock mark, a ring of orange dots around an orange dot on a black disc, beside the name Wobbledock and the line An animated application dock for KDE Plasma"></p>

<p align="center"><a href="#quick-start">Quick start</a> · <a href="#features">Features</a> · <a href="docs/SETTINGS.md">Settings</a> · <a href="docs/BUILDING.md">Building</a> · <a href="CHANGELOG.md">Changelog</a> · <a href="BACKLOG.md">Backlog</a></p>

Wobbledock is a dock for KDE Plasma 6 on Wayland whose icons grow and swing under the pointer, for people who want an animated launcher and window list in place of a plain Plasma panel.

Status: version 3.2.0, early. There is no release or package yet; you build it from source.

<!-- Hero image: a short recording of the dock on the desktop goes here. -->

## Quick start

You need a KDE Plasma 6 Wayland session and Qt 6.8 or newer.

```bash
sudo bash dev/install-build-deps.sh
dev/run.sh
```

- The first line installs the build tools. It is for Ubuntu or Kubuntu only; on other distributions install the equivalents listed in [docs/BUILDING.md](docs/BUILDING.md).
- `dev/run.sh` needs no root. It builds outside the project folder, runs the tests, copies the program under your data folder, installs a launcher entry and the icon for your user, then starts the dock.
- `dev/run.sh` does not register the dock to start at login. Starting it later from the application menu does register it; switch "Start when I log in" off in Settings to stop that.
- Without the launcher entry the dock shows launchers only, not running applications.
- `dev/build.sh` builds and runs the tests without starting the dock.

## Features

- Icons grow under the pointer.
- Icons swing as the pointer passes, like a pendulum that settles, from whichever side you choose.
- A start button that opens a menu of every installed application, by group, with type to search and Restart and Shut Down.
- Pinned launchers, and marks for running applications.
- Drag an application in from the application menu or the file manager to pin it where you drop it.
- Drag an icon to reorder.
- A right click menu and a settings window.
- A clock for any dock: a round face with an hour and a minute hand, at either end. Click it for the date.
- Any edge of the screen of your choice, bottom, top, left or right, anywhere along it. A dock on a side edge runs down the screen.
- More than one dock, each with its own settings and its own pinned applications.
- Three ways of sitting with windows: keep its own space, stay in front, or hide when not in use.
- A background as solid or as faint as you like, and a choice of showing every running application or only the pinned ones.

## Using it

- Left click an icon to start the application, bring it forward, or minimise it when it is already at the front. Middle click starts another instance.
- Right click an icon to pin or unpin it, start another instance or close it. Right click anywhere on the dock for Settings or Quit Wobbledock.
- Click the start button at the left end of the dock, or the top end of a dock on a side edge, for a menu of applications. Pick a group, then click an application to start it. Click the button again, click elsewhere or press Escape to close the menu.
- With the menu open, type to search. Arrow keys move, Tab goes between the groups and the applications, and Enter starts what is outlined.
- Restart and Shut Down, at the foot of the menu, ask the desktop to show its own confirmation screen.
- Drag an installed application onto the dock to pin it. The icons part to show where it will land. Anything that is not an installed application is refused.

## Settings

Choose Settings from the right click menu; changes are saved as you make them. The same settings live in `~/.config/wobbledock/wobbledockrc`.

To have another dock, choose Add a dock under Docks in the settings window. Each dock's right click menu opens that dock's own settings.

If an autohiding dock will not come back, set `mode=reserve` in that file and save.

Every setting, its range and its default: [docs/SETTINGS.md](docs/SETTINGS.md).

## Project layout

| Folder | Holds |
|---|---|
| `src/` | The program: C++ for the logic that is tested, QML for drawing |
| `tests/` | Unit tests |
| `data/` | The launcher entry template, the icons, and a per user install script for packaged builds (none is published yet) |
| `dev/` | Scripts for building and running while developing |
| `docs/` | Settings, building, traps and the manual checklist |

`dev/phase0/` is a small separate program, built only on request, that checked before the dock was written that Plasma would draw it as a dock surface, show it the window list and open its menu. It is not part of the dock.

Comments in the code that cite `PLAN.md` or `JOURNAL.md` refer to the plan and the work record, which are kept outside this repository.

What a person has checked so far is listed in [docs/MANUAL-CHECKS.md](docs/MANUAL-CHECKS.md); traps are in [docs/GOTCHAS.md](docs/GOTCHAS.md).

## Licence

GNU General Public License, version 3. The full text is in [LICENSE](LICENSE).
