---
title: "[sfx] Tag: Sound Effects"
description: "Use the [sfx] tag to play one or more sound effects when a dialogue appears in a visual novel script. Unlike background music, they only play once."
---

# Sound effect(s):

Plays one or more sound effects when the next dialogue appears. Unlike background music, sound effects only belong to that dialogue, and will not continue into the ones after it.

### Syntax

```
[sfx]sound1 sound2 ...
```

*sound1*, *sound2*, etc., represent the filenames of the sound effects to be played. `[sound-effect]` can also be used instead of `[sfx]`.

### Example

```vns
[sfx]thunder.wav rain.wav

Narrator:
- The storm raged outside the window.

Alice:
- Did you hear that?
```

In this example, both `thunder.wav` and `rain.wav` will be played for the first dialogue, and there will be no sound effect for the second one.

If there is more than one `[sfx]` before a dialogue, then only the last one will be used.
