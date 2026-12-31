import json
import os
import tempfile
from collections.abc import Callable

from pyvns import Compiler, DialoguesManager, Event, Naming
from pyvns.vns_python_wrapper import DialogueNext, Validator

EXAMPLES_DIR = os.path.join(os.path.dirname(__file__), "..", "examples")
EXAMPLE1_PATH = os.path.join(EXAMPLES_DIR, "chapter_example.vns")

STORY = """
[id]story
[language]English

gold = 100
&times_played = 1

Alice:
- Where should we go?

[option]The park->park
[option]Home->home

[label]park
gold -= 30

Alice:
- What a nice day!

Bob:
- It is.

[end]

[label]home
name = "Alice"
is_tired = true
energy = 1.5 * 2

Alice:
- I am tired.
"""


# save the content to a temporary file, and give the path to the function
def with_file(content: str, func: Callable[[str], object], extension: str = ".vns") -> object:
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "script" + extension)
        with open(path, "w", encoding="utf-8") as f:
            f.write(content)
        return func(path)


# get the error message from loading a script that is supposed to be broken
def get_error(content: str, func: Callable[[str], object] = Compiler.load, extension: str = ".vns") -> str:
    try:
        with_file(content, func, extension)
    except RuntimeError as e:
        return str(e)
    raise AssertionError("This should not be accepted: " + content)


def load_story() -> DialoguesManager:
    manager = DialoguesManager()
    with_file(STORY, manager.load)
    return manager


def test_compile() -> None:
    result = Compiler.load(EXAMPLE1_PATH)
    with open(os.path.join(EXAMPLES_DIR, "chapter1_dialogs_exp.json"), "r", encoding="utf-8") as f:
        expected = json.load(f)
    assert result["language"] == expected["language"]
    assert result["id"] == expected["id"]
    assert result["dialogues"] == expected["dialogues"]


def test_dialogue() -> None:
    manager = DialoguesManager()
    manager.load(EXAMPLE1_PATH)
    dialogue = manager.get_current()
    assert dialogue.id == "head"
    assert dialogue.background_image == "bg1.png"
    assert dialogue.background_music == "bgm1.ogg"
    assert dialogue.contents == ["This is a test message."]
    assert dialogue.notes == ["Fundamental parameters", "this the first dialogue of section 1"]
    assert dialogue.sound_effects == ["intro_chime.wav"]


def test_play_through() -> None:
    # go through both branches, the same way a game does
    contents: list[list[str]] = []
    for choice in range(2):
        manager = load_story()
        assert manager.get_current_dialogue_id() == "head"
        assert manager.get_previous() is None
        while True:
            dialogue = manager.get_current()
            contents.append(dialogue.contents)
            if not dialogue.has_next():
                break
            if dialogue.next.has_multi_targets():
                assert dialogue.next.has_type("options")
                options = dialogue.next.get_targets()
                assert [option["text"] for option in options] == ["The park", "Home"]
                manager.set_current_dialogue_id(options[choice]["id"])
                assert manager.get_previous().id == "head"
            else:
                manager.next()
    question = ["Where should we go?"]
    assert contents == [question, ["What a nice day!"], ["It is."], question, ["I am tired."]]


def test_variables() -> None:
    manager = load_story()
    assert manager.get_variable("gold") == 100
    manager.set_current_dialogue_id("park")
    assert manager.get_int_variable("gold") == 70
    manager.set_current_dialogue_id("home")
    assert manager.get_str_variable("name") == "Alice"
    assert manager.get_bool_variable("is_tired") is True
    assert manager.get_float_variable("energy") == 3.0
    manager.set_variable("gold", 5)
    assert manager.get_variable("gold") == 5
    assert not manager.contains_variable("silver")
    try:
        manager.get_variable("silver")
        raise AssertionError("This variable should not exist")
    except IndexError as e:
        assert "'silver' has not been set" in str(e)


def test_setting_variables() -> None:
    manager = DialoguesManager()
    for value in (True, False, 0, 1, -(2**31), 2**31 - 1, 1.5, "", "text"):
        manager.set_variable("x", value)
        result = manager.get_variable("x")
        assert result == value and type(result) is type(value), result
    # these used to become True or False
    for unsupported in (2**31, -(2**31) - 1, None):
        for func in (
            lambda: manager.set_variable("x", unsupported),  # type: ignore[arg-type]
            lambda: Event("set", "x", unsupported),  # type: ignore[arg-type]
            lambda: manager.set_dialogue("head", {"events": [{"type": "set", "target": "x", "value": unsupported}]}),  # type: ignore
        ):
            try:
                func()
            except TypeError:
                continue
            raise AssertionError(f"{unsupported} should not be accepted")
    assert manager.get_variable("x") == "text"


def test_loading_another_script() -> None:
    manager = load_story()
    manager.load(EXAMPLE1_PATH)
    assert not manager.contains_dialogue("park")
    assert not manager.contains_variable("gold")
    assert manager.get_variable("&times_played") == 1
    # the current script should not be affected if the new one is broken
    manager.next()
    get_error("[id]1\n[language]English\nAlice:\n- Hi\n[jump]nowhere", manager.load)
    assert manager.get_current_dialogue_id() == "~01"
    # switching to a translation should not affect where the player is, or the variables
    manager = load_story()
    manager.set_current_dialogue_id("park")
    translated = with_file(STORY.replace("What a nice day!", "Quelle belle journée !"), Compiler.load)
    manager.set_dialogues(translated["dialogues"])  # type: ignore[index]
    assert manager.get_current().contents == ["Quelle belle journée !"]
    assert manager.get_variable("gold") == 70


def test_keeping_dialogues() -> None:
    # dialogues can still be used after the manager no longer has them, such as for showing what has been said
    manager = load_story()
    history = [manager.get_current(), manager.get_dialogue("park"), manager.get_dialogues()["home"]]
    manager.remove_dialogue("park")
    history.append(load_story().get_current())
    # more than once, so if any of them is not actually kept, then its memory will be used by something else
    for _ in range(10):
        manager.load(EXAMPLE1_PATH)
    question = ["Where should we go?"]
    assert [dialogue.contents for dialogue in history] == [question, ["What a nice day!"], ["I am tired."], question]
    # the ones that are still in the manager should be up to date
    manager = load_story()
    dialogue = manager.get_current()
    event = dialogue.events[0]
    manager.set_current_dialogue({"contents": ["Where are we?"]})
    assert dialogue.contents == ["Where are we?"]
    assert dialogue.events == []
    assert event.target == "gold"


def test_editing() -> None:
    manager = load_story()
    manager.set_dialogue("extra", {"narrator": "Bob", "contents": ["Wait!"]})
    manager.get_dialogue("home").next = DialogueNext("default", "extra")
    manager.set_current_dialogue_id("home")
    manager.next()
    assert manager.get_current().narrator == "Bob"
    manager.remove_dialogue("extra")
    assert not manager.contains_dialogue("extra")
    assert not manager.get_dialogue("home").has_next()
    # the data should stay the same after converting to a dict and back
    copied = DialoguesManager()
    copied.update(manager.to_dict())
    assert copied.to_dict() == manager.to_dict()


def test_naming() -> None:
    script = "[id]1\n[language]English\n[show]alice.png bob.png\nAlice:\n- Hi"
    Naming.update_database({"alice": ["alice.png"]})
    result = with_file(script, Compiler.load)
    Naming.clear_database()
    assert result["dialogues"]["head"]["character_images"] == ["alice.png", "bob.png&silent"]  # type: ignore[index]
    assert Naming("alice.png&silent").get_tags() == {"silent"}


def test_compiled_file() -> None:
    compiled = with_file(STORY, Compiler.load)
    assert with_file(json.dumps(compiled), Validator.validate, ".json") is True
    manager = DialoguesManager()
    with_file(json.dumps(compiled), manager.load, ".json")
    assert manager.to_dict() == load_story().to_dict()
    # dialogues were inside of sections before 3.0
    outdated = {**compiled, "compiler": {"version": 2, "reversion": 4, "compiledAt": 0}}  # type: ignore[dict-item]
    outdated["dialogues"] = {"section": outdated["dialogues"]}
    assert "compiled by VNS 2" in get_error(json.dumps(outdated), manager.load, ".json")


def test_broken_scripts() -> None:
    # these should always be a normal error that points to the correct line, and never crash Python
    for line, reason in {
        "[bgi": "Missing ']'",
        "= 1": "Missing variable name",
        "[jump]nowhere": "There is no dialogue with label 'nowhere'",
        "[option]Yes": "'->' cannot be found",
        "[section]old": "The [section] tag is removed in VNS 3.0",
        "x = @old + 1": "Global variables (@) are removed in VNS 3.0",
        # these used to be a different type of error without the line number, or no error at all
        "x = 99999999999": "out of range",
        "x = 5 5": "Unexpected '5'",
        "x = 1 +": "not complete",
        "x =": "empty value",
        "x += true": "only set a boolean",
        "x = " + "(" * 200000: "too many levels",
    }.items():
        error = get_error("[id]1\n[language]English\n\n// comment\nAlice:\n- Hi\n" + line)
        assert "line 7" in error and reason in error, error
    for lines, reason in {
        "x = 1 / 0": "by zero",
        "x = 1.5\nx /= 0": "by zero",
        "x = true\nx += 1": "because it is a bool",
        'x = "text"\nx += 1': "because it is a string",
        "x = y + 1": "'y' has not been set",
        "y ++": "'y' has not been set",
    }.items():
        script = "[id]1\n[language]English\n" + lines + "\nAlice:\n- Hi"
        error = get_error(script, DialoguesManager().load)
        assert reason in error, error
    assert "at least one dialogue" in get_error("[id]1\n[language]English")
    assert "Only .vns files" in get_error("[id]1", extension=".txt")


if __name__ == "__main__":
    for name, test in list(globals().items()):
        if name.startswith("test_"):
            print("- " + name)
            test()
    print("> Done")
