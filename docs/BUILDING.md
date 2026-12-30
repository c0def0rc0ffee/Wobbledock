# Building from source

For Plasma there is a `.deb` and a zip on the [Releases page](https://github.com/c0def0rc0ffee/Wobbledock/releases). There is no release for Cinnamon on X11 yet, so there building from source is the only way to run Wobbledock.

## What it needs

- KDE Plasma 6 in a Wayland session, or since 3.5.0 an X11 session such as Cinnamon on Linux Mint 22.
- Qt 6.4 or newer, and a compiler with C++20. Plasma builds use the Qt their distribution has, 6.8 or later in practice.
- CMake 3.21 or newer, and Ninja.
- The layer shell and task manager QML modules (`org.kde.layershell` and `org.kde.taskmanager`), which a Plasma 6 desktop normally already has.

## Ubuntu or Kubuntu

One step needs root. It installs a fixed list of packages from the distribution's own archive and is safe to repeat:

```bash
sudo bash dev/install-build-deps.sh
```

It installs:

- `cmake`
- `ninja-build`
- `extra-cmake-modules`
- `qt6-declarative-dev`
- `qt6-wayland-dev`
- `liblayershellqtinterface-dev`
- `qml6-module-qttest`
- `plasma-wayland-protocols`

## Linux Mint 22, X11

The same command. Where the archive has no KDE Frameworks 6, as on Mint 22, it installs the X11 build's list instead: Qt 6.4's base, private and declarative development files and QML modules, Qt5Compat's graphical effects for the glow, the GTK platform theme so the desktop's icon theme is found, Qt's SVG library, and the xcb and xcb-shape development files. The build is then the X11 kind: no layer shell, no KDE libraries, and its own release files (PLAN.md section 25).

## Other distributions

`dev/install-build-deps.sh` works on Ubuntu, Kubuntu or Linux Mint only. Elsewhere, install your distribution's packages for the same things:

- CMake and Ninja
- KDE Extra CMake Modules
- the Qt 6 Declarative (QML and Quick) development files
- the Qt 6 Wayland client development files
- the Layer Shell Qt development files
- the Qt 6 QML test module
- the Plasma Wayland protocols
- the KDE Frameworks 6 StatusNotifierItem development files, for the tray icon (Qt 6 Widgets comes with Qt's base development files)

The Plasma Wayland protocols and the Qt 6 Wayland client are optional. Without them the program still builds, with a warning, and uses the first screen Qt reports rather than the desktop's own first screen.

## Build, test and run

```bash
dev/build.sh             # build and run the unit tests
dev/build.sh --no-tests  # build only
dev/run.sh               # build, test, install for your user and start
```

- The build tree goes under your cache folder, never inside the project folder. Configuring inside the project folder is refused.
- `dev/run.sh` copies the program under your data folder, installs a launcher entry and the icon for your user, and starts the dock. It needs no root and does not register the dock to start at login. A failing test stops it before anything is started.
- The launcher entry is what lets the desktop show the dock which windows are open. Without it the dock shows launchers only.
