---
title: "[scene] Tag: Start a New Scene"
description: "Use the [scene] tag to end the current scene and start a new one with a different background image in a visual novel script."
---

# New Scene

The `[scene]` tag is used to transition to a new scene by displaying a specified background image. The dialogue above it will be marked as the end of the current scene, so the game can show a transition, and the player will not be able to go back to it.

### Syntax

```
[scene]background_image
```

*background_image* is the filename of the image to be displayed as the new scene's background.

### Example

```vns
[scene]bg2.png
```

In this example, the background image `bg2.png` is loaded to start a new scene.

### Rules

- Characters and background music will continue into the new scene. Use `[hide]*` or `[display]` to change the characters, and `[bgm]` to change the background music.
- There has to be a dialogue above it to end the current scene, so it cannot be used at the beginning of a script, or after an `[end]` or a `[jump]`. Use `[bgi]` instead.
