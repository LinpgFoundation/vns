#ifndef TESTS_HPP
#define TESTS_HPP

#include <filesystem>
#include <string>

class DialoguesManager;

class Tests {
    static std::filesystem::path inline EXAMPLE_VNS_TEST_FILES_DIR;
    static std::filesystem::path inline EXAMPLE_VNS_TEST_FILE;
    static std::filesystem::path inline EXAMPLE_VNS_BRANCHES_TESTS_FILE;
    static std::filesystem::path inline EXAMPLE_DUMMY_TEST_FILE;

    // compile the given script (without id and language)
    static DialoguesManager Compile(const std::string &);

    // compile the given script (without id and language) and return the error message, which is empty if there is none
    static std::string GetCompileError(const std::string &);

    // same as above, but the script should be able to compile, and only fail when the story is being played
    static std::string GetPlayError(const std::string &);

    // if the given script (without id and language) fails to compile with an error message that contains the given text
    static bool FailsToCompileWith(const std::string &, const std::string &);

    static void TestBasicFunctions();

    static void TestVersionCompatibility();

    static void TestNameWithoutTag();

    static void TestNameWithTags();

    static void TestNullNext();

    static void TestSingleTargetNext();

    static void TestMultiTargetsNext();

    static void TestScriptProcessor();

    static void TestRemovedSyntax();

    static void TestMalformedLines();

    static void TestMalformedVariables();

    static void TestCompiler();

    static void TestDialoguesManager();

    static void TestLoadingAnotherScript();

    static void TestSharingDialogues();

    static void TestExpressions();

    static void TestBranching();

    static void TestKeepingChoices();

    static void TestContinuingIntoLabel();

    static void TestLabels();

    static void TestLinesEndingWithColon();

    static void TestCommentsAndNotes();

    static void TestExtraSpaces();

    static void TestOutdatedFile();

public:
    static void SetTestFolderPath(const std::filesystem::path &);

    static void TestAll();
};

#endif