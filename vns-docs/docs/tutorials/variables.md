---
title: "Variables and Expressions"
description: "Use variables in a visual novel script to remember things such as gold or names. Covers types, local and persistent variables, math, and using them in Python."
---

# Variables

Variables let a story remember things, such as how much gold the player has.

### Example

```vns
gold = 100
name = "Alice"

Alice:
- I have some gold.

gold -= 30

Alice:
- And now I have less.
```

A variable is changed when the player reaches the dialogue below it. In this example, `gold` is 100 during the first dialogue, and 70 during the second one.

### Types

| Type                 | Example              |
| -------------------- | -------------------- |
| Whole number         | `gold = 100`         |
| Number with decimals | `speed = 1.5`        |
| Text                 | `name = "Alice"`     |
| True or false        | `has_key = true`     |

### Local and persistent variables

- **Local variables** can be used by every dialogue in the same script. They will be removed when another script is loaded.
- **Persistent variables** start with `&`, such as `&times_played = 1`. They will be kept when another script is loaded.

VNS does not save any variables to a file. If they are needed after the game is closed, then the game has to save them.

### Changing a variable

| Example                | What it does                            |
| ---------------------- | --------------------------------------- |
| `gold = 5`             | set the value                           |
| `gold = other`         | copy the value from another variable    |
| `gold ++`              | add 1                                   |
| `gold --`              | subtract 1                              |
| `gold += 5`            | add                                     |
| `gold -= 5`            | subtract                                |
| `gold *= 5`            | multiply                                |
| `gold /= 5`            | divide                                  |
| `gold %= 5`            | get the remainder of a division         |

The value can also be an expression, such as `gold = (silver + 10) * 2 - &bonus`.

### Rules

- The name of a variable can only have letters, numbers and underscores.
- Whole numbers have to be between -2147483648 and 2147483647.
- A variable has to be set before it can be changed or used in an expression.
- Text and true or false can only be set or copied. They cannot be used in an expression.
- Dividing by zero is an error, and `%` only works with whole numbers.

### Python

```python
from pyvns import DialoguesManager

manager = DialoguesManager()
manager.load("script.vns")

print(manager.get_variable("gold"))  # 100
manager.set_variable("&times_played", 1)
print(manager.contains_variable("&times_played"))  # True
```

Changes in a script are made every time the player reaches the dialogue. If the player goes back to an earlier dialogue, then `gold -= 30` will be applied again.
