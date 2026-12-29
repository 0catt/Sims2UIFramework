# Sims2UIFramework

Build in-game windows for The Sims 2 with Lua.

Sims2UIFramework extends TS2 Extender/RPC so Lua mods can open native game windows with text, buttons, checkboxes, lists, sliders and text inputs.

![Example](documentation/uitest.png)

Generate SimThumbnail inside custom game windows:

![Example](documentation/simthumbnail.png)

Mod bar: 

![Example](documentation/modbar.png)
<sub>*The icons displayed here are mearly a example.*</sub>

A configurable & customizable mod bar where mod creators can add to the Game's UI, thee game doesn't easily allow the creation of UI elements inside the existing UI so this is to help mitigate that. 
Allows you to create settings for your mods and save them. 
Eg:
- `Sims2UI.GetModSetting(mod, key, default)` Get the saved settings
- `Sims2UI.SetModSetting(mod, key, value)` Set the setting. 

They are saved in a shared .ini filed like this: 

```ini
[mymod]
count = 3
```


## Requirements

- The Sims 2 Legacy Collection / Ultimate Collection
- TS2 Extender or **NEW** RPC (version is still experimental, if you have issues you can report it on my discord or open a issue)

## Documentation
I'll improve the documentation as the mod expands.

- [Installing](documentation/installing.md) - Refer here on how to install
- [Getting started](documentation/getting-started.md)

When creating an Image control, you can pass your own image files or use the game's existing resources, to use it you have to pass it the `{group,instance}` so the framework can reference the image.
I've created a tool under [tools/export-game-images](tools/export-game-images) that exports them and gives you the `{group,instance}` so you can use it in your own controls

To run the tool you need:

- Windows 10 or 11 (it uses .NET Framework 4.8)
- The Sims 2 Legacy Collection / Ultimate Collection

Download `Sims2UIFramework-Tools` from the release and run `ExportGameImages.exe`. It finds the Legacy or Ultimate Collection on its own; if it can't, paste the game's install folder when asked. The images and `index.html` are saved next to the exe.

## AI Usage
- Please refer to [AI Policy](ai-policy.md)

## Contribution & Reporting
Please open any bug reports or contact me directly on my [Discord](https://discord.gg/ecRWYuKWYB) if you find any issues with the mod. Paste screenshots and logs when possible. Thanks

## License

Sims2UIFramework is released under the MIT license, see [LICENSE](LICENSE). You can use it, change it and include it in your own mods.

If you use it, please credit the original creator, 0Catt, and link back to the original creator's page.

The Sims 2 and its game files belong to Electronic Arts and are not covered by this license.

## Credits

- **TS2 Extender** (https://github.com/LazyDuchess/TS2-Extender) by the Amazing LazyDuchess ♥. Sims2UIFramework requires it: it loads the framework and runs the Lua scripts.
- **Lua 5.0**, Copyright © 1994–2006 Lua.org, PUC-Rio, released under the MIT license. The game uses Lua for its scripting, and Sims2UIFramework works through the game's own copy. Lua is not included in this project.
- **lua-xmlparser** (https://github.com/jonathanpoelen/lua-xmlparser) by Jonathan Poelen, Copyright (c) 2016 Jonathan Poelen, released under the MIT license. Sims2UIFramework includes a copy changed to run on the game's Lua 5.0, used to read the language files. Its license notice is kept at the top of `xmlparser.lua`.
- **The Sims 2** is a trademark of Electronic Arts Inc. Windows use the game's own layouts, fonts and images, loaded from the game's files. No game files are included in this project.

Sims2UIFramework is a fan-made mod and is not affiliated with or endorsed by Electronic Arts or Maxis.
