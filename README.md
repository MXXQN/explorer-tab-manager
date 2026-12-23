# Explorer Tab Manager

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/mxxqn)

Open a folder link twice and Explorer takes you back to the same tab.
It stays where you left it. When you reopen Explorer, your active folder
loads first and the other tabs follow in the background.

## Demo

[![Explorer Tab Manager restoring tabs, reopening closed folders and switching workspaces](screenshots/explorer-tab-manager.gif)](https://raw.githubusercontent.com/MXXQN/explorer-tab-manager/main/screenshots/explorer-tab-manager.mp4)

[Watch the 52-second video (MP4)](https://raw.githubusercontent.com/MXXQN/explorer-tab-manager/main/screenshots/explorer-tab-manager.mp4)

The demo previews version 1.0.2. Workspace colors, custom icons and the option to show the workspace name are coming in that release.

<details>
<summary>View a still screenshot of Tab Manager</summary>

![Tab manager showing four sample folders](screenshots/tab-manager.png)

</details>

## Try it

1. Press **Ctrl+Shift+A** to search your open tabs. Click a result to
   switch folders. The panel stays open so you can switch again.
2. Right-click a tab in Explorer and choose **Pin tab** or **Unpin tab**.
   You can also press **Ctrl+Shift+P** for the current tab.
3. Press **Ctrl+Shift+Space** and choose **Create with current tabs**.
   Name your workspace. Keep several projects open in separate windows.
   The last workspace you close comes back next time.

## Features

- **Open tabs**. Search by name or path. Right-click a result to pin,
  unpin, close, open a separate window or create a desktop shortcut.
- **Workspaces**. Create, rename, export and import groups of tabs.
  A new workspace starts with Home and your pins. A copy starts with
  your open tabs.
- **Recently closed**. Press **Ctrl+Shift+T** to reopen a tab or window.
  Up to 200 entries survive restarts. Clear today, the last 7 or 30 days,
  or the entire list.
- **Recovery**. Preview a saved session and add only the missing folders.
  Keep up to five recovery points and a separate emergency copy.
- **On demand**. Optionally open just the active folder and your pins.
  Load other folders when you need them or retry unavailable locations.
- **Navigation**. Go back within a tab, remember a selected item and
  scroll position, or press **Ctrl+Alt+N** to open a separate window.
- **Settings**. Scroll over the tab strip to switch tabs, double-click to
  close the selected tab or use Ctrl+Tab to switch between recent tabs.
  These gestures and shortcuts are optional. You can also exclude folders
  from single-window mode.
- **Keyboard shortcuts**. Change or clear individual shortcuts and reset
  them to their defaults. If another app uses a shortcut, pick a new one.

## Settings and shortcuts

Windhawk sets the defaults for all users. Changes in Tab manager apply
only to your Windows account and take priority over those defaults.
Use Reset in Tab manager to go back to the Windhawk defaults.

Create desktop shortcut saves a normal Windows folder shortcut. It stays
on your desktop and opens the folder even if you remove this mod.

## Compatibility

Requires Windows 11 File Explorer with native tabs and Windhawk.
No companion app is required. Disable other session savers and window
routers before enabling this mod, including
[Explorer Tab Memory Saver](https://windhawk.net/mods/explorer-tab-memory).
The two mods store sessions separately.

On compatible x64 systems, use the Workspaces button on the left and
the Tab manager button next to **+**. You can pin a background tab
without switching to it, even if both buttons and the pin icon are hidden.
Pinned tabs stay on the left and resist accidental closing.
These controls require a compatible Explorer process and matching symbols.
Native tab strip integration is disabled on builds below 26300.
You can still use keyboard shortcuts and save pinned folders.

Some links briefly show a new window. Shortcuts that only bring Explorer
to the front may not report a destination. Windows can report a different
tab order after you drag tabs.

Sessions are stored locally per Windows account. Exported workspaces
(`.etmw`), settings (`.etms`) and desktop shortcuts can contain readable
paths. Only open workspaces you trust.

## Installation

Use Windhawk to compile `explorer-tab-manager.wh.cpp` as a local mod or install it from the catalog once approved. Start with **Ctrl+Shift+A** in File Explorer.

## Default shortcuts

| Where | Keys | Action |
| --- | --- | --- |
| Explorer | Ctrl+Shift+A | Open Tab manager |
| Explorer | Ctrl+Shift+Space | Manage workspaces |
| Explorer | Ctrl+Shift+P | Pin or unpin the current folder |
| Explorer | Ctrl+Shift+T | Reopen a closed tab or window |
| Explorer | Ctrl+Alt+N | Open the current folder separately |
| Explorer | Ctrl+Tab | Switch between recent tabs when enabled |
| Tab manager | Ctrl+F | Focus search |
| Tab manager | Shift+F10 | Open the selected tab's menu |
| Workspaces | Ctrl+N | Create a workspace |
| Workspaces | F2 | Rename a workspace |
| Workspaces | Delete | Confirm removal of a closed workspace |
| Workspaces | Ctrl+I | Import a workspace |
| Workspaces | Ctrl+E | Export a workspace |

## Development

The Windhawk submission consists of the single mod source file. The tests here use synthetic sessions and temporary data.

```powershell
$compiler = Join-Path $env:ProgramFiles 'Windhawk\Compiler\bin\clang++.exe'
.\tests\session-regression.ps1 -Compiler $compiler
.\tests\windows-release.ps1 -Compiler $compiler
```

If you installed Windhawk elsewhere, set `$compiler` to the path of its C++ compiler.

On x64 Windows 11 with Windows App Runtime 1.8, run `.\tests\tab-pin-menu.ps1 -Compiler $compiler`
to test the menu in an isolated WinUI window. This test does not use your Explorer tabs.

## License

MIT. Copyright 2026 Maxxwell Quinn.
