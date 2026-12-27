#ifndef NUMBER_HPP
#define NUMBER_HPP

#include <optional>
#include <variant>
#include <string>

using number_t = std::variant<int, float>;

struct Number
{

    explicit Number(const number_t &data) : value(data)
    {
    }

    // get the number if the entire text is a number, and throw an error if the number is out of range
    [[nodiscard]] static std::optional<Number> from_string(const std::string &);

    void add(const Number &);

    void subtract(const Number &);

    void multiply(const Number &);

    void divide(const Number &);

    void mod(const Number &);

    void operate(const std::string &, const Number &);

    [[nodiscard]] bool is_int() const;

    [[nodiscard]] bool is_zero() const;

    [[nodiscard]] int get_int() const;

    [[nodiscard]] float get_float() const;

    std::variant<int, float> value;
};


#endif
