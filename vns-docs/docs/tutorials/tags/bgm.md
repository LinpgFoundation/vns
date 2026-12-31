---
title: "[bgm] Tag: Background Music"
description: "Use the [bgm] tag to play, change or stop the background music of the current and following dialogues in a visual novel script."
---

# Background music:

Specifies the background music for the current and following dialogues.

### Syntax

```
[bgm]string
```

### Example

```vns
[bgm]theme.mp3
```

This sets the background music to "theme.mp3" located in the specified directory.

The background music will stay until it is changed. Use `[bgm]null` to stop it.
