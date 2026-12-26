# Game text

Reads text from the game's string lists (STR#), in the game language. Works for any object, including custom content, and follows mods that change those strings.

## Functions

- `Sims2UI.GetString(group, list, line)` reads a line from a string list in a package group.
- `Sims2UI.GetObjectString(guid, list, line)` reads a line from a string list that belongs to an object, found by the object's GUID.

`list` is the STR# instance and `line` is the line number as SimPE shows it, starting at 0. Both return the text, or `nil` if the line is empty or doesn't exist.

## Notes

- `GetObjectString` checks that the object exists before reading, so an unknown GUID returns `nil` instead.
- The text comes back as the game stores it. Tokens like `$Me` aren't filled in.

## Example

Reads the grade letters from the University scripts, and the name of a major's first class:

```lua
local university = tonumber("7F17E3A4", 16)
local gradeList = tonumber("12D", 16)
local aPlus = Sims2UI.GetString(university, gradeList, 20)

local classTitles = tonumber("93", 16)
local firstClass = Sims2UI.GetObjectString(majorGuid, classTitles, 2)
```
