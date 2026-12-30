# MineSweeper

A tiny, portable Minesweeper for Windows, made in the style of my site, [jakoyka.com](https://jakoyka.com).

## Features

- A single `.exe` of 209 KB, with nothing to install
- Custom borderless window with a pixel-art face
- 9×9 board with 10 mines
- Safe first click
- Flags, timer and mine counter
- Click a number with enough flags around it to open its other neighbors

## Controls

| Action | Input |
| --- | --- |
| Open a tile | Left click |
| Place or remove a flag | Right click |
| Restart | Click the face |
| Move the window | Drag the black header |
| Minimize | Dark red square |
| Close | Light red square |

The middle square does nothing. It's there because it looks cool.

## Download

Get `MineSweeper.exe` from the [Releases](../../releases) page. 

Windows SmartScreen may warn you because the app isn't signed: click **More info**, then **Run anyway**.

## Build from source

With MinGW-w64 installed and on your PATH, run `build.bat`.

## Credits

Built with C++, Win32 and GDI+.

Fonts: Unbounded and Averia Serif Libre, under the SIL Open Font License.
