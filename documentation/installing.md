# Installing Sims2UIFramework

## Requirements

- The Sims 2 Legacy Collection, version 1.18.0.187
- TS2 Extender by LazyDuchess

## Steps

1. Install TS2 Extender first, if you haven't already.
2. Copy `Sims2UIFramework.asi` into the game's `TSBin` folder:

   ```
   The Sims 2 Legacy Collection\EP9\TSBin\
   ```

3. Copy the contents of `Sims2UIFramework-vX.X\Lua` into this folder (create it if it doesn't exist):

   ```
   Documents\EA Games\The Sims 2 Legacy\Lua
   ```

4. Your folder structure should look something like this: 
	```
	   Documents\EA Games\The Sims 2 Legacy\Lua\Sims2UIFramework
	```
	and the .lua files should be inside it, with a `controls` folder next to them.

   If you're updating from an older version, delete `controls.lua` from that folder first.
	
5. Start the game.

## Check that it works

Copy `uitest.lua` into the same `Lua\Sims2UIFramework` folder and start the game. Load a lot, open the cheat console with `Ctrl + Shift + C` and type:

```
uitest
```

A test window should open. You can delete `uitest.lua` afterwards.

## Something went wrong?

The framework writes a log file next to the game:

```
The Sims 2 Legacy Collection\EP9\TSBin\Sims2UIFramework.log
```

If the game version isn't supported, the framework stays off and says so in the log.

## Uninstalling

Delete `Sims2UIFramework.asi` from `TSBin` and the `Lua\Sims2UIFramework` folder. Mods that use the framework will stop showing their windows.
