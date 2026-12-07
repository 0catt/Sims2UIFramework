# Notifications

Shows a message in the game's notification area. It closes by itself after 30 seconds.

```lua
Sims2UI.Notify("This is a notification")
```

You can pass the seconds until the notification expires, 0 - never expires.

```lua
Sims2UI.Notify("This is a notification that lasts 10 seconds", 10)
```
