---
title: "Getting Started: Install and Use"
description: "Install pyvns to load visual novel scripts in Python and go through a story with choices, or build the VNS command line to compile scripts to JSON."
---

# Getting Started

There are two ways to use VNS: with Python, or from the command line. If you are making a game with Python, then you only need the first one.

All the examples on this page use this script, which is saved as `script.vns`:

```vns
[id]1
[language]English

Alice:
- Where should we go?

[option]The park->park
[option]Home->home

[label]park
Alice:
- What a nice day!

[end]

[label]home
Alice:
- I am tired.
```

If you want to learn how to write a script first, see [Basic Tutorial](basic_tutorial.md).

## Python

### Install

`pyvns` works with Python 3.11 and later:

```
pip install pyvns
```

### Compile a script

```python
from pyvns import Compiler

result = Compiler.load("script.vns")

print(result["id"])  # 1
print(result["dialogues"]["head"]["contents"])  # ['Where should we go?']
```

If there is anything wrong with the script, then you will get a `RuntimeError` that tells you which line needs to be fixed.

### Go through a story

`DialoguesManager` keeps track of where the player is. The first dialogue is always called `head`:

```python
from pyvns import DialoguesManager

manager = DialoguesManager()
manager.load("script.vns")

while True:
    dialogue = manager.get_current()
    print(dialogue.narrator, dialogue.contents)

    # this is the end of the story
    if not dialogue.has_next():
        break

    # let the player make a choice
    if dialogue.next.has_multi_targets():
        options = dialogue.next.get_targets()
        for i, option in enumerate(options):
            print(i, option["text"])
        manager.set_current_dialogue_id(options[int(input("> "))]["id"])
    else:
        manager.next()
```

`load` also works with a JSON file that has been compiled by VNS 3. Loading another script will replace the dialogues and local variables from the previous one.

## Command line

### Build

The command line version has to be built from the source code. You will need [CMake](https://cmake.org/) 3.28 or later, and a compiler that supports C++20:

```
git clone --recursive https://github.com/LinpgFoundation/vns.git
cd vns
cmake -S vns-cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target vns
```

The program will be in the `build` folder, or in `build/Release` if you are using Visual Studio.

### Compile a script

| Command                    | What it does                                               |
| -------------------------- | ---------------------------------------------------------- |
| `vns -i script.vns`        | save the result next to the script                         |
| `vns -i script.vns -o out` | save the result to the `out` folder                        |
| `vns -i script.vns -s`     | print the result instead of saving it                      |
| `vns -i scripts`           | compile every script in the `scripts` folder               |
| `vns -h`                   | show all the options                                       |

The result is saved as a JSON file, and is named after the [`[id]`](tags/id.md) of the script. In this example, it is `1.json`.

## Editor

If you are using Visual Studio Code, install [Visual Novel Script Syntax Highlight](https://marketplace.visualstudio.com/items?itemName=LinpgFoundation.vns-syntax-highlight) to make the scripts easier to read.
