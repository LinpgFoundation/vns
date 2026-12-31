#include "tests.hpp"
#include "dialogueNext.hpp"
#include "naming.hpp"
#include <iostream>
#include "scriptProcessor.hpp"
#include "compiler.hpp"
#include "validator.hpp"
#include "functions.hpp"
#include "version.hpp"
// a release build turns assert off, which would make every test pass without testing anything
#undef NDEBUG
#include <cassert>

void Tests::SetTestFolderPath(const std::filesystem::path &dir) {
    EXAMPLE_VNS_TEST_FILES_DIR = dir;
    EXAMPLE_VNS_TEST_FILE = EXAMPLE_VNS_TEST_FILES_DIR / "chapter_example.vns";
    EXAMPLE_VNS_BRANCHES_TESTS_FILE = EXAMPLE_VNS_TEST_FILES_DIR / "chapter_branches_tests.vns";
    EXAMPLE_DUMMY_TEST_FILE = EXAMPLE_VNS_TEST_FILES_DIR / "dummy.txt";
}

void Tests::TestBasicFunctions() {
    // test version compatible feature
    assert(is_version_compatible("", VERSION, REVISION));
    assert(is_version_compatible("<=", VERSION, REVISION));
    assert(is_version_compatible(">=", VERSION, REVISION));
    assert(!is_version_compatible(">=", VERSION, REVISION + 1));
    assert(!is_version_compatible("<=", VERSION - 1, REVISION));
    assert(!is_version_compatible(">=", VERSION + 1, REVISION));
    assert(is_version_compatible("!<=", VERSION, REVISION));
    assert(is_version_compatible("!>=", VERSION, REVISION));
    assert(!is_version_compatible("!<=", VERSION - 1, REVISION + 1));
    assert(!is_version_compatible("!>=", VERSION + 1, REVISION));
}

DialoguesManager Tests::Compile(const std::string &script) {
    ScriptProcessor processor;
    processor.process("[id]1\n[language]English\n" + script);
    return processor.get_output();
}

std::string Tests::GetCompileError(const std::string &script) {
    try {
        Compile(script);
    } catch (const std::runtime_error &e) {
        return e.what();
    }
    return {};
}

std::string Tests::GetPlayError(const std::string &script) {
    const dialogues_t dialogues = Compile(script).to_map();
    try {
        DialoguesManager test_dialogues_manager;
        test_dialogues_manager.update(dialogues);
    } catch (const std::runtime_error &e) {
        return e.what();
    }
    return {};
}

bool Tests::FailsToCompileWith(const std::string &script, const std::string &text) {
    return GetCompileError(script).find(text) != std::string::npos;
}

void Tests::TestVersionCompatibility() {
    // use the examples from VEP 2, and do not rely on the version of the current compiler,
    // because the order of the revisions cannot be tested when the current revision is 0
    // 2.3 -> only 2.3
    assert(is_version_compatible("", 2, 3, 2, 3));
    assert(!is_version_compatible("", 2, 3, 2, 4));
    assert(!is_version_compatible("", 2, 3, 3, 3));
    // >=2.3 -> 2.3 and the later revisions of 2
    assert(!is_version_compatible(">=", 2, 3, 2, 2));
    assert(is_version_compatible(">=", 2, 3, 2, 3));
    assert(is_version_compatible(">=", 2, 3, 2, 4));
    assert(!is_version_compatible(">=", 2, 3, 3, 0));
    // <=2.3 -> 2.0 through 2.3
    assert(!is_version_compatible("<=", 2, 3, 1, 0));
    assert(is_version_compatible("<=", 2, 3, 2, 0));
    assert(is_version_compatible("<=", 2, 3, 2, 3));
    assert(!is_version_compatible("<=", 2, 3, 2, 4));
    // !>=2.3 -> 2.3 and everything after it
    assert(!is_version_compatible("!>=", 2, 3, 1, 4));
    assert(!is_version_compatible("!>=", 2, 3, 2, 2));
    assert(is_version_compatible("!>=", 2, 3, 2, 3));
    assert(is_version_compatible("!>=", 2, 3, 3, 0));
    // !<=2.3 -> 1.0 through 2.3
    assert(is_version_compatible("!<=", 2, 3, 1, 4));
    assert(is_version_compatible("!<=", 2, 3, 2, 3));
    assert(!is_version_compatible("!<=", 2, 3, 2, 4));
    assert(!is_version_compatible("!<=", 2, 3, 3, 0));
    // the tag itself should be compared with the version of the current compiler
    const std::string dialogue = "\nAlice:\n- Hi";
    const std::string current_version = std::to_string(VERSION) + "." + std::to_string(REVISION);
    const std::string next_version = std::to_string(VERSION) + "." + std::to_string(REVISION + 1);
    for (const std::string comparator: {"", ">=", "<=", "!>=", "!<="}) {
        assert(GetCompileError("[vns]" + comparator + current_version + dialogue).empty());
    }
    assert(FailsToCompileWith("[vns]>=" + next_version + dialogue, "Version incompatible"));
    assert(GetCompileError("[vns]!>=2.3" + dialogue).empty());
    assert(FailsToCompileWith("[vns]!<=2.3" + dialogue, "Version incompatible"));
}

void Tests::TestNameWithoutTag() {
    const std::string test_name_str = "maria.png";
    const Naming test_name(test_name_str);
    assert(test_name.get_name() == test_name_str);
    assert(test_name.get_tags().empty());
    assert(!test_name.contains_tag("silent"));
    assert(test_name.to_string() == test_name_str);
}

void Tests::TestNameWithTags() {
    const std::string test_name_str = "maria.png&silent&hide";
    const std::string test_name_img = "maria.png";
    const Naming test_name(test_name_str);
    assert(test_name.get_name() == test_name_img);
    assert(test_name.equal(test_name_img));
    assert(test_name.equal(Naming(test_name_img)));
    assert(test_name.equal(test_name_str));
    assert(test_name.equal(Naming(test_name_str)));
    const std::unordered_set<std::string> expected_tags = {"silent", "hide"};
    assert(test_name.get_tags() == expected_tags);
    assert(test_name.contains_tag("hide"));
    assert(test_name.contains_tag("silent"));
}

void Tests::TestNullNext() {
    const DialogueNext test_null_next;
    assert(test_null_next.is_null());
    assert(!test_null_next.has_multi_targets());
    assert(test_null_next.has_type("default"));
    assert(test_null_next.get_target().empty());
}

void Tests::TestSingleTargetNext() {
    const DialogueNext single_target_next(dialogue_next_t({
        {"type", "default"},
        {"target", "~1"}
    }));
    assert(!single_target_next.is_null());
    assert(!single_target_next.has_multi_targets());
    assert(single_target_next.has_type("default"));
    assert(single_target_next.get_target() == "~1");
}

void Tests::TestMultiTargetsNext() {
    const std::unordered_map<std::string, std::string> t1 = {{"hello1", "world1"}};
    const std::unordered_map<std::string, std::string> t2 = {{"hello2", "world2"}};
    const multi_targets_t target_v = {t1, t2};
    const DialogueNext multi_targets_next(dialogue_next_t({
        {"type", "default"},
        {"target", target_v}
    }));
    assert(!multi_targets_next.is_null());
    assert(multi_targets_next.has_multi_targets());
    assert(multi_targets_next.has_type("default"));
    assert(multi_targets_next.get_targets().size() == 2);
}

void Tests::TestScriptProcessor() {
    ScriptProcessor test_processor;
    test_processor.process(EXAMPLE_VNS_TEST_FILE);
    assert(test_processor.get_id() == "chapter1_dialogs_English");
    assert(test_processor.get_language() == "English");
    // test split and join to make sure they are working
    const std::vector<std::string> vns_lines = load_file_as_lines(EXAMPLE_VNS_TEST_FILE);
    const std::string vns_raw = join(vns_lines, "\n");
    const std::vector<std::string> vns_lines2 = split(vns_raw, '\n');
    assert(vns_lines.size() == vns_lines2.size());
    assert(vns_lines == vns_lines2);
    // reset test_processor
    test_processor = ScriptProcessor();
    // test processing raw vns string
    test_processor.process(vns_raw);
    assert(test_processor.get_id() == "chapter1_dialogs_English");
    assert(test_processor.get_language() == "English");
    // the result should be the same if there is a byte order mark
    ScriptProcessor test_processor_with_mark;
    test_processor_with_mark.process(ScriptProcessor::BYTE_ORDER_MARK + vns_raw);
    assert(test_processor_with_mark.get_id() == "chapter1_dialogs_English");
    assert(test_processor_with_mark.get_output().to_json() == test_processor.get_output().to_json());
}

void Tests::TestRemovedSyntax() {
    const std::string dialogue = "\nAlice:\n- Hi\n";
    // the first section should be removed (VEP 5)
    assert(FailsToCompileWith("[section]first" + dialogue, "Remove it"));
    assert(FailsToCompileWith("[sect]first" + dialogue, "Remove it"));
    // any section after that should be replaced, even if the first one has already been removed
    assert(FailsToCompileWith(dialogue + "[section]second" + dialogue, "Use [label] instead"));
    // the replacement should keep the dialogues apart, just like a section
    DialoguesManager migrated = Compile(dialogue + "[end]\n[label]second" + dialogue);
    assert(!migrated.get_dialogue("head").has_next());
    assert(!migrated.get_dialogue("second").has_previous());
    // global variables should be rejected no matter which side they are on (VEP 6)
    for (const std::string line: {"@a = 1", "@a += 1", "@a ++", "@a --", "a = @b", "a = 1 + @b", "a += @b"}) {
        assert(FailsToCompileWith(line + dialogue, "Global variables (@) are removed"));
    }
    // but @ is fine as long as it is just text
    assert(GetCompileError("a = \"alice@example.com\"" + dialogue + "- Hi @Bob").empty());
}

void Tests::TestMalformedLines() {
    // malformed lines should be reported like any other error, instead of crashing the program or reading out of bounds
    const std::string dialogue = "\nAlice:\n- Hi";
    for (const std::string line: {"[", "[bgi", "[bgi bg1.png", "[option yes->end"}) {
        assert(FailsToCompileWith(line + dialogue,
                                  "Line 3\n  >>|" + line + "|\nFail to compile due to: Missing ']'"));
    }
    for (const std::string line: {"=", "= 1", "====="}) {
        assert(FailsToCompileWith(line + dialogue,
                                  "Line 3\n  >>|" + line + "|\nFail to compile due to: Missing variable name"));
    }
    // the line number should be the one in the original script, so empty lines and comments also count
    for (const std::string line: {"[bgi", "[not_a_tag]"}) {
        assert(FailsToCompileWith("\n// comment\n" + dialogue + "\n\n" + line, "Line 9\n  >>|" + line + "|"));
    }
    // a version that is too large to be a number
    assert(FailsToCompileWith("[vns]99999999999999999999999.0" + dialogue, "Line 3"));
    // the result will not be valid without any dialogue
    assert(FailsToCompileWith("", "There has to be at least one dialogue"));
    assert(FailsToCompileWith("x = 1", "There has to be at least one dialogue"));
}

void Tests::TestMalformedVariables() {
    // these should be found by the compiler, instead of giving a wrong result or an error that does not make any sense
    const std::string dialogue = "\nAlice:\n- Hi";
    const std::string too_deep = std::string(100000, '(') + "1" + std::string(100000, ')');
    for (const auto &[line, reason]: std::vector<std::pair<std::string, std::string> >{
             // a part of the expression used to be ignored
             {"x = 5 5", "Unexpected '5'"}, {"x = 5 $ 3", "Unexpected '$ 3'"},
             {"x = (1 + 2)) * 3", "Unexpected ') * 3'"},
             {"x = y z", "Unexpected 'z'"}, {"x == 5", "Unexpected '= 5'"}, {"x = 'Alice'", "Unexpected ''Alice''"},
             // something is missing
             {"x = 1 +", "not complete"}, {"x += 2 *", "not complete"}, {"x = (1 + 2", "Expected ')'"},
             {"x = 2 * * 3", "Unexpected '* 3'"}, {"x = & + 1", "Unexpected '& + 1'"}, {"x = ()", "Unexpected ')'"},
             {"x =", "empty value"}, {"x = \"", "missing close quotation mark"},
             // not a number, or too large to be one
             {"x = 1.2.3", "'1.2.3' is not a number"}, {"x = 99999999999", "out of range"},
             {"x = -2147483649", "out of range"}, {"x = 1.0e99", "out of range"},
             {"x += 1 + 99999999999", "out of range"},
             // only numbers can be calculated
             {"x += true", "only set a boolean"}, {"x += false", "only set a boolean"},
             {"x += \"a\"", "only set a string"},
             // names that cannot be used in an expression
             {"my gold = 5", "cannot be the name"}, {"my gold ++", "cannot be the name"},
             {"5 = 3", "cannot be the name"},
             {"x >= 5", "cannot be the name"}, {"& = 5", "cannot be the name"}, {"+= 5", "Missing variable name"},
             {"++", "Missing variable name"},
             // running out of stack will crash the program
             {"x = " + too_deep, "too many levels"}, {"x = 0 + " + std::string(100000, '-') + "1", "too many levels"}
         }) {
        const std::string error = GetCompileError(line + dialogue);
        assert(error.starts_with("Line 3\n") && error.find(reason) != std::string::npos);
    }
    // the compiler does not know what the variables are, so it should not guess
    assert(GetCompileError("x = 1 / (y - z)" + dialogue).empty());
    assert(GetCompileError("x = " + std::string(20, '(') + "1" + std::string(20, ')') + dialogue).empty());
    // which means that these can only be found when the story is being played
    for (const std::string line: {"x = y", "x = y + 1", "x = 1\nx += y", "y ++", "y -= 1", "x = &y"}) {
        assert(GetPlayError(line + dialogue).find("y' has not been set") != std::string::npos);
    }
    // the result should never turn into a different number just because it is too large
    for (const std::string line: {
             "x = 2000000000\nx += 2000000000", "x = -2000000000 - 2000000000", "x = 100000 * 100000",
             "x = -2147483648\nx /= -1"
         }) {
        assert(GetPlayError(line + dialogue).find("out of range") != std::string::npos);
    }
}

void Tests::TestCompiler() {
    // compile the file
    Compiler::compile(EXAMPLE_VNS_TEST_FILE, EXAMPLE_VNS_TEST_FILES_DIR);
    // make sure the output file exists
    const std::filesystem::path outFileName = "chapter1_dialogs_English.json";
    const std::filesystem::path jsonPath = EXAMPLE_VNS_TEST_FILES_DIR / outFileName;
    assert(std::filesystem::exists(jsonPath));
    // make sure the file is in the correct format
    Validator::ensure(jsonPath);
    // try to load the JSON file
    DialoguesManager test_dialogues_manager;
    test_dialogues_manager.load(jsonPath);
    // test_dialogues_manager's default current dialogue will be set to head
    assert(test_dialogues_manager.get_current()->id == "head");
    // test_dialogues_manager's head should have sound effects
    assert(test_dialogues_manager.get_current()->sound_effects.size() == 1);
    assert(test_dialogues_manager.get_current()->sound_effects[0] == "intro_chime.wav");
    // test_dialogues_manager's head should have a single target next
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    // test_dialogues_manager's head should have ~01 as the next
    assert(test_dialogues_manager.get_current()->next.get_target() == "~01");
    // test next method
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~01");
    assert(test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->previous == "head");
    // sound effects should be cleared after each dialogue
    assert(test_dialogues_manager.get_current()->sound_effects.empty());
    // test previous method
    test_dialogues_manager.previous();
    assert(test_dialogues_manager.get_current()->id == "head");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~01");
    // test multiple sound effects on ~03 (Test Character 1's dialogue after scene change)
    test_dialogues_manager.set_current_dialogue_id("~03");
    assert(test_dialogues_manager.get_current()->sound_effects.size() == 2);
    assert(test_dialogues_manager.get_current()->sound_effects[0] == "footsteps.wav");
    assert(test_dialogues_manager.get_current()->sound_effects[1] == "door_open.wav");
    // assume branches are compiled correctly
    test_dialogues_manager.set_current_dialogue_id("branch_choices");
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_multi_targets());
    assert(test_dialogues_manager.get_current()->next.get_targets().size() == 2);
    // branch_choices should not have sound effects (they were only for ~03)
    assert(test_dialogues_manager.get_current()->sound_effects.empty());
    // Test that branches maintain correct previous dialogue references
    // Both "last_one" and "jumping_point1" should track back to "branch_choices"
    test_dialogues_manager.set_current_dialogue_id("last_one");
    assert(test_dialogues_manager.get_current()->previous == "branch_choices");
    test_dialogues_manager.set_current_dialogue_id("jumping_point1");
    assert(test_dialogues_manager.get_current()->previous == "branch_choices");
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->previous == "jumping_point1");
    assert(!test_dialogues_manager.get_current()->has_next());
    // remove the output JSON file as it is no longer necessary
    std::filesystem::remove(jsonPath);

    // test folder compile
    const std::filesystem::path testFolderPath = EXAMPLE_VNS_TEST_FILES_DIR / "test_folder";
    const std::filesystem::path testChildFolderPath = testFolderPath / "child_folder";
    const std::filesystem::path testAnotherOutFolderPath = EXAMPLE_VNS_TEST_FILES_DIR / "test_out";
    // remove possible caches due to an error
    if (exists(testFolderPath))
        std::filesystem::remove_all(testFolderPath);
    if (exists(testAnotherOutFolderPath))
        std::filesystem::remove_all(testAnotherOutFolderPath);
    // create a new folder
    std::filesystem::create_directories(testChildFolderPath);
    // copy vns files
    std::filesystem::copy_file(EXAMPLE_VNS_TEST_FILE, testFolderPath / EXAMPLE_VNS_TEST_FILE.filename());
    std::filesystem::copy_file(EXAMPLE_VNS_TEST_FILE, testChildFolderPath / EXAMPLE_VNS_TEST_FILE.filename());
    // copy dummy files
    std::filesystem::copy_file(EXAMPLE_DUMMY_TEST_FILE, testFolderPath / EXAMPLE_DUMMY_TEST_FILE.filename());
    std::filesystem::copy_file(EXAMPLE_DUMMY_TEST_FILE, testChildFolderPath / EXAMPLE_DUMMY_TEST_FILE.filename());
    // try to compile the folder recursively
    Compiler::compile(testFolderPath);
    // make sure all vns files were compiled
    Validator::ensure(testFolderPath / "chapter1_dialogs_English.json");
    Validator::ensure(testChildFolderPath / "chapter1_dialogs_English.json");
    // once files existence check pass, remove the files before the next test
    std::filesystem::remove(testFolderPath / "chapter1_dialogs_English.json");
    std::filesystem::remove(testChildFolderPath / "chapter1_dialogs_English.json");

    // try to compile the scripts and save the result to another folder
    Compiler::compile(testFolderPath, testAnotherOutFolderPath);
    // make sure all vns files were compiled
    Validator::ensure(testAnotherOutFolderPath / "chapter1_dialogs_English.json");
    Validator::ensure(testAnotherOutFolderPath / testChildFolderPath.filename() / "chapter1_dialogs_English.json");
    // make sure the output is not saved to where it is not supposed to be saved
    assert(!exists(testFolderPath / "chapter1_dialogs_English.json"));
    assert(!exists(testChildFolderPath / "chapter1_dialogs_English.json"));
    // once files existence check pass, remove the files before the next test
    std::filesystem::remove_all(testAnotherOutFolderPath);

    // try to compile the folder recursively, with multi-threading
    Compiler::parallel_compile(testFolderPath);
    // make sure all vns files were compiled
    Validator::ensure(testFolderPath / "chapter1_dialogs_English.json");
    Validator::ensure(testChildFolderPath / "chapter1_dialogs_English.json");
    // once files existence check pass, remove the files before the next test
    std::filesystem::remove(testFolderPath / "chapter1_dialogs_English.json");
    std::filesystem::remove(testChildFolderPath / "chapter1_dialogs_English.json");

    // try to compile the scripts with multi-threading and save the result to another folder
    Compiler::parallel_compile(testFolderPath, testAnotherOutFolderPath);
    // make sure all vns files were compiled
    Validator::ensure(testAnotherOutFolderPath / "chapter1_dialogs_English.json");
    Validator::ensure(testAnotherOutFolderPath / testChildFolderPath.filename() / "chapter1_dialogs_English.json");
    // make sure output is not saved to where it is not supposed to be saved
    assert(!exists(testFolderPath / "chapter1_dialogs_English.json"));
    assert(!exists(testChildFolderPath / "chapter1_dialogs_English.json"));
    // once files existence check pass, remove the files before the next test
    std::filesystem::remove_all(testAnotherOutFolderPath);

    // remove test folder after finish testing
    std::filesystem::remove_all(testFolderPath);
}

void Tests::TestDialoguesManager() {
    DialoguesManager test_dialogues_manager;
    // load test file
    test_dialogues_manager.load(EXAMPLE_VNS_TEST_FILE);
    // test_dialogues_manager's default current dialogue will be set to head
    assert(test_dialogues_manager.get_current()->id == "head");
    // test set set_current_dialogue_id
    test_dialogues_manager.set_current_dialogue_id("~01");
    assert(test_dialogues_manager.get_current()->id == "~01");
    // reset to head and test next
    test_dialogues_manager.set_current_dialogue_id("head");
    assert(test_dialogues_manager.get_current_dialogue_id() == "head");
    // test next
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~01");
    // test events and variables
    assert(std::get<bool>(test_dialogues_manager.get_variable("section1_end")) == true);
    assert(test_dialogues_manager.get_variable<int>("chapter_passed") == 1);
    test_dialogues_manager.next();
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~03");
    assert(test_dialogues_manager.get_variable<int>("chapter_passed") == 1);
    assert(test_dialogues_manager.get_variable<int>("mod_n") == 2);
    assert(test_dialogues_manager.get_variable<int>("test_multi") == 9);
    assert(test_dialogues_manager.get_variable<int>("mod_result") ==
           test_dialogues_manager.get_variable<int>("chapter_passed"));
    assert(test_dialogues_manager.get_dialogues().size() == 8);
    assert(test_dialogues_manager.get_current()->has_next() &&
           test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "branch_choices");
    // go back to head for removal tests
    test_dialogues_manager.set_current_dialogue_id("head");
    assert(test_dialogues_manager.get_current()->id == "head");
    // test remove head
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~01");
    test_dialogues_manager.remove_current_dialogue();
    assert(!test_dialogues_manager.contains_dialogue("~01"));
    assert(test_dialogues_manager.get_current()->id == "head");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~02");
    // check if the current head's next is correct
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~02");
    assert(test_dialogues_manager.get_current()->previous == "head");
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~03");
    // remove ~02 and see whether everything is correct
    test_dialogues_manager.remove_current_dialogue();
    assert(!test_dialogues_manager.contains_dialogue("~02"));
    // not that current dialogue will be reset back to head
    assert(test_dialogues_manager.get_current()->id == "head");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~03");
    // ~03 should be the new head.next
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~03");
    assert(test_dialogues_manager.get_current()->previous == "head");
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "branch_choices");
    // remove jumping_point1 and see if branch_choices got updated correctly
    test_dialogues_manager.remove_dialogue("jumping_point1");
    assert(!test_dialogues_manager.contains_dialogue("jumping_point1"));
    assert(test_dialogues_manager.get_current()->id == "~03");
    assert(test_dialogues_manager.get_current()->previous == "head");
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "branch_choices");
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->next.has_multi_targets());
    assert(!test_dialogues_manager.get_current()->next.contains_target("jumping_point1"));
    // head cannot be removed if it goes back to itself, because there is nothing to replace it
    test_dialogues_manager = Compile("[label]start\nAlice:\n- Hi\n[jump]start");
    bool has_failed = false;
    try {
        test_dialogues_manager.remove_dialogue("head");
    } catch (const std::runtime_error &) {
        has_failed = true;
    }
    assert(has_failed);
    assert(test_dialogues_manager.get_current()->narrator == "Alice");
}

void Tests::TestLoadingAnotherScript() {
    // what the result should look like if the second script is the only one that has ever been loaded
    DialoguesManager expected_dialogues_manager;
    expected_dialogues_manager.load(EXAMPLE_VNS_BRANCHES_TESTS_FILE);
    // load the first script, and go to ~01 so there are some local variables
    DialoguesManager test_dialogues_manager;
    test_dialogues_manager.load(EXAMPLE_VNS_TEST_FILE);
    test_dialogues_manager.next();
    assert(test_dialogues_manager.contains_variable("chapter_passed"));
    test_dialogues_manager.set_variable("&chapters_read", 1);
    // only persistent variables should be kept after loading the second script
    test_dialogues_manager.load(EXAMPLE_VNS_BRANCHES_TESTS_FILE);
    assert(test_dialogues_manager.get_current_dialogue_id() == "head");
    assert(test_dialogues_manager.to_json() == expected_dialogues_manager.to_json());
    assert(!test_dialogues_manager.contains_variable("chapter_passed"));
    assert(test_dialogues_manager.get_variable<int>("&chapters_read") == 1);
    // same for a compiled script
    test_dialogues_manager.load(EXAMPLE_VNS_TEST_FILE);
    test_dialogues_manager.update(expected_dialogues_manager.to_json());
    assert(test_dialogues_manager.to_json() == expected_dialogues_manager.to_json());
    // the current script should not be affected if the new one cannot be loaded, in this case because of missing head
    test_dialogues_manager.next();
    bool has_failed = false;
    try {
        test_dialogues_manager.update(dialogues_t({{"not_head", {}}}));
    } catch (const std::runtime_error &) {
        has_failed = true;
    }
    assert(has_failed);
    assert(test_dialogues_manager.get_current_dialogue_id() == "~01");
    assert(test_dialogues_manager.to_json() == expected_dialogues_manager.to_json());
}

void Tests::TestSharingDialogues() {
    // every manager should have its own dialogues, so changing one of them should not affect the others
    DialoguesManager original = Compile("Alice:\n- Hi\nBob:\n- Bye");
    DialoguesManager copied(original);
    DialoguesManager assigned;
    assigned = original;
    for (DialoguesManager *manager: {&copied, &assigned}) {
        assert(manager->to_json() == original.to_json());
        manager->get_dialogue("head").narrator = "Carol";
        assert(original.get_dialogue("head").narrator == "Alice");
    }
    // a dialogue can be kept after the manager no longer has it
    const std::shared_ptr<Dialogue> dialogue = original.get_dialogue("head").shared_from_this();
    // and it should be up to date until then
    original.set_dialogue("head", dialogue_t({{"narrator", std::string("Dave")}}));
    assert(dialogue->narrator == "Dave");
    original.load(EXAMPLE_VNS_TEST_FILE);
    assert(dialogue->narrator == "Dave");
    assert(original.get_current() != dialogue.get());
}

void Tests::TestBranching() {
    // try to compile the script
    // Compiler::compile(EXAMPLE_VNS_BRANCHES_TESTS_FILE);
    // init a manager for loading the script
    DialoguesManager test_dialogues_manager;
    // load test file
    test_dialogues_manager.load(EXAMPLE_VNS_BRANCHES_TESTS_FILE);
    // test_dialogues_manager's default current dialogue will be set to head
    assert(test_dialogues_manager.get_current()->id == "head");
    // assert next is ~01
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "~01");
    // go to next
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "~01");
    // make sure next is first_jump
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "first_jump");
    // go to next - first_jump
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "first_jump");
    assert(test_dialogues_manager.get_current()->previous == "~01");
    // continue
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->previous == "first_jump");
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    test_dialogues_manager.next();
    // make sure next is no_prev_jump
    assert(test_dialogues_manager.get_current()->has_next());
    assert(test_dialogues_manager.get_current()->next.has_single_target());
    assert(test_dialogues_manager.get_current()->next.get_target() == "no_prev_jump");
    // now we are at no_prev_jump
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "no_prev_jump");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->has_next());
    // jump into jump_prev
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "jump_prev");
    assert(test_dialogues_manager.get_current()->has_previous());
    assert(test_dialogues_manager.get_current()->has_next());
    // jump into the_end
    test_dialogues_manager.next();
    assert(test_dialogues_manager.get_current()->id == "the_end");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(!test_dialogues_manager.get_current()->has_next());
    // check ~02, which is a void
    test_dialogues_manager.set_current_dialogue_id("~02");
    assert(test_dialogues_manager.get_current()->id == "~02");
    assert(!test_dialogues_manager.get_current()->has_previous());
    assert(!test_dialogues_manager.get_current()->has_next());
}

void Tests::TestExpressions() {
    const std::vector<std::pair<std::string, event_data_t> > expected_results = {
        // it should not matter whether the float or the int comes first
        {"x = 1.5 + 2", 3.5f}, {"x = 1.5 - 2", -0.5f}, {"x = 1.5 * 2", 3.0f}, {"x = 1.5 / 2", 0.75f},
        {"x = 2 + 1.5", 3.5f}, {"x = 2 - 1.5", 0.5f}, {"x = 2 * 1.5", 3.0f}, {"x = 3 / 1.5", 2.0f},
        // dividing two ints can also give a float
        {"x = 10 / 4 * 2", 5.0f}, {"x = 10 / 4 - 1", 1.5f},
        // same for changing a variable that already exists
        {"x = 1.5\nx += 2", 3.5f}, {"x = 1.5\nx -= 2", -0.5f}, {"x = 1.5\nx *= 2", 3.0f}, {"x = 1.5\nx /= 2", 0.75f},
        // ints should stay as ints
        {"x = 7 - 2 * 3", 1}, {"x = 8 / 2", 4},
        // anything can be negative
        {"y = 3\nx = -y", -3}, {"y = 1.5\nx = -y", -1.5f}, {"x = 3 * -2", -6}, {"x = 5 - -2", 7},
        {"x = -(1 + 2) * 2", -6},
        {"x = -5", -5}, {"x = -2147483648", -2147483647 - 1}, {"x = -2147483648\nx %= -1", 0},
        // spaces and tabs do not matter
        {"x=(1+2)*3", 9}, {"x =  ( 1 +\t2 )  * 3 ", 9},
        // variables can also be in other languages (the bytes are two Chinese characters), or start with a digit
        {"\xE9\x87\x91\xE5\xB8\x81 = 5\nx = \xE9\x87\x91\xE5\xB8\x81 + 1", 6}, {"&2nd_y = 5\nx = &2nd_y * 2", 10},
        // variables can be copied, no matter what they are
        {"y = \"Hello world\"\nx = y", std::string("Hello world")}, {"y = true\nx = y", true},
        {"&y = 1.5\nx = &y", 1.5f}
    };
    for (const auto &[lines, expected_result]: expected_results) {
        DialoguesManager test_dialogues_manager;
        test_dialogues_manager.update(Compile(lines + "\nAlice:\n- Hi").to_map());
        assert(test_dialogues_manager.get_variable("x") == expected_result);
    }
    // dividing by zero should always be an error, no matter what the types are and where the zero is from
    for (const std::string lines: {
             "x = 5 / 0", "x = 5.5 / 0", "x = 5 / 0.0", "x = 5.5 / 0.0", "x = 0 / 0", "x = 5 % 0", "x = 5\nx /= 0",
             "x = 5.5\nx /= 0", "x = 5\nx /= 0.0", "x = 5\nx %= 0", "y = 0\nx = 5 / y", "x = 5 / (2 - 2)"
         }) {
        assert(GetPlayError(lines + "\nAlice:\n- Hi").find("by zero") != std::string::npos);
    }
}

void Tests::TestKeepingChoices() {
    // the choices should still be there, no matter which tag comes after them
    for (const std::string tag: {"", "[end]\n", "[scene]bg.png\n"}) {
        DialoguesManager output = Compile("Alice:\n- Hi\n[option]A->a\n[option]B->b\n" + tag +
                                          "[label]a\nAlice:\n- A\n[end]\n[label]b\nAlice:\n- B");
        const DialogueNext &choices = output.get_dialogue("head").next;
        assert(choices.has_type("options"));
        assert(choices.get_targets().size() == 2);
        assert(choices.contains_target("a"));
        assert(choices.contains_target("b"));
        // the tag should also do what it is supposed to do
        assert(output.get_dialogue("a").background_image == (tag.starts_with("[scene]") ? "bg.png" : ""));
    }
}

void Tests::TestContinuingIntoLabel() {
    // merge is targeted by a, which should not stop b from continuing into it
    const std::string before_merge = "Alice:\n- Hi\n[option]A->a\n[option]B->b\n"
            "[label]a\nAlice:\n- A\n[jump]merge\n[label]b\nAlice:\n- B\n";
    const std::string merge = "[label]merge\nAlice:\n- Merge";
    DialoguesManager output = Compile(before_merge + merge);
    assert(output.get_dialogue("a").next.get_target() == "merge");
    assert(output.get_dialogue("b").next.get_target() == "merge");
    assert(!output.get_dialogue("merge").has_next());
    // the choices should not be affected by the label right below them
    assert(output.get_dialogue("head").next.has_type("options"));
    assert(output.get_dialogue("head").next.get_targets().size() == 2);
    // it should only stop when there is an [end]
    output = Compile(before_merge + "[end]\n" + merge);
    assert(output.get_dialogue("a").next.get_target() == "merge");
    assert(!output.get_dialogue("b").has_next());
}

void Tests::TestLabels() {
    const std::string dialogue = "Alice:\n- Hi\n";
    // jumps and options can only target a label that exists
    for (const std::string line: {"[jump]nowhere", "[jump_]nowhere", "[option]Go->nowhere"}) {
        assert(FailsToCompileWith(dialogue + line,
                                  "Line 5\n  >>|" + line +
                                  "|\nFail to compile due to: There is no dialogue with label 'nowhere'"));
        // which also has to have a dialogue
        assert(FailsToCompileWith(dialogue + line + "\n[label]nowhere", "There is no dialogue with label 'nowhere'"));
    }
    for (const std::string line: {"[jump]", "[jump_]", "[option]Go->"}) {
        assert(FailsToCompileWith(dialogue + line, "Missing the label to go to"));
    }
    // other than null, which means there is nowhere to go
    assert(!Compile(dialogue + "[jump]null\n" + dialogue).get_dialogue("head").has_next());
    // options need to have an arrow, and a dialogue above them
    assert(FailsToCompileWith(dialogue + "[option]Go", "'->' cannot be found"));
    assert(FailsToCompileWith("[option]Go->a\n[label]a\n" + dialogue, "there is not previous dialogue"));
    // a label cannot be used twice, or be the same as the id of another dialogue
    assert(FailsToCompileWith(dialogue + "[label]a\n" + dialogue + "[label]a\n" + dialogue,
                              "Line 8\n  >>|[label]a|\nFail to compile due to: 'a' is already used by another dialogue"));
    assert(FailsToCompileWith(dialogue + "[label]~02\n" + dialogue + dialogue, "'~02' is already used"));
    // the first dialogue is always head, but it should still be possible to target it with its label
    DialoguesManager output = Compile(
        "[label]start\n" + dialogue + dialogue + "[option]Again->start\n[option]Leave->end\n"
        "[label]end\n" + dialogue);
    assert(output.contains_dialogue("head"));
    assert(output.get_dialogue("~01").next.contains_target("head"));
    assert(output.get_dialogue("~01").next.contains_target("end"));
    assert(FailsToCompileWith("[label]start\n" + dialogue + "[label]start\n" + dialogue, "'start' is already used"));
}

void Tests::TestLinesEndingWithColon() {
    // only a narrator can start a dialogue, even though notes and contents can also end with a colon
    DialoguesManager output = Compile("# Characters:\nAlice:\n- Here is the list:\n[jump]second\n"
        "[label]second\n# Scene 2:\nBob:\n- Hi\nBob:\n- Bye");
    assert(output.get_dialogues().size() == 3);
    assert(output.get_dialogue("head").notes == std::vector<std::string>{"Characters:"});
    assert(output.get_dialogue("head").contents == std::vector<std::string>{"Here is the list:"});
    assert(output.get_dialogue("head").next.get_target() == "second");
    assert(output.get_dialogue("second").notes == std::vector<std::string>{"Scene 2:"});
    assert(output.get_dialogue("second").next.get_target() == "~02");
    // contents without a narrator are still not allowed
    assert(FailsToCompileWith("Alice:\n- Hi\n# note\n- Here is the list:", "Invalid code or content!"));
}

void Tests::TestCommentsAndNotes() {
    // comments should be removed, but links should be kept
    const std::vector<std::pair<std::string, std::string> > expected_contents = {
        {"See https://vns.wiki now", "See https://vns.wiki now"},
        {"See https://vns.wiki//docs // comment", "See https://vns.wiki//docs"},
        {"https://vns.wiki", "https://vns.wiki"},
        {"Hi // see https://vns.wiki", "Hi"}, {"Hi//comment", "Hi"}, {"Here:// comment", "Here:"}
    };
    for (const auto &[content, expected_content]: expected_contents) {
        assert(Compile("Alice:\n- " + content).get_dialogue("head").contents == std::vector{expected_content});
    }
    assert(Compile("[bgm]https://vns.wiki/a.ogg // comment\nAlice:\n- Hi").get_dialogue("head").background_music ==
           "https://vns.wiki/a.ogg");
    assert(Compile("// https://vns.wiki\nThe dev://comment\n- Hi").get_dialogue("head").narrator == "The dev");
    // which includes links in a variable
    DialoguesManager test_dialogues_manager;
    test_dialogues_manager.update(Compile("x = \"https://vns.wiki\" // comment\nAlice:\n- Hi").to_map());
    assert(test_dialogues_manager.get_variable<std::string>("x") == "https://vns.wiki");
    // notes do not need a space after #, and the ones without anything should be ignored
    assert(Compile("#\n#first\n# second\n#\nAlice:\n- Hi").get_dialogue("head").notes ==
           (std::vector<std::string>{"first", "second"}));
}

void Tests::TestExtraSpaces() {
    const std::vector<std::string> names = {"a", "b"};
    DialoguesManager output = Compile("[sfx]  a   b\n[show]c  a \t b\n[hide]c  d\nAlice:\n- Hi");
    assert(output.get_dialogue("head").sound_effects == names);
    assert(output.get_dialogue("head").character_images == (std::vector<std::string>{"a&silent", "b&silent"}));
    output = Compile("[show]c\n[display]a  b\nAlice:\n- Hi");
    assert(output.get_dialogue("head").character_images == (std::vector<std::string>{"a&silent", "b&silent"}));
}

void Tests::TestOutdatedFile() {
    // dialogues were inside of sections before 3.0
    nlohmann::json data = {
        {"compiler", {{"version", 2}, {"reversion", 4}, {"patch", 0}, {"compiledAt", 0}}},
        {"dialogues", {{"section", {{"head", {{"narrator", "Alice"}}}}}}}, {"id", "1"}, {"language", "English"}
    };
    assert(!Validator::validate(data));
    std::string error;
    try {
        Validator::ensure(data);
    } catch (const std::runtime_error &e) {
        error = e.what();
    }
    assert(error.find("(it was compiled by VNS 2, please compile the script again with VNS ") != std::string::npos);
    // it should be fine without the section
    data["dialogues"] = data["dialogues"]["section"];
    assert(Validator::validate(data));
    // but the types still need to be correct
    data["dialogues"]["head"]["notes"] = 1;
    assert(!Validator::validate(data));
    data["dialogues"]["head"].erase("notes");
    data["dialogues"]["head"]["sound_effects"] = 1;
    assert(!Validator::validate(data));
}

void Tests::TestAll() {
    std::cout << "- Test basic functions\n";
    TestBasicFunctions();
    std::cout << "- Test version compatibility\n";
    TestVersionCompatibility();
    std::cout << "- Test naming and tags\n";
    TestNameWithoutTag();
    TestNameWithTags();
    std::cout << "- Test empty next\n";
    TestNullNext();
    std::cout << "- Test not empty single target next\n";
    TestSingleTargetNext();
    std::cout << "- Test not empty multiple targets next\n";
    TestMultiTargetsNext();
    std::cout << "- Test script processor\n";
    TestScriptProcessor();
    std::cout << "- Test removed syntax\n";
    TestRemovedSyntax();
    std::cout << "- Test malformed lines\n";
    TestMalformedLines();
    std::cout << "- Test malformed variables\n";
    TestMalformedVariables();
    std::cout << "- Test compiler\n";
    TestCompiler();
    std::cout << "- Test branching\n";
    TestBranching();
    std::cout << "- Test keeping choices\n";
    TestKeepingChoices();
    std::cout << "- Test continuing into label\n";
    TestContinuingIntoLabel();
    std::cout << "- Test labels\n";
    TestLabels();
    std::cout << "- Test lines ending with colon\n";
    TestLinesEndingWithColon();
    std::cout << "- Test comments and notes\n";
    TestCommentsAndNotes();
    std::cout << "- Test extra spaces\n";
    TestExtraSpaces();
    std::cout << "- Test outdated file\n";
    TestOutdatedFile();
    std::cout << "- Test expressions\n";
    TestExpressions();
    std::cout << "- Test Dialogues Manager\n";
    TestDialoguesManager();
    std::cout << "- Test loading another script\n";
    TestLoadingAnotherScript();
    std::cout << "- Test sharing dialogues\n";
    TestSharingDialogues();
    std::cout << "> Done\n";
}