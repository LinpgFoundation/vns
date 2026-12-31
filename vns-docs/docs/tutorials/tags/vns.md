---
title: "[vns] Tag: Required VNS Version"
description: "Use the [vns] tag to choose which versions of VNS a script works with, such as [vns]>=3.0, so that it will not be compiled by the wrong version."
---

# VNS Version

The `[vns]` tag specifies which versions of VNS the script is written for. The script will not compile if the version of the compiler does not match. This tag is optional.

### Syntax

```
[vns]version.revision
```

### Options

| Example      | The script works with                        |
| ------------ | -------------------------------------------- |
| `[vns]3.0`   | only 3.0                                     |
| `[vns]>=3.0` | 3.0 and later revisions, such as 3.1         |
| `[vns]<=3.1` | 3.0 and 3.1                                  |
| `[vns]!>=2.3`| 2.3 and everything after it, including 3.0   |
| `[vns]!<=2.3`| everything up to 2.3, including 1.0          |

Without an exclamation mark, the script will only work with the same main version, because there may be breaking changes between main versions.

### Example

```vns
[vns]>=3.0
```

In this example, the script can be compiled by any version of VNS 3, but not by VNS 2 or VNS 4.
