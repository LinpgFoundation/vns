#include "vns.hpp"
#include <unordered_map>
#include <unordered_set>
#include "tests.hpp"
#include "compiler.hpp"
#include "naming.hpp"

constexpr auto USAGE = "Usage: vns -i <path> [options]\n\n"
        "  -i <path>    the script to compile, or a folder with scripts\n"
        "  -o <folder>  where to save the result, which is next to the script by default\n"
        "  -s           print the result instead of saving it, only works with a single script\n"
        "  -n <json>    the images that belong to each narrator, such as {\"alex\": [\"alex.png\"]}\n"
        "  -t <folder>  run the tests with the given examples folder\n"
        "  -h, --help   show this message\n";

int main(const int argc, char *argv[])
{
    const std::unordered_set<std::string> arguments_with_input = {"-i", "-o", "-n", "-t"};
    const std::unordered_set<std::string> arguments_without_input = {"-h", "--help", "-s"};
    std::unordered_map<std::string, std::string> arguments_map;
    for (size_t i = 1; i < argc; ++i)
    {
        if (arguments_with_input.contains(argv[i]))
        {
            if (i + 1 >= argc)
            {
                std::cerr << "Error: " << argv[i] << " requires an argument\n";
                return 1;
            }
            arguments_map[argv[i]] = argv[i + 1];
            ++i;
        } else if (arguments_without_input.contains(argv[i]))
        {
            arguments_map[argv[i]].clear();
        } else
        {
            std::cerr << "Error: Unknown option " << argv[i] << ", use -h to show all the options\n";
            return 1;
        }
    }
    // show how to use the program
    if (arguments_map.contains("-h") || arguments_map.contains("--help"))
    {
        std::cout << USAGE;
        return 0;
    }
    // there is nothing to do
    if (!arguments_map.contains("-i") && !arguments_map.contains("-t"))
    {
        std::cerr << USAGE;
        return 1;
    }
    try
    {
        // update naming database
        if (arguments_map.contains("-n"))
            Naming::update_database(arguments_map.at("-n"));
        // run tests
        if (arguments_map.contains("-t"))
        {
            Tests::SetTestFolderPath(arguments_map.at("-t"));
            Tests::TestAll();
        }
        // compile a file
        if (arguments_map.contains("-i"))
        {
            // this has to be a path, because a string will be treated as the content of a script
            const std::filesystem::path input_path = arguments_map.at("-i");
            // print json string
            if (arguments_map.contains("-s"))
            {
                std::cout << Compiler::load_as_string(input_path) << "\n";
            }
            // save as JSON to the given folder
            else if (arguments_map.contains("-o"))
            {
                Compiler::compile(input_path, arguments_map.at("-o"));
            }
            // save as JSON next to the script
            else
            {
                Compiler::compile(input_path);
            }
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
