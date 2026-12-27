#ifndef VERSION_HPP
#define VERSION_HPP

#include <string>

// vns main version
constexpr size_t VERSION = 3;
// vns revision
constexpr size_t REVISION = 0;
// vns patch
constexpr size_t PATCH = 0;

// if a script that asks for the given version is compatible with the compiler, which is the current one by default
bool is_version_compatible(std::string_view, size_t, size_t, size_t = VERSION, size_t = REVISION);

#endif
