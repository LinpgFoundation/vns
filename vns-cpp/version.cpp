#include <stdexcept>
#include "version.hpp"

// if a script that asks for the given version is compatible with the compiler (VEP 2)
bool is_version_compatible(const std::string_view comparator, const size_t version_spec, const size_t revision_spec,
                           const size_t version, const size_t revision) {
    // only this exact version
    if (comparator.empty()) {
        return version == version_spec
        and revision == revision_spec;
    }
    // this revision or a later one, within the same main version
    if (comparator == ">=") {
        return version == version_spec
        and revision >= revision_spec;
    }
    // this revision or an earlier one, within the same main version
    if (comparator == "<=") {
        return version == version_spec
        and revision <= revision_spec;
    }
    // the exclamation mark forces compatibility between main versions
    if (comparator == "!>=") {
        return version > version_spec
        or(version == version_spec and revision >= revision_spec);
    }
    if (comparator == "!<=") {
        return version < version_spec
        or(version == version_spec and revision <= revision_spec);
    }
    throw std::runtime_error("Invalid comparator");
}