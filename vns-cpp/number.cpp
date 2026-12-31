#include <cstdint>
#include <limits>
#include <stdexcept>
#include "number.hpp"
#include "operation.hpp"

// make sure the result still fits in an int, otherwise it will turn into a completely different number
static int to_int(const int64_t result) {
    if (result < std::numeric_limits<int>::min() || result > std::numeric_limits<int>::max()) {
        throw std::runtime_error("The result " + std::to_string(result) + " is out of range");
    }
    return static_cast<int>(result);
}

std::optional<Number> Number::from_string(const std::string &text) {
    try {
        size_t pos;
        const number_t number = text.find('.') != std::string::npos
                                    ? number_t(std::stof(text, &pos))
                                    : number_t(std::stoi(text, &pos));
        // if not all characters were processed, then it is something else that starts with a number
        return pos == text.size() ? std::optional(Number(number)) : std::nullopt;
    } catch (const std::invalid_argument &) {
        return std::nullopt;
    } catch (const std::out_of_range &) {
        throw std::runtime_error("There is a number out of range in '" + text + "'");
    }
}

void Number::add(const Number &o) {
    // If either of the values is a float, perform float addition.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value)) {
        value = (std::holds_alternative<float>(value)
                     ? std::get<float>(value)
                     : static_cast<float>(std::get<int>(
                         value))) +
                (std::holds_alternative<float>(o.value)
                     ? std::get<float>(o.value)
                     : static_cast<float>(std::get<int>(
                         o.value)));
    } else {
        // If both values are ints, perform int addition.
        value = to_int(static_cast<int64_t>(std::get<int>(value)) + std::get<int>(o.value));
    }
}

void Number::subtract(const Number &o) {
    // If either of the values is a float, perform float subtraction.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value)) {
        value = (std::holds_alternative<float>(value)
                     ? std::get<float>(value)
                     : static_cast<float>(std::get<int>(
                         value))) -
                (std::holds_alternative<float>(o.value)
                     ? std::get<float>(o.value)
                     : static_cast<float>(std::get<int>(
                         o.value)));
    } else {
        // If both values are ints, perform int subtraction.
        value = to_int(static_cast<int64_t>(std::get<int>(value)) - std::get<int>(o.value));
    }
}

void Number::multiply(const Number &o) {
    // If either of the values is a float, perform float multiplication.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value)) {
        value = (std::holds_alternative<float>(value)
                     ? std::get<float>(value)
                     : static_cast<float>(std::get<int>(
                         value))) *
                (std::holds_alternative<float>(o.value)
                     ? std::get<float>(o.value)
                     : static_cast<float>(std::get<int>(
                         o.value)));
    } else {
        // If both values are ints, perform int multiplication.
        value = to_int(static_cast<int64_t>(std::get<int>(value)) * std::get<int>(o.value));
    }
}

void Number::divide(const Number &o) {
    // Depending on the platform and the types, this will either crash the program or result in infinity, so never allow it
    if (o.is_zero()) {
        throw std::runtime_error("You cannot divide a number by zero");
    }
    // If either of the values is a float, perform float division.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value)) {
        value = (std::holds_alternative<float>(value)
                     ? std::get<float>(value)
                     : static_cast<float>(std::get<int>(
                         value))) /
                (std::holds_alternative<float>(o.value)
                     ? std::get<float>(o.value)
                     : static_cast<float>(std::get<int>(
                         o.value)));
    } else {
        // Check if the division results in a non-integer value when both are ints
        const int64_t dividend = std::get<int>(value);
        if (const int64_t divisor = std::get<int>(o.value); dividend % divisor == 0) {
            // Division results in an integer value
            value = to_int(dividend / divisor);
        } else {
            // Division results in a non-integer value, perform the division as float
            value = static_cast<float>(dividend) / static_cast<float>(divisor);
        }
    }
}

void Number::mod(const Number &o) {
    // If either of the values is a float, throw error
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value)) {
        throw std::runtime_error("You can only perform modulus operation on two integers");
    }
    // Same as divide, never allow zero
    if (o.is_zero()) {
        throw std::runtime_error("You cannot perform modulus operation by zero");
    }
    // If both values are ints, perform int mod.
    value = to_int(static_cast<int64_t>(std::get<int>(value)) % std::get<int>(o.value));
}

void Number::operate(const std::string &operation_name, const Number &o) {
    if (operation_name == operation::add) {
        add(o);
    } else if (operation_name == operation::subtract) {
        subtract(o);
    } else if (operation_name == operation::multiply) {
        multiply(o);
    } else if (operation_name == operation::divide) {
        divide(o);
    } else if (operation_name == operation::mod) {
        mod(o);
    } else {
        throw std::runtime_error("Invalid operation " + operation_name);
    }
}

bool Number::is_int() const {
    return std::holds_alternative<int>(value);
}

bool Number::is_zero() const {
    return is_int() ? get_int() == 0 : get_float() == 0.0f;
}

int Number::get_int() const {
    return std::get<int>(value);
}

float Number::get_float() const {
    return std::get<float>(value);
}