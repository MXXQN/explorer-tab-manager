# Explorer Tab Manager

File Explorer finally remembers your tabs. Close it, restart your PC, come back tomorrow. The folder you were using opens first, and the rest of your tabs load in the background.

Keep work and personal folders in separate workspaces. Give each one its own color and icon, pin the tabs you use most, and switch between them with the mouse wheel.

It all works inside Windows File Explorer with Windhawk. No extra app to install.

[![Explorer Tab Manager restoring tabs, reopening closed folders and switching workspaces](screenshots/explorer-tab-manager.gif)](https://raw.githubusercontent.com/MXXQN/explorer-tab-manager/main/screenshots/explorer-tab-manager.mp4)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/mxxqn)

## Features

- **Load tabs on demand.** Have 20 tabs open but only need two right now? Turn on **Load tabs on demand** in **Tab Manager → Settings**. Explorer starts with your active tab and pinned folders. Open **On demand** to bring back one folder at a time, load them all, or retry a disconnected drive.
- **Reuse open tabs.** Reopen a folder that's already open and Explorer switches to its tab without moving it.
- **Workspaces.** Keep each project in its own window. Start with Home and your pinned tabs or copy the tabs you have open. You can rename, export and import workspaces.
- **Tab Manager.** Press **Ctrl+Shift+A** to find a tab by name or path. The panel stays open while you switch. Right-click a tab to pin it, close it, open a separate window or create a desktop shortcut.
- **Pinned tabs.** Right-click a tab or press **Ctrl+Shift+P** to keep it on the left and protect it from accidental clicks.
- **Recently closed.** Press **Ctrl+Shift+T** to reopen a tab or window. The last 200 entries survive restarts. Clear today's history, the last 7 or 30 days, or everything.
- **Recovery.** Preview up to five saved sessions and restore just the missing folders. A separate emergency copy is also available.
- **Navigation.** Go back within a tab, keep your selection and scroll position, or press **Ctrl+Alt+N** to open a folder separately.
- **Mouse and keyboard.** Turn on wheel switching, double-click to close or Ctrl+Tab to jump between your two most recent tabs. Change, clear or reset shortcuts in Tab Manager.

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

## License

MIT. Copyright 2026 Maxxwell Quinn.
