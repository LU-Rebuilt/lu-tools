# lu-tools

All LU-Rebuilt tools in one download, with a program that lists them, starts them and tells when one has a newer version.

- **Windows** — `lu-tools-windows-x86_64.zip`. Unpack it anywhere and start `lu_tools.exe`. All programs share one set of libraries, so it is a third of the size of the single downloads
- **Linux** — `lu-tools-linux-x86_64.tar.gz`. Needs Qt 6 from your distribution
- **macOS** — `lu-tools-macos.zip`, for Intel and Apple chips

What is in it: [tools.json](tools.json). Every program is also on its own at [github.com/LU-Rebuilt](https://github.com/LU-Rebuilt), where its source, its problems and its older versions are.

![The start program with all tools and their versions](docs/images/lu-tools.png)

## New versions

Once a day, `lu_tools` asks api.github.com for the newest release of each project and shows which are newer than yours. It sends nothing about you or your files. The check box at the bottom turns it off. It never downloads or installs anything by itself.

## Making the download

```
cmake -B build && cmake --build build
python3 bundle.py --out dist
```

`bundle.py` takes the newest release of every tool, betas too unless `--stable` is given, and stops if one of them lacks a program that `tools.json` promises or brings another version of a shared library. The workflow *Bundle* does the same on GitHub, together with the start program.

## License and credit

Copyright (C) 2026 [the LU-Rebuilt contributors](https://github.com/LU-Rebuilt). Free software under the [GNU Affero General Public License, version 3](LICENSE): use it, change it and pass it on, but keep the copyright line and the license, say what you changed, and offer the source code, also to people who only use it over a network. What you make with it is yours; the license is about the programs, not about your mods.

The libraries in it have licenses of their own: [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES), and in the download one for each tool in the folder `licenses`.

LEGO and LEGO Universe are trademarks of the LEGO Group. This project is not affiliated with or endorsed by the LEGO Group, NetDevil or Gazillion Entertainment. The game's own files are not covered by this license.
