---
title: "[id] Tag: Script ID"
description: "Every visual novel script needs an [id] tag. Learn how to give a script a unique ID, and how it is used as the name of the compiled JSON file."
---

# Script ID

The `[id]` tag assigns a unique identifier to the current dialogue script file. Each script file must have a distinct ID to ensure proper identification and organization within the system.

### Syntax

```
[id]unique_identifier
```

*unique_identifier* is a string representing the unique ID for the script.

### Example

```vns
[id]1
```

In this example, the script is assigned the ID `1`, ensuring it can be referenced and managed uniquely.

### File name

When a script is compiled from the command line, the ID is also used as the name of the output file. If two scripts in the same folder have the same ID, then one of them will be overwritten. This also applies to translations, so include the language in the ID, such as `chapter1_English` and `chapter1_Japanese`.
