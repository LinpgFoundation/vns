#include <algorithm>
#include <cctype>
#include <optional>
#include <stdexcept>
#include "expressionParser.hpp"
#include "operation.hpp"

// letters from other languages take more than one byte, and none of these bytes is in the ASCII range
static bool is_name_character(const char c)
{
    const auto byte = static_cast<unsigned char>(c);
    return byte >= 0x80 || std::isalnum(byte) || c == '_' || c == '.';
}

// Make sure the expression can be parsed, without knowing the values of the variables
void ExpressionParser::validate(const std::string& expression)
{
    ExpressionParser parser(expression, nullptr, nullptr);
    parser.evaluating_ = false;
    parser.parse();
}

// If the text can be used as the name of a variable
bool ExpressionParser::is_variable_name(const std::string& text)
{
    const std::string_view name = std::string_view(text).substr(text.starts_with('&') ? 1 : 0);
    // it needs to have something other than digits and dots, otherwise it is a number
    return std::ranges::all_of(name, is_name_character) && name.find_first_not_of("0123456789.") != std::string::npos;
}

// Parse and evaluate the expression
Number ExpressionParser::parse()
{
    index = 0;
    depth = 0;
    const Number result = parseExpression();
    // everything has to be used, otherwise the rest of the expression will be ignored without telling anyone
    if (index < buffer.size())
    {
        unexpected();
    }
    return result;
}

// Skip the whitespaces, and get the next character without consuming it, which is 0 if there is nothing left
char ExpressionParser::peek()
{
    while (index < buffer.size() && std::isspace(static_cast<unsigned char>(buffer[index])))
    {
        ++index;
    }
    return index < buffer.size() ? buffer[index] : '\0';
}

// Report whatever is at the current index
void ExpressionParser::unexpected() const
{
    throw std::runtime_error(index < buffer.size()
                                 ? "Unexpected '" + buffer.substr(index) + "' in the expression"
                                 : "The expression is not complete");
}

// Apply the operation to the number
void ExpressionParser::calculate(Number& number, const char symbol, const Number& other) const
{
    if (evaluating_)
    {
        number.operate(std::string(operation::get(symbol)), other);
    }
}

// Parse an expression
Number ExpressionParser::parseExpression()
{
    Number result = parseTerm();
    for (char symbol = peek(); symbol == '+' || symbol == '-'; symbol = peek())
    {
        ++index;
        calculate(result, symbol, parseTerm());
    }
    return result;
}

// Parse a term
Number ExpressionParser::parseTerm()
{
    Number result = parseFactor();
    for (char symbol = peek(); symbol == '*' || symbol == '/' || symbol == '%'; symbol = peek())
    {
        ++index;
        calculate(result, symbol, parseFactor());
    }
    return result;
}

// Parse a factor
Number ExpressionParser::parseFactor()
{
    // every level takes some space on the stack, and running out of it will crash the program
    if (++depth > MAX_DEPTH)
    {
        throw std::runtime_error("The expression has too many levels of parentheses or minus signs");
    }
    Number result(0);
    if (const char symbol = peek(); symbol == '(')
    {
        ++index; // Consume '('
        result = parseExpression();
        if (peek() != ')')
        {
            throw std::runtime_error("Expected ')'.");
        }
        ++index; // Consume ')'
    }
    // a minus sign in front of a factor makes it negative
    else if (symbol == '-')
    {
        ++index; // Consume '-'
        calculate(result, symbol, parseFactor());
    }
    else
    {
        result = parseNumber();
    }
    --depth;
    return result;
}

// Parse a number
Number ExpressionParser::parseNumber()
{
    // check the tag for persistent variable
    const bool is_persistent = peek() == '&';
    const size_t start = index;
    if (is_persistent)
    {
        ++index;
    }
    while (index < buffer.size() && is_name_character(buffer[index]))
    {
        ++index;
    }
    const std::string data_s = buffer.substr(start, index - start);
    if (data_s.size() == (is_persistent ? 1 : 0))
    {
        index = start;
        unexpected();
    }
    // if the number extracted is the name of a variable
    if (evaluating_ && contains_variable_(data_s))
    {
        const event_data_t value = get_variable_(data_s);
        if (std::holds_alternative<int>(value))
        {
            return Number(std::get<int>(value));
        }
        if (std::holds_alternative<float>(value))
        {
            return Number(std::get<float>(value));
        }
        throw std::runtime_error("Cannot add " + data_s + " because it is not a number");
    }
    if (const std::optional<Number> number = Number::from_string(data_s); number.has_value())
    {
        return *number;
    }
    if (!is_variable_name(data_s))
    {
        throw std::runtime_error("'" + data_s + "' is not a number");
    }
    // the variable may be set by another script or the game, so it can only be checked when the story is being played
    if (evaluating_)
    {
        throw std::runtime_error("Variable '" + data_s + "' has not been set");
    }
    return Number(1);
}
