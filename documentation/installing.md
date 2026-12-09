# Installing Sims2UIFramework

## Requirements

- The Sims 2 Legacy Collection & Ultimate Collection
- TS2 Extender by LazyDuchess

## Steps

1. Install TS2 Extender first, if you haven't already. Make sure you have the correct version installed for TS2 Extender, RPC is not supported!!!
2. Copy `Sims2UIFramework.asi` into the game's `TSBin` folder:

   LC
   ```
   The Sims 2 Legacy Collection\EP9\TSBin\
   ```

   UC
   ```
   ...\Fun with Pets\SP9\TSBin
   ```

3. Copy the contents of `Sims2UIFramework-vX.X\Lua` into this folder (create it if it doesn't exist):

   LC
   ```
   Documents\EA Games\The Sims 2 Legacy\Lua
   ```

   UC
   ```
   Documents\EA Games\The Sims™ 2 Ultimate Collection\Lua
   ```


4. Your folder structure should look something like this: 

   LC
	```
	   Documents\EA Games\The Sims 2 Legacy\Lua\Sims2UIFramework
	```

   UC
   ```
	   Documents\EA Games\The Sims™ 2 Ultimate Collection\Lua\Sims2UIFramework
	```

	and the .lua files should be inside it, with a `controls` folder next to them.

   If you're updating from an older version, best to just delete the folder and copy it again! You can keep your `modsettings.ini` so you don't lose your settings.
	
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

Please open bug reports in this github if you find bugs!!


## Uninstalling

Delete `Sims2UIFramework.asi` from `TSBin` and the `Lua\Sims2UIFramework` folder. Mods that use the framework will stop showing their windows.
