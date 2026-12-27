#ifndef EXPRESSION_PARSER_HPP
#define EXPRESSION_PARSER_HPP

#include <string>
#include <functional>
#include "event.hpp"
#include "number.hpp"

class ExpressionParser
{
public:
    ExpressionParser(
            const std::string &expression, const std::function<bool(std::string)> &contains_variable,
            const std::function<event_data_t(std::string)> &get_variable) : index(0),
                                                                            buffer(expression),
                                                                            contains_variable_(contains_variable),
                                                                            get_variable_(get_variable)
    {
    }

    // Parse and evaluate the expression
    Number parse();

    // Make sure the expression can be parsed, without knowing the values of the variables
    static void validate(const std::string &);

    // If the text can be used as the name of a variable
    [[nodiscard]] static bool is_variable_name(const std::string &);

private:
    // how many levels of parentheses and minus signs an expression can have
    static constexpr size_t MAX_DEPTH = 50;

    size_t index;
    size_t depth = 0;
    // if false, then only check the syntax without calculating anything
    bool evaluating_ = true;
    const std::string buffer;
    // these have to be copies instead of references, because the given functions may be gone before parse is called
    const std::function<bool(std::string)> contains_variable_;
    const std::function<event_data_t(std::string)> get_variable_;

    // Skip the whitespaces, and get the next character without consuming it, which is 0 if there is nothing left
    char peek();

    // Report whatever is at the current index
    [[noreturn]] void unexpected() const;

    // Apply the operation to the number
    void calculate(Number &, char, const Number &) const;

    // Parse an expression
    Number parseExpression();

    // Parse a term
    Number parseTerm();

    // Parse a factor
    Number parseFactor();

    // Parse a number
    Number parseNumber();
};

#endif
