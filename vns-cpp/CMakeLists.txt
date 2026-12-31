# CMakeList.txt : CMake project for vns, include source and define
# project specific logic here.
#
cmake_minimum_required(VERSION 3.28)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif ()

project(vns)

# Add the json library
add_subdirectory(extern/json)

# Add the json-schema-validator library
add_subdirectory(extern/json-schema-validator)

# Scripts can be compiled with multiple threads, which need a separate library on older versions of Linux
find_package(Threads REQUIRED)

# Add source to this project's executable.
add_executable(vns ${SOURCES} vns.cpp vns.hpp scriptProcessor.cpp naming.cpp naming.hpp dialogue.hpp dialogue.cpp
        dialogueNext.hpp dialogueNext.cpp scriptProcessor.hpp functions.hpp functions.cpp compiler.hpp compiler.cpp
        version.hpp dialoguesManager.hpp dialoguesManager.cpp event.cpp event.hpp
        expressionParser.cpp expressionParser.hpp number.cpp number.hpp operation.hpp validator.hpp validator.cpp
        tests.hpp tests.cpp
        schema.hpp tags.hpp version.cpp)

target_link_libraries(vns PRIVATE nlohmann_json::nlohmann_json nlohmann_json_schema_validator Threads::Threads)

set_property(TARGET vns PROPERTY CXX_STANDARD 20)

add_library(vns_lib STATIC ${SOURCES} scriptProcessor.cpp naming.cpp naming.hpp dialogue.hpp dialogue.cpp
        dialogueNext.hpp dialogueNext.cpp scriptProcessor.hpp functions.hpp functions.cpp
        compiler.hpp compiler.cpp version.hpp version.cpp dialoguesManager.hpp dialoguesManager.cpp
        event.cpp event.hpp expressionParser.cpp expressionParser.hpp number.cpp number.hpp operation.hpp
        validator.hpp validator.cpp schema.hpp tags.hpp)

target_link_libraries(vns_lib PRIVATE nlohmann_json::nlohmann_json nlohmann_json_schema_validator Threads::Threads)

set_property(TARGET vns_lib PROPERTY CXX_STANDARD 20)

# Add the tests, but not when this project is included by another one, such as vns-python
if (PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_test(NAME vns COMMAND vns -t ${CMAKE_CURRENT_SOURCE_DIR}/../examples)
    # Test the command line itself, and use a copy of the example, so the result will not be saved to the examples folder
    configure_file(../examples/chapter_example.vns cli_tests/chapter_example.vns COPYONLY)
    set(CLI_TESTS_DIR ${CMAKE_CURRENT_BINARY_DIR}/cli_tests)
    add_test(NAME vns_compile COMMAND vns -i chapter_example.vns WORKING_DIRECTORY ${CLI_TESTS_DIR})
    add_test(NAME vns_print COMMAND vns -i chapter_example.vns -s WORKING_DIRECTORY ${CLI_TESTS_DIR})
    set_tests_properties(vns_print PROPERTIES PASS_REGULAR_EXPRESSION "\"id\":\"chapter1_dialogs_English\"")
    add_test(NAME vns_help COMMAND vns -h)
    set_tests_properties(vns_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: vns")
    add_test(NAME vns_error COMMAND vns -i does_not_exist.vns WORKING_DIRECTORY ${CLI_TESTS_DIR})
    set_tests_properties(vns_error PROPERTIES PASS_REGULAR_EXPRESSION "Error: File .*does_not_exist.vns")
    # None of these should do nothing without telling the user
    add_test(NAME vns_error_path COMMAND vns -i does_not_exist WORKING_DIRECTORY ${CLI_TESTS_DIR})
    set_tests_properties(vns_error_path PROPERTIES PASS_REGULAR_EXPRESSION "Error: File .*File does not exist!")
    add_test(NAME vns_error_extension COMMAND vns -i ${CMAKE_CURRENT_SOURCE_DIR}/../examples/dummy.txt)
    set_tests_properties(vns_error_extension PROPERTIES PASS_REGULAR_EXPRESSION "Error: File .*Only .vns files can be compiled!")
    add_test(NAME vns_error_option COMMAND vns --unknown)
    set_tests_properties(vns_error_option PROPERTIES PASS_REGULAR_EXPRESSION "Error: Unknown option --unknown")
    add_test(NAME vns_error_nothing COMMAND vns)
    set_tests_properties(vns_error_nothing PROPERTIES PASS_REGULAR_EXPRESSION "Usage: vns")
    # The ones above only check the message, so make sure the exit code is not 0 as well
    add_test(NAME vns_exit_code_path COMMAND vns -i does_not_exist)
    add_test(NAME vns_exit_code_option COMMAND vns --unknown)
    add_test(NAME vns_exit_code_nothing COMMAND vns)
    set_tests_properties(vns_exit_code_path vns_exit_code_option vns_exit_code_nothing PROPERTIES WILL_FAIL TRUE)
endif ()

# TODO: Add install targets if needed.