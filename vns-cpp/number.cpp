#include <stdexcept>
#include "number.hpp"
#include "operation.hpp"

void Number::add(const Number &o)
{
    // If either of the values is a float, perform float addition.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value))
    {
        value = (std::holds_alternative<float>(value) ? std::get<float>(value) : static_cast<float>(std::get<int>(
                value))) +
                (std::holds_alternative<float>(o.value) ? std::get<float>(o.value) : static_cast<float>(std::get<int>(
                        o.value)));
    } else
    {
        // If both values are ints, perform int addition.
        value = std::get<int>(value) + std::get<int>(o.value);
    }
}

void Number::subtract(const Number &o)
{
    // If either of the values is a float, perform float subtraction.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value))
    {
        value = (std::holds_alternative<float>(value) ? std::get<float>(value) : static_cast<float>(std::get<int>(
                value))) -
                (std::holds_alternative<float>(o.value) ? std::get<float>(o.value) : static_cast<float>(std::get<int>(
                        o.value)));
    } else
    {
        // If both values are ints, perform int subtraction.
        value = std::get<int>(value) - std::get<int>(o.value);
    }
}

void Number::multiply(const Number &o)
{
    // If either of the values is a float, perform float multiplication.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value))
    {
        value = (std::holds_alternative<float>(value) ? std::get<float>(value) : static_cast<float>(std::get<int>(
                value))) *
                (std::holds_alternative<float>(o.value) ? std::get<float>(o.value) : static_cast<float>(std::get<int>(
                        o.value)));
    } else
    {
        // If both values are ints, perform int multiplication.
        value = std::get<int>(value) * std::get<int>(o.value);
    }
}

void Number::divide(const Number &o)
{
    // Depending on the platform and the types, this will either crash the program or result in infinity, so never allow it
    if (o.is_zero())
    {
        throw std::runtime_error("You cannot divide a number by zero");
    }
    // If either of the values is a float, perform float division.
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value))
    {
        value = (std::holds_alternative<float>(value) ? std::get<float>(value) : static_cast<float>(std::get<int>(
                value))) /
                (std::holds_alternative<float>(o.value) ? std::get<float>(o.value) : static_cast<float>(std::get<int>(
                        o.value)));
    } else
    {
        // Check if the division results in a non-integer value when both are ints
        const int dividend = std::get<int>(value);
        if (const int divisor = std::get<int>(o.value); dividend % divisor == 0) {
            // Division results in an integer value
            value = dividend / divisor;
        } else
        {
            // Division results in a non-integer value, perform the division as float
            value = static_cast<float>(dividend) / static_cast<float>(divisor);
        }
    }
}

void Number::mod(const Number &o)
{
    // If either of the values is a float, throw error
    if (std::holds_alternative<float>(value) || std::holds_alternative<float>(o.value))
    {
        throw std::runtime_error("You can only perform modulus operation on two integers");
    }
    // Same as divide, never allow zero
    if (o.is_zero())
    {
        throw std::runtime_error("You cannot perform modulus operation by zero");
    }
    // If both values are ints, perform int mod.
    value = std::get<int>(value) % std::get<int>(o.value);
}

void Number::operate(const std::string &operation_name, const Number &o)
{
    if (operation_name == operation::add)
    {
        add(o);
    } else if (operation_name == operation::subtract)
    {
        subtract(o);
    } else if (operation_name == operation::multiply)
    {
        multiply(o);
    } else if (operation_name == operation::divide)
    {
        divide(o);
    } else if (operation_name == operation::mod)
    {
        mod(o);
    } else
    {
        throw std::runtime_error("Invalid operation " + operation_name);
    }
}

bool Number::is_int() const
{
    return std::holds_alternative<int>(value);
}

bool Number::is_zero() const
{
    return is_int() ? get_int() == 0 : get_float() == 0.0f;
}

int Number::get_int() const
{
    return std::get<int>(value);
}

float Number::get_float() const
{
    return std::get<float>(value);
}