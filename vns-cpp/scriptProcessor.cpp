#include <cctype>
#include <vector>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include "expressionParser.hpp"
#include "functions.hpp"
#include "scriptProcessor.hpp"
#include "naming.hpp"
#include "operation.hpp"
#include "version.hpp"

std::string ScriptProcessor::get_id() const
{
    return id_;
}

std::string ScriptProcessor::get_language() const
{
    return language_;
}

std::string ScriptProcessor::ensure_not_null(const std::string& text)
{
    return iequals(text, "null") || iequals(text, "none") ? std::string() : text;
}

// remove the comment from the line, but keep the links, such as https://vns.wiki
std::string ScriptProcessor::remove_comment(const std::string& text)
{
    // if there is a link around the given location, it needs to have something on both sides of "://"
    const auto is_link = [&text](const size_t location)
    {
        if (location < 2 || text[location - 1] != ':' || !std::isalnum(static_cast<unsigned char>(text[location - 2])) ||
            location + COMMENT_PREFIX.size() >= text.size() ||
            std::isspace(static_cast<unsigned char>(text[location + COMMENT_PREFIX.size()])))
        {
            return false;
        }
        // it can also be a narrator with a comment right after it, unless it is in the value of a string variable
        const std::string text_before = trim(text.substr(0, location));
        return text_before.find('"') != std::string::npos || !is_narrator(text_before);
    };
    size_t location = text.find(COMMENT_PREFIX);
    while (location != std::string::npos && is_link(location))
    {
        // continue from the end of the link
        location = text.find(COMMENT_PREFIX, text.find_first_of(" \t", location));
    }
    return text.substr(0, location);
}

std::string ScriptProcessor::extract_parameter(const std::string& text)
{
    return ensure_not_null(extract_string(text));
}

std::string_view ScriptProcessor::extract_tag(const size_t& line_index) const
{
    const std::string& text = lines_[line_index];
    // make sure the tag is closed, otherwise there is no end to extract up to
    if (text.find(TAG_ENDS) == std::string::npos)
    {
        terminated("Missing ']' to close the tag", line_index);
    }
    const std::string_view tag = {RANGE(text, text.find(TAG_STARTS) + 1, text.find(TAG_ENDS))};
    // check if the tag is an alternative of another tag
    return tags::alternatives.contains(tag) ? tags::alternatives.at(tag) : tag;
}

std::string ScriptProcessor::extract_string(const std::string& text)
{
    return trim(text.substr(text.find(TAG_ENDS) + 1));
}

// if the line is a narrator, which is what every dialogue starts with
bool ScriptProcessor::is_narrator(const std::string& text)
{
    // tags, notes and contents can also end with a colon
    return text.ends_with(':') && !text.starts_with(TAG_STARTS) && !text.starts_with(NOTE_PREFIX) &&
        !text.starts_with('-');
}

// get the id of the dialogue that the given label stands for, and make sure it exists
std::string ScriptProcessor::find_target(const std::string& label, const size_t& line_index) const
{
    if (label.empty())
    {
        terminated("Missing the label to go to", line_index);
    }
    // null and none mean there is nowhere to go
    if (ensure_not_null(label).empty())
    {
        return {};
    }
    if (!targets_.contains(label))
    {
        terminated("There is no dialogue with label '" + label + "'", line_index);
    }
    return targets_.at(label);
}

// make sure the variable can also be used in an expression after it has been set
void ScriptProcessor::ensure_variable_name(const std::string& name, const size_t& line_index) const
{
    if (name.empty())
    {
        terminated("Missing variable name", line_index);
    }
    // reject global variables (VEP 6)
    if (name.starts_with('@'))
    {
        terminated(global_variable_error, line_index);
    }
    if (!ExpressionParser::is_variable_name(name))
    {
        terminated("'" + name + "' cannot be the name of a variable, use letters, numbers and underscores instead",
                   line_index);
    }
}

[[noreturn]] void ScriptProcessor::terminated(const std::string& reason) const
{
    std::stringstream errMsg;
    if (path_.empty())
    {
        errMsg << "Failed";
    }
    else
    {
        errMsg << "File " << '"' << path_ << '"' << ", failed";
    }
    errMsg << " to compile due to: " << reason;
    throw std::runtime_error(errMsg.str());
}

[[noreturn]] void ScriptProcessor::terminated(const std::string& reason, const size_t& line_index) const
{
    std::stringstream errMsg;
    if (path_.empty())
    {
        errMsg << "Line";
    }
    else
    {
        errMsg << "File " << '"' << path_ << '"' << ", line";
    }
    errMsg << ' ' << line_numbers_[line_index] << "\n  >>|" << lines_[line_index] << "|\nFail to compile due to: "
        << reason;
    throw std::runtime_error(errMsg.str());
}

[[noreturn]] void
ScriptProcessor::terminated(const std::string& reason, const size_t& line_index, const std::string_view& tag) const
{
    std::stringstream errMsg;
    if (path_.empty())
    {
        errMsg << "Line";
    }
    else
    {
        errMsg << "File " << '"' << path_ << '"' << ", line";
    }
    errMsg << ' ' << line_numbers_[line_index] << "\n  >>|" << lines_[line_index] << "|\nFail to compile due to "
        << reason << ':' << ' ' << tag;
    throw std::runtime_error(errMsg.str());
}

DialoguesManager ScriptProcessor::get_output() const
{
    return output_;
}

void ScriptProcessor::process(const std::string& raw_data)
{
    process(split(raw_data, '\n'));
}

void ScriptProcessor::process(const std::vector<std::string>& lines)
{
    lines_ = lines;
    continue_process();
}

void ScriptProcessor::process(const std::filesystem::path& path)
{
    path_ = path;

    //make sure the file exists
    if (!exists(path_))
    {
        terminated("File does not exist!");
    }

    // make sure the file is a script
    if (path_.extension() != SCRIPTS_FILE_EXTENSION)
    {
        terminated("Only " + SCRIPTS_FILE_EXTENSION + " files can be compiled!");
    }

    // read file
    try
    {
        load_file_as_lines(path_, lines_);
    }
    catch ([[maybe_unused]] const std::exception& e)
    {
        terminated("File is occupied!");
    }
    continue_process();
}

void ScriptProcessor::continue_process()
{
    // make sure the file is not empty
    if (lines_.empty())
    {
        terminated("Cannot convert an empty script file!");
    }

    std::string last_label;
    size_t last_label_index = 0;

    size_t current_index = 0;

    // the byte order mark is not a part of the script
    if (lines_.front().starts_with(BYTE_ORDER_MARK))
    {
        lines_.front().erase(0, BYTE_ORDER_MARK.size());
    }

    // lines clean up, only keep the ones that still have something after removing the comment
    std::vector<std::string> cleaned_lines;
    line_numbers_.clear();
    for (size_t i = 0; i < lines_.size(); ++i)
    {
        if (std::string line = trim(remove_comment(lines_[i])); !line.empty())
        {
            cleaned_lines.push_back(std::move(line));
            line_numbers_.push_back(i + 1);
        }
    }
    lines_ = std::move(cleaned_lines);

    // pre-process all the lines
    for (size_t i = 0; i < lines_.size(); ++i)
    {
        // get the current line as a pointer
        if (const std::string& current_line = lines_[i]; current_line.starts_with(TAG_STARTS))
        {
            if (const std::string_view tag = extract_tag(i); tag == tags::label)
            {
                if (!last_label.empty())
                {
                    terminated("This label is overwriting the previous one", i);
                }

                last_label = extract_parameter(current_line);
                last_label_index = i;
                if (RESERVED_WORDS.contains(last_label))
                {
                    terminated("You cannot use reserved word '" + last_label + "' as a label", i);
                }
            }
            else if (tag == tags::vns)
            {
                // match only points to the characters in version_info, so version_info has to outlive it
                const std::string version_info = extract_parameter(current_line);
                std::smatch match;
                // make sure a match exists, if not, then the given value is invalid
                if (!std::regex_match(version_info, match, vns_version_pattern))
                    terminated("Invalid tag value", i, tag);
                // check if the given script version is compatible with the compiler
                bool is_script_compatible;
                try
                {
                    is_script_compatible = is_version_compatible(match[1].str(), std::stoul(match[2].str()),
                                                                 std::stoul(match[3].str()));
                }
                // if there is an error, likely due to invalid comparator, then throw it with line index
                catch (const std::runtime_error& e)
                {
                    terminated(e.what(), i, tag);
                }
                // the version is too large to be a number
                catch (const std::out_of_range&)
                {
                    terminated("Invalid tag value", i, tag);
                }
                // throw error if it is not compatible
                if (!is_script_compatible)
                {
                    terminated("Version incompatible", i);
                }
            }
            else if (tag == tags::id)
            {
                id_ = extract_parameter(current_line);
                if (id_.empty())
                    terminated("Chapter id cannot be None!", i);
            }
            else if (tag == tags::language)
            {
                language_ = extract_string(current_line);
            }
        }
        else if (is_narrator(current_line))
        {
            dialog_associate_key_[i] = current_index == 0
                                           ? "head"
                                           : last_label.empty()
                                           ? (current_index < 10
                                                  ? "~0" + std::to_string(current_index)
                                                  : "~" + std::to_string(current_index))
                                           : last_label;
            // every dialogue needs to have its own id, otherwise they will overwrite each other
            if (const std::string& id = dialog_associate_key_[i]; !targets_.emplace(id, id).second)
            {
                terminated("'" + id + "' is already used by another dialogue", last_label.empty() ? i : last_label_index);
            }
            // the first dialogue is always head, so its label (if there is one) is just another name for head
            if (current_index == 0 && !last_label.empty())
            {
                targets_.emplace(last_label, dialog_associate_key_[i]);
            }
            last_label.clear();
            ++current_index;
        }
    }

    // making sure essential instances are initialized correctly
    if (id_.empty())
    {
        terminated("You have to set a id!");
    }
    if (language_.empty())
    {
        terminated("You have to set the language!");
    }

    convert(0);
    // a story has to start from somewhere, and the result will not be valid without head
    if (output_.empty())
    {
        terminated("There has to be at least one dialogue!");
    }
    lines_.clear();
}

void ScriptProcessor::convert(const size_t starting_index)
{
    size_t line_index = starting_index;

    while (line_index < lines_.size())
    {
        // obtain the current line as a pointer
        if (const std::string& current_line = lines_[line_index]; current_line.starts_with(NOTE_PREFIX))
        {
            // Accumulate notes, and ignore the empty ones
            if (const std::string note = trim(current_line.substr(NOTE_PREFIX.length())); !note.empty())
            {
                current_data_.notes.push_back(note);
            }
        }
        else if (current_line.starts_with(TAG_STARTS))
        {
            if (const std::string_view tag = extract_tag(line_index); tag == tags::background_image)
            {
                current_data_.background_image = extract_parameter(current_line);
            }
            else if (tag == tags::background_music)
            {
                current_data_.background_music = extract_parameter(current_line);
            }
            else if (tag == tags::show)
            {
                for (const std::string& name : split(extract_string(current_line)))
                {
                    current_data_.character_images.push_back(name);
                }
            }
            else if (tag == tags::hide)
            {
                for (const std::string& name : split(extract_string(current_line)))
                {
                    if (name == "*")
                    {
                        current_data_.character_images.clear();
                        break;
                    }
                    std::erase_if(current_data_.character_images, [&](const std::string& n)
                    {
                        return Naming(n).equal(name);
                    });
                }
            }
            else if (tag == tags::display)
            {
                current_data_.character_images.clear();
                for (const std::string& name : split(extract_string(current_line)))
                {
                    current_data_.character_images.push_back(name);
                }
            }
            else if (tag == tags::end)
            {
                if (!previous_.empty())
                {
                    // the choices have to be kept, because they are the only way to get to the branches
                    if (Dialogue& previous_dialogue = output_.get_dialogue(previous_); !previous_dialogue.next.
                        has_multi_targets())
                    {
                        previous_dialogue.remove_next();
                    }
                    previous_.clear();
                }
            }
            else if (tag == tags::scene)
            {
                if (previous_.empty())
                {
                    terminated("Cannot use scene tag when there is not previous dialogue.", line_index);
                }
                // choices have to stay as options, because going to a new scene only works with a single target
                if (Dialogue& previous_dialogue = output_.get_dialogue(previous_); !previous_dialogue.next.
                    has_multi_targets())
                {
                    previous_dialogue.set_next("scene", previous_dialogue.next.get_target());
                }
                current_data_.background_image = extract_parameter(current_line);
                blocked_ = true;
            }
            else if (tag == tags::block)
            {
                blocked_ = true;
            }
            else if (tag == tags::option)
            {
                // cannot have options when the previous dialogue does not exist
                if (previous_.empty() || current_data_.contents.empty())
                {
                    terminated("Cannot use option tag when there is not previous dialogue.", line_index);
                }
                // get value string
                const std::string src_to_target = extract_string(current_line);
                const size_t arrow_location = src_to_target.find("->");
                if (arrow_location == std::string::npos)
                {
                    terminated("Invalid option syntax: '->' cannot be found!", line_index);
                }
                // get current targets
                multi_targets_t current_targets;
                if (output_.get_dialogue(previous_).next.has_type("options"))
                {
                    current_targets = output_.get_dialogue(previous_).next.get_targets();
                }
                // push text and id map
                const std::string option_points_to = find_target(
                    trim(src_to_target.substr(arrow_location + 2)), line_index);
                current_targets.push_back({
                    {"text", trim(src_to_target.substr(0, arrow_location))},
                    {"id", option_points_to}
                });
                branches_[option_points_to] = previous_;
                // update next
                output_.get_dialogue(previous_).set_next("options", current_targets);
            }
            else if (tag == tags::jump || tag == tags::jump_)
            {
                // cannot jump when the previous dialogue does not exist
                if (previous_.empty())
                {
                    terminated("Cannot use jump tag when there is not previous dialogue.", line_index);
                }
                // cannot jump when the previous dialogue has multiple targets
                if (output_.get_dialogue(previous_).next.has_multi_targets())
                {
                    terminated("Cannot use jump tag when previous dialogue already has multiple targets.", line_index);
                }
                // update previous dialogue's next
                const std::string jump_target = find_target(extract_string(current_line), line_index);
                output_.get_dialogue(previous_).set_next(
                    output_.get_dialogue(previous_).next.get_type(), jump_target);
                // if the tag is jump not jump_, then we need to overwrite jump_target's previous
                if (tag == tags::jump)
                {
                    // if jump_target already exist, then update jump_target's previous
                    if (output_.contains_dialogue(jump_target))
                    {
                        output_.get_dialogue(jump_target).previous = previous_;
                    }
                    // write branch info into the lookup table for future reference
                    else
                    {
                        branches_[jump_target] = previous_;
                    }
                }
                // remove prev
                previous_.clear();
            }
            else if (tag == tags::sound_effect)
            {
                current_data_.sound_effects.clear();
                for (const std::string& name : split(extract_string(current_line)))
                {
                    current_data_.sound_effects.push_back(name);
                }
            }
            else if (tag == tags::section)
            {
                // go by whether there is a dialogue before it, instead of whether it is the first one in the file,
                // otherwise the advice will be wrong once the actual first one has been removed (VEP 5)
                terminated(output_.empty()
                               ? "The [section] tag is removed in VNS 3.0. Remove it, as dialogues start with \"head\" automatically"
                               : "The [section] tag is removed in VNS 3.0. Use [label] instead, with an [end] before it so the previous dialogue will not continue into it",
                           line_index);
            }
            else if (!preprocessed_tags.contains(tag))
            {
                terminated("invalid tag", line_index, tag);
            }
        }
        else if (is_narrator(current_line))
        {
            const std::string narrator = ensure_not_null(current_line.substr(0, current_line.size() - 1));
            current_data_.narrator = narrator;

            // Get the name of the narrator's possible image
            std::unordered_set<std::string> narrator_possible_images;
            if (std::string narrator_lower_case = to_lower(current_data_.narrator); Naming::get_database().contains(
                narrator_lower_case))
            {
                narrator_possible_images = Naming::get_database()[narrator_lower_case];
            }
            for (std::string& character_image : current_data_.character_images)
            {
                Naming name_data(character_image);
                if (narrator_possible_images.contains(name_data.get_name()))
                {
                    name_data.erase_tag("silent");
                }
                else
                {
                    name_data.insert_tag("silent");
                }
                character_image = name_data.to_string();
            }

            current_data_.contents.clear();

            for (size_t sub_index = line_index + 1; sub_index < lines_.size(); ++sub_index)
            {
                if (!lines_[sub_index].starts_with('-'))
                {
                    break;
                }
                current_data_.contents.push_back(trim(lines_[sub_index].substr(1)));
            }

            // update previous_ if it is supposed to be part of the branching operation
            if (branches_.contains(dialog_associate_key_[line_index]))
            {
                // the dialogue above should still continue into this one, unless it has ended, jumped, or has choices
                if (!previous_.empty())
                {
                    if (Dialogue& dialogue_above = output_.get_dialogue(previous_); !dialogue_above.next.
                        has_multi_targets())
                    {
                        dialogue_above.set_next(dialogue_above.next.get_type(), dialog_associate_key_[line_index]);
                    }
                }
                previous_ = branches_.at(dialog_associate_key_[line_index]);
            }

            // update current_data_ accordingly
            if (previous_.empty())
            {
                current_data_.previous.clear();
                blocked_ = false;
            }
            else
            {
                if (blocked_)
                {
                    current_data_.previous.clear();
                    blocked_ = false;
                }
                else
                {
                    current_data_.previous = previous_;
                }

                if (output_.contains_dialogue(previous_))
                {
                    if (output_.get_dialogue(previous_).has_next())
                    {
                        if (!output_.get_dialogue(previous_).next.has_type("options"))
                        {
                            output_.get_dialogue(previous_).set_next(
                                output_.get_dialogue(previous_).next.get_type(),
                                dialog_associate_key_[line_index]);
                        }
                    }
                    else
                    {
                        output_.get_dialogue(previous_).set_next(
                            output_.get_dialogue(previous_).next.get_type(),
                            dialog_associate_key_[line_index]);
                    }
                }
                else
                {
                    terminated("KeyError: " + previous_, line_index);
                }
            }

            previous_ = dialog_associate_key_[line_index];
            line_index += current_data_.contents.size();
            output_.set_dialogue(previous_, current_data_.to_map());
            current_data_.notes.clear();
            current_data_.events.clear();
            current_data_.sound_effects.clear();
        }
        else if (const size_t eql_location = current_line.find('='); eql_location != std::string::npos)
        {
            // make sure there is something before the equal sign, because the character in front of it will be checked
            if (eql_location == 0)
            {
                terminated("Missing variable name before '='", line_index);
            }
            // get the operation, set (a=1), add (a+=1), and so on, which is why eql_location matters
            const std::string_view variable_action = operation::has(current_line[eql_location - 1])
                                                         ? operation::get(current_line[eql_location - 1])
                                                         : operation::set;
            // get the name of the variable
            const std::string variable_name = trim(
                current_line.substr(0, variable_action != operation::set ? eql_location - 1 : eql_location));
            ensure_variable_name(variable_name, line_index);
            // get the value of the variable
            const std::string variable_value = trim(current_line.substr(eql_location + 1));
            // make sure variable_value is not empty
            if (variable_value.empty())
            {
                terminated(variable_name + " has empty value!", line_index);
            }
            // create a variant for holding
            event_data_t event_value;
            // if the variable value is true (boolean)
            if (variable_value == "true")
            {
                if (variable_action != operation::set)
                {
                    terminated("You can only set a boolean variable!", line_index);
                }
                event_value = true;
            }
            // if variable value is false (boolean)
            else if (variable_value == "false")
            {
                if (variable_action != operation::set)
                {
                    terminated("You can only set a boolean variable!", line_index);
                }
                event_value = false;
            }
            // if variable value is string
            else if (variable_value.starts_with('"'))
            {
                // the quotation mark at the beginning cannot be the one that closes the string
                if (variable_value.size() < 2 || !variable_value.ends_with('"'))
                {
                    terminated("Possible missing close quotation mark for string", line_index);
                }
                if (variable_action != operation::set)
                {
                    terminated("You can only set a string variable!", line_index);
                }
                event_value = variable_value;
            }
            else
            {
                // reject global variables in expressions as well (VEP 6), strings are already handled above
                if (variable_value.find('@') != std::string::npos)
                {
                    terminated(global_variable_error, line_index);
                }
                try
                {
                    // if variable value is a number
                    if (const std::optional<Number> number = Number::from_string(variable_value); number.has_value())
                    {
                        event_value = number->is_int()
                                          ? event_data_t(number->get_int())
                                          : event_data_t(number->get_float());
                    }
                    // if not, then it has to be a math expression, or the name of another variable
                    else
                    {
                        ExpressionParser::validate(variable_value);
                        event_value = variable_value;
                    }
                }
                catch (const std::runtime_error& e)
                {
                    terminated(e.what(), line_index);
                }
            }
            current_data_.events.emplace_back(variable_action, variable_name, event_value);
        }
        else if (current_line.ends_with("++"))
        {
            const std::string variable_name = trim(current_line.substr(0, current_line.size() - 2));
            ensure_variable_name(variable_name, line_index);
            current_data_.events.emplace_back(operation::add, variable_name, 1);
        }
        else if (current_line.ends_with("--"))
        {
            const std::string variable_name = trim(current_line.substr(0, current_line.size() - 2));
            ensure_variable_name(variable_name, line_index);
            current_data_.events.emplace_back(operation::subtract, variable_name, 1);
        }
        else
        {
            terminated("Invalid code or content!", line_index);
        }
        // Move to the next line
        ++line_index;
    }
}