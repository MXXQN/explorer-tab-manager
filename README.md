# Explorer Tab Manager

Close File Explorer with a dozen tabs open. Next time, you’re back in the folder you were using, with the rest of your tabs in the same window.

Keep a separate workspace for each project, pin the folders you use every day and switch tabs with the mouse wheel.

[![Explorer Tab Manager restoring tabs, reopening closed folders and switching workspaces](screenshots/explorer-tab-manager.gif)](https://raw.githubusercontent.com/MXXQN/explorer-tab-manager/main/screenshots/explorer-tab-manager.mp4)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/mxxqn)

## Installation and requirements

[Install Explorer Tab Manager from the Windhawk catalog](https://windhawk.net/mods/explorer-tab-manager). Open File Explorer and press **Ctrl+Shift+A** to get started.

You’ll need **Windows 11 with native Explorer tabs** and **Windhawk**. No extra app needed.

- The buttons on the tab bar and pin icons require a compatible x64 build (26300 or later) and matching Explorer symbols. On earlier builds, use the keyboard shortcuts.
- Disable other mods that restore tabs or redirect folder links.

**Just want your tabs back when you reopen Explorer?** Try my lighter mod, [Explorer Tab Memory Saver](https://windhawk.net/mods/explorer-tab-memory). It restores your tabs without adding any buttons. Use one mod at a time. Each keeps its own saved session.

## Performance

Explorer opens your active folder first and loads the other tabs in the background.

Prefer to open fewer folders at startup? Turn on **Load tabs on demand** in **Tab Manager → Settings**. Only your active tab and pins open right away. Under **On demand**, open individual folders, load them all or retry a disconnected drive.

## Features

- **Folder links.** Open links in the same window. If the folder is already open, Explorer switches to its tab without moving it. You can exclude specific folders.
- **Workspaces.** Keep several projects open side by side. Start with Home and your pins or copy your current tabs. The last workspace you close comes back next time. Removing an open workspace keeps its tabs in a separate window. Keep at least one saved workspace.
- **Tab Manager.** Search across open workspaces by folder name, path or workspace name. Right-click a result to pin it, close it, open it separately or create a desktop shortcut. The shortcut stays on your desktop and still works if you remove the mod.
- **Pinned tabs.** Press **Ctrl+Shift+P** to keep a tab on the left and protect it from accidental closure.
- **Recently closed.** Press **Ctrl+Shift+T** to reopen a tab or window. Browse up to 200 entries, even after a restart.
- **Recovery.** Choose from up to five saved sessions and restore only the missing folders.
- **Navigation.** Go back within a tab and remember your selection and scroll position.

## Working across windows

- **Open side by side.** Right-click a tab to open it next to your current window. Drag the shared edge to resize both windows. Pinned tabs and the last tab open as copies.
- **Move to workspace.** Right-click an unpinned tab to move it to another workspace while keeping at least one tab in the original window.
- **Separate windows.** Ctrl+Shift+click a folder in the file list or a folder shortcut in Start. Turn off **Ctrl+Shift+click in Explorer** to keep range selection in the file list. Temporary tabs and pins stay separate from your saved workspace.
- **Default workspace for links.** Choose which workspace receives folder links while it is open.

## Personalization

**Workspace themes.** Right-click the workspace button and choose **Edit workspace**. Pick a color, choose from over 3,000 icons and decide whether to show the name. See the changes on the tab bar before you save.

**Mouse and keyboard.** Double-click empty space in the file list to go up a folder when **Double-click to go up** is enabled. Enable wheel switching, double-click to close or **Ctrl+Tab** to alternate between your two most recent tabs. Change or clear shortcuts in **Tab Manager → Keyboard shortcuts**.

Your settings apply to your Windows account. Use **Reset** to return to the Windhawk defaults.

## Privacy

Sessions and tab history stay on your PC, encrypted for your Windows account. The mod requires no sign-up or cloud storage.

Exported workspaces (`.etmw`), settings (`.etms`) and desktop shortcuts can reveal folder paths. Check them before sharing.

## Known limitations

Some links briefly open a new window. Shortcuts that only bring Explorer to the front may not identify a folder. Windows can report a different tab order after you drag tabs.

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
| Workspaces | Delete | Confirm removal of the selected workspace |
| Workspaces | Ctrl+I | Import a workspace |
| Workspaces | Ctrl+E | Export a workspace |

## License

MIT. Copyright 2026 Maxxwell Quinn. The source includes the license notices for Lucide and Feather icons.
