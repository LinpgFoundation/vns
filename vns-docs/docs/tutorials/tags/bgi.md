---
title: "[bgi] Tag: Background Image"
description: "Use the [bgi] tag to set or remove the background image of the current and following dialogues in a visual novel script."
---

# Background image:

Specifies the background image for the current and following dialogues.

### Syntax

```
[bgi]string
```

### Example

```vns
[bgi]park.png
```
This sets the background image to "park.png" located in the specified directory.

The background image will stay until it is changed. Use `[bgi]null` to remove it.
