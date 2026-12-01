# Screenshots and animations

What to record for the README, how to set the dock up for each clip, and how to turn the
recordings into GIFs. The finished files go in `docs/media/`, which is tracked in git and
left out of the Dist zip along with the rest of `docs/`.

## Before recording

Every frame is published, so the stage has to be clean before anything is captured.

- Use a spare user account, or a fresh session with nothing personal open.
- Neutral wallpaper, no desktop icons.
- Pin only well known applications: Dolphin, Firefox, Konsole, System Settings, Kate.
- Turn on Do Not Disturb so no notification lands mid clip.
- Close anything whose window title could show a file name, a hostname, a user name or a
  network address. Konsole's title shows the user and host by default: set a plain profile
  title or leave Konsole closed for the clip.
- If the tray is in the clip, check every tray icon. Network and device items can show
  names that must not be published.
- Watch every recording through before converting it. A pop up halfway through is easy
  to miss.

## The demo dock

`dev/demo-dock.sh` runs a dock pinned with well known applications (Firefox, Dolphin,
Konsole, Emacs, VS Code, Kate, LibreOffice Writer and Calc, VLC, Spotify, Steam,
Gwenview, Wireshark, System Settings) and shows nothing else, so whatever you have open
stays off the recording. It runs on its own copy of `dev/demo/wobbledockrc`, so
changing settings for each clip never touches your own dock.

1. Quit your own dock: right click it, Quit Wobbledock. Only one dock runs at a time.
2. Run `dev/demo-dock.sh`. It needs `dev/run.sh` to have built the dock once.
3. Record, changing settings between clips as the shot list says. They are kept for the
   next run; `dev/demo-dock.sh --fresh` starts again from the template, moving the old
   copy aside rather than deleting it.
4. Quit the demo dock the same way and start your own again.

Emacs shows once it is installed (`sudo apt install emacs`).

## Recording

Spectacle records a screen region from its window under Recording. Plasma 6 also gives
it a shortcut for region recording, usually Meta+Shift+R; if that does nothing, the
current one is in System Settings under Shortcuts, Spectacle.
Choose a region a little larger than the dock at full zoom, so the icons never touch the
edge of the frame. Keep each clip short, three to six seconds, and end where it started
so the loop is seamless.

Save the recordings to one folder outside the project, named as in the shot list below,
then convert them from the project's top folder. A folder is searched for webm, mp4, mkv
and mov files; any other format can be named directly.

```bash
dev/make-gifs.sh --out docs/media ~/Videos/wobbledock-clips
```

Options, all optional:

| Option | What it does | Default |
|---|---|---|
| `--out DIR` | Where the GIFs go | `docs/media` |
| `--width N` | Width in pixels; height follows | 720 |
| `--fps N` | Frames per second | 30 |
| `--start S` | Seconds to skip at the start of each clip | 0 |
| `--length S` | Seconds to keep after that | the whole clip |
| `--replace` | Write over a GIF that already exists | skip it and say so |

`--start` and `--length` apply to every clip in the run, so trim clips that need different
cuts by converting them one at a time. The script reports each GIF's size and warns above
5 MB. Width above the recording's own width only makes a bigger, blurrier GIF.

If a conversion fails part way, the script leaves a `.part` file beside where the GIF
would have gone and names it. It refuses to convert that clip again until the `.part`
file has been looked at and moved aside. Two recordings with the same name, even in
different folders, are refused because they would make the same GIF.

Every GIF stays in git history for good, so aim for under 3 MB and record again
rather than committing a large one.

## Shot list

Settings not named are left at their defaults. Change them in Settings while the dock is
running; they apply straight away.

### 1. Zoom and swing, `zoom-swing.gif`

The main clip, at the top of the README.

- Settings: defaults (`zoom` and `swing` on, `baseSize` 48, `maxSize` 96).
- Action: rest the pointer above the dock, sweep slowly left to right along the icons,
  then back right to left a little faster, and leave the dock so the icons settle.
- Alt text: Wobbledock on the bottom edge, icons growing and swinging as the pointer
  sweeps along them.

### 2. Hover bounce and glow, `bounce-glow.gif`

- Settings: `hoverBounce` yes, `hoverGlow` yes.
- Action: move from icon to icon, pausing on each for half a second.
- Alt text: Each icon hops once and glows as the pointer arrives on it.

### 3. Hide when not in use, `autohide.gif`

- Settings: `mode` autohide.
- Action: start with the dock hidden, move the pointer to the bottom edge so the dock
  slides in, sweep across a few icons, move away and let it slide out.
- Alt text: The dock slides up from the bottom edge as the pointer reaches it and slides
  away again when the pointer leaves.

### 4. Behind windows, `behind.gif`

- Settings: `mode` behind, with a maximised window open (Dolphin works well).
- Action: show the window covering the dock, move the pointer to the edge so the dock
  comes forward, use it, then move away.
- Alt text: The dock sits behind a maximised window and comes to the front when the
  pointer reaches the screen edge.

### 5. Side edge, `side-edge.gif`

- Settings: `edge` left, `position` 50.
- Action: sweep the pointer down the icons and back up.
- Alt text: The dock running down the left edge of the screen, its icons swinging from
  the edge side.

### 6. Changing settings live, `settings-live.gif` (optional)

- Settings: defaults, with the Settings window open beside the dock.
- Action: drag the Zoom reaches slider up, sweep the dock, then raise How far it leans and
  sweep again.
- Alt text: Moving the sliders in Settings changes the dock's zoom and swing at once.

## Stills

PNG from Spectacle's rectangular region capture, from its window or its shortcut in
System Settings under Shortcuts, Spectacle.

| File | What it shows | Settings |
|---|---|---|
| `dock.png` | The dock at rest | defaults |
| `clocks.png` | The four clock styles, one capture each, placed side by side | `showClock` yes, `clockStyle` each of `analogue`, `digital`, `wide`, `extrawide` |
| `docklets.png` | Start button, show desktop, tray and the notifications bell together | `showDesktopButton`, `showTray`, `showNotifications` all yes |
| `settings.png` | The Settings window | defaults |

Check `docklets.png` closely: the tray is the most likely place for something private.

## In the README

Each image gets plain alt text, as the banner does. For example:

```html
<p align="center"><img src="docs/media/zoom-swing.gif" width="720" alt="Wobbledock on the bottom edge, icons growing and swinging as the pointer sweeps along them"></p>
```
