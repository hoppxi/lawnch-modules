# lawnch modules

official modules for [liblawnch](https://github.com/hoppxi/lawnch)

## modules

| module id    | description                                                                                  |
| :----------- | :------------------------------------------------------------------------------------------- |
| `app`        | desktop `.desktop` application launcher with submenus for desktop actions                    |
| `bin`        | `$PATH` executable searcher                                                                  |
| `calculator` | math expression evaluator (`wl-copy` action)                                                 |
| `clipboard`  | clipboard history via `cliphist` and `wl-copy`                                               |
| `command`    | run arbitrary shell commands directly (`in_terminal`)                                        |
| `emoji`      | unicode emoji picker with build-time embedded table from `emoji.json`                        |
| `files`      | background directory indexer (`xdg-open` + image previews)                                   |
| `files-nav`  | recursive folder navigator using nested`LawnchSubmenuRef`submenus                            |
| `google`     | google search with live autocomplete suggestions                                             |
| `powermenu`  | system power actions (`shutdown`, `reboot`, `suspend`, `hibernate`, `log-out`, `lockscreen`) |
| `wallpapers` | recursive wallpaper browser with image previews                                              |
| `youtube`    | youtube web search launcher                                                                  |

## building

### all modules cmake

```bash
cmake -B build
cmake --build build -j$(nproc)
```

### one module cmake

```bash
cmake -S modules/emoji -B build-emoji
cmake --build build-emoji -j$(nproc)
```

### nix

```bash
# build all modules
nix build
# build one module:
nix build .#emoji
```
