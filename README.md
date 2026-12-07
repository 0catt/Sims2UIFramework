# Sims2UIFramework

Build in-game windows for The Sims 2 with Lua.

Sims2UIFramework extends TS2 Extender so Lua mods can open native game windows with text, buttons, checkboxes, lists, sliders and text inputs.

![Example](documentation/uitest.png)

Generate SimThumbnail inside custom game windows:

![Example](documentation/simthumbnail.png)

## Requirements

- The Sims 2 Legacy Collection (Ultimate collection & Disc versions are not currently supported, working on it)
- TS2 Extender

## Documentation
I'll improve the documentation as the mod expands.

- [Installing](documentation/installing.md) - Refer here on how to install
- [Getting started](documentation/getting-started.md)

When creating an Image control, you can pass your own image files or use the game's existing resources, to use it you have to pass it the `{group,instance}` so the framework can reference the image.
I've created a tool under [tools/export-game-images](tools/export-game-images) that exports them and gives you the `{group,instance}` so you can use it in your own controls

To run the tool you need:

- Windows with .NET installed
- The Sims 2 Legacy Collection

You only need to run the .bat, if asked, provide the Legacy Collection installation path.

## AI Usage
- Please refer to [AI Policy](ai-policy.md)

## Contribution & Reporting
Please open any bug reports or contact me directly if you find any issues with the mod. Paste screenshots and logs when possible. Thanks

## Credits

- **TS2 Extender** (https://github.com/LazyDuchess/TS2-Extender) by the Amazing LazyDuchess ♥. Sims2UIFramework requires it: it loads the framework and runs the Lua scripts.
- **Lua 5.0**, Copyright © 1994–2006 Lua.org, PUC-Rio, released under the MIT license. The game uses Lua for its scripting, and Sims2UIFramework works through the game's own copy. Lua is not included in this project.
- **The Sims 2** is a trademark of Electronic Arts Inc. Windows use the game's own layouts, fonts and images, loaded from the game's files. No game files are included in this project.

Sims2UIFramework is a fan-made mod and is not affiliated with or endorsed by Electronic Arts or Maxis.
