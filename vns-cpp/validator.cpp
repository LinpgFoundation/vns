#include "validator.hpp"
#include "functions.hpp"
#include "schema.hpp"
#include "version.hpp"

// explain why the given json object is not valid if it is from an older main version, because the structure has changed
static std::string explain_outdated(const nlohmann::json &jsonObj)
{
    const nlohmann::json::json_pointer version_path("/compiler/version");
    if (!jsonObj.contains(version_path) || !jsonObj.at(version_path).is_number_integer())
    {
        return {};
    }
    const int64_t version = jsonObj.at(version_path).get<int64_t>();
    return version < static_cast<int64_t>(VERSION)
               ? " (it was compiled by VNS " + std::to_string(version) + ", please compile the script again with VNS " +
               std::to_string(VERSION) + ")"
               : std::string();
}

// Lazy initialization of validator to avoid static initialization order fiasco
const nlohmann::json_schema::json_validator& Validator::get_validator()
{
    static const nlohmann::json_schema::json_validator validator(VNS_SCHEMA_JSON);
    return validator;
}

// validate whether given json object is valid vsn format dialogues
bool Validator::validate(const nlohmann::json &jsonObj)
{
    try
    {
        get_validator().validate(jsonObj); // validate the document - uses the default throwing error-handler
        return true;
    } catch ([[maybe_unused]] const std::exception &e) {
        return false;
    }
}

// validate whether given json file has valid vsn format dialogues
bool Validator::validate(const std::filesystem::path &jsonPath)
{
    return validate(load_json(jsonPath));
}

// ensure given json object is valid vsn format dialogues, throw error if not
void Validator::ensure(const nlohmann::json &jsonObj)
{
    if (!validate(jsonObj))
    {
        throw std::runtime_error("Given json object is not valid vsn format dialogues!" + explain_outdated(jsonObj));
    }
}

// ensure given json file has valid vsn format dialogues, throw error if not
void Validator::ensure(const std::filesystem::path &jsonPath)
{
    if (const nlohmann::json jsonObj = load_json(jsonPath); !validate(jsonObj))
    {
        throw std::runtime_error(
            "Given json file does not have valid format: " + jsonPath.string() + explain_outdated(jsonObj));
    }
}