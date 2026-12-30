<p align="center"><img src="data/icons/wobbledock-banner.svg" width="100%" alt="Wobbledock banner: the Wobbledock mark, a ring of orange dots around an orange dot on a black disc, beside the name Wobbledock and the line An animated application dock for KDE Plasma"></p>

<p align="center"><a href="#quick-start">Quick start</a> · <a href="#features">Features</a> · <a href="docs/SETTINGS.md">Settings</a> · <a href="docs/BUILDING.md">Building</a> · <a href="CHANGELOG.md">Changelog</a> · <a href="BACKLOG.md">Backlog</a></p>

Wobbledock is a dock for KDE Plasma 6 on Wayland, and since 3.5.0 for Cinnamon on X11, whose icons grow and swing under the pointer, for people who want an animated launcher and window list in place of a plain panel.

Status: version 3.6.4, early. The `.deb` and the zip with a per user install script on the [Releases page](https://github.com/c0def0rc0ffee/Wobbledock/releases) are for Plasma only. There is no release for Cinnamon yet, so there build it from source as below.

<p align="center"><img src="docs/media/zoom-swing.gif" width="499" alt="Wobbledock, its icons tilting and swinging as the pointer sweeps along them and settling once it leaves"></p>

## Quick start

You need a KDE Plasma 6 Wayland session, or an X11 session such as Cinnamon on Linux Mint 22, and Qt 6.4 or newer.

```bash
sudo bash dev/install-build-deps.sh
dev/run.sh
```

- The first line installs the build tools. It is for Ubuntu, Kubuntu or Linux Mint only, and picks the Plasma or the X11 list by what the archive offers; on other distributions install the equivalents listed in [docs/BUILDING.md](docs/BUILDING.md).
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
- A clock for any dock, at either end: a round face with hands, or the time in figures with the date, on a square tile or across two or three icons so it reads even when the icons are small. Click it for the date in full.
- A show desktop button, the system tray and a notifications bell with do not disturb, each at either end of any dock, on Plasma and on Cinnamon. The tray has the network, USB devices, volume, Bluetooth and battery too. On Cinnamon, while the bell is on, the dock reads every notification as it arrives and keeps them in memory only.
- A glow round the icon under the pointer, and a hop as the pointer arrives, if you want them.
- Any edge of the screen of your choice, bottom, top, left or right, anywhere along it, touching the edge or standing up to 200 pixels off it. A dock on a side edge runs down the screen.
- More than one dock, each with its own settings and its own pinned applications. Docks stacked on one edge come out and hide together.
- Four ways of sitting with windows: keep its own space, stay in front, stay behind windows until you use it, or hide when not in use, with your own waits before it comes out and before it hides.
- Its own icon in the system tray, and an option to move the desktop's own panel, Plasma's or Cinnamon's, out of the way while it runs, to the top, bottom, left or right edge, put back when it quits.
- A background as solid or as faint as you like, and a choice of showing every running application or only the pinned ones.
- Looks once a day for a new release and offers to install it, from the release zip with no password or from the `.deb` with one. A copy built from source is only told. It can be switched off; see [docs/SETTINGS.md](docs/SETTINGS.md#updates).

On Cinnamon the status icons, the notifications bell and moving the panel are newer than 3.6.4, and are in the source only for now.

<table>
<tr>
<td align="center" valign="top"><img src="docs/media/swing-bounce.gif" width="478" alt="First the icons swing and tilt as the pointer sweeps along them, then each icon hops once as the pointer arrives on it"><br>Swing and bounce under the pointer</td>
<td align="center" valign="top" rowspan="3"><img src="docs/media/side-edge.gif" width="84" alt="A dock running down the side of the screen, its icons swinging from the edge as the pointer moves down and back up"><br>On a side edge</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/media/autohide.gif" width="318" alt="A dock that hides when not in use, sliding up from the bottom edge as the pointer reaches it and away again when the pointer leaves"><br>Hide when not in use</td>
</tr>
<tr>
<td align="center" valign="top"><img src="docs/media/notifications.gif" width="232" alt="The clock and the notifications bell at the end of a dock, the pointer moving to the bell and its count of nine clearing"><br>Clock and notifications bell</td>
</tr>
</table>

## Using it

- Left click an icon to start the application, bring it forward, or minimise it when it is already at the front. Middle click starts another instance.
- Right click an icon to pin or unpin it, start another instance or close it. Right click anywhere on the dock for Settings or Quit Wobbledock.
- Click the start button at the left end of the dock, or the top end of a dock on a side edge, for a menu of applications. Pick a group, then click an application to start it. Click the button again, click elsewhere or press Escape to close the menu. Pull the menu's edge or corner to make it wider or taller, and drag an application from it onto the dock to pin it.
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
| `data/` | The launcher entry template, the icons, and the per user install script that goes in the release zip |
| `dev/` | Scripts for building and running while developing |
| `docs/` | Settings, building, traps, the manual checklist, and the animations on this page with how they were made |

`dev/phase0/` is a small separate program, built only on request, that checked before the dock was written that Plasma would draw it as a dock surface, show it the window list and open its menu. It is not part of the dock.

Comments in the code that cite `PLAN.md` or `JOURNAL.md` refer to the plan and the work record, which are kept outside this repository.

What a person has checked so far is listed in [docs/MANUAL-CHECKS.md](docs/MANUAL-CHECKS.md); traps are in [docs/GOTCHAS.md](docs/GOTCHAS.md).

## Licence

GNU General Public License, version 3. The full text is in [LICENSE](LICENSE).
