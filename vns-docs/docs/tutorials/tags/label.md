---
title: "[label] Tag: Create a Branch"
description: "Use the [label] tag to name a dialogue, so that choices and jumps can go to it. Learn the rules of labels and how branching stories continue into them."
---

# Label

The `[label]` tag is used to create a reference point within the dialogue script. This label can be targeted by branching commands, allowing the flow of the conversation to jump to this specific point.

### Syntax

```
[label]label_name
```

*label_name* represents the unique identifier for this point in the dialogue.

### Example

```vns
[label]jump_point1
```

In this example, `jump_point1` serves as a reference label that can be used later to direct the conversation flow to this specific part of the script.

### Rules

- A label belongs to the first dialogue below it, and each label can only be used once in a script.
- The first dialogue of a script is always called `head`. If it has a label, then the label is another name for `head`.
- `[jump]` and `[option]` can only target labels in the same script. The script will not compile if the label does not exist.

### Continuing into a label

A label does not stop the dialogue above it. Unless there is an `[end]` or a `[jump]` before the label, the story will continue into it.

```vns
Alice:
- What should we do?

[option]Look around->look_around
[option]Leave->leave

[label]look_around
Alice:
- There is nothing here.

[label]leave
Alice:
- Let's go.
```

In this example, players who choose "Look around" will also continue to "Let's go." afterward. Add an `[end]` above `[label]leave` if they should not.
