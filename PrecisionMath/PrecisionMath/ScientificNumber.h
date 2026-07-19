#pragma once

#include <cstdint>
#include <string>

enum class PrecisionMode
{
    Full,
    Cut,
    Round
};

class ScientificNumber
{
private:
    std::string digits;
    bool negative;
    std::int32_t exponent;

    ScientificNumber(
        const std::string& digits,
        bool negative,
        std::int32_t exponent
    );

    void normalize();

public:
    ScientificNumber(std::int64_t mantissa = 0, std::int32_t exponent = 0);

    static ScientificNumber fromString(const std::string& text);

    std::string toString() const;
    std::int64_t toInteger() const;
    std::int32_t getExponent() const;

    bool isZero() const;
    ScientificNumber negated() const;
    ScientificNumber absolute() const;
    ScientificNumber roundedTo(
        std::int32_t targetExponent,
        PrecisionMode mode
    ) const;

    static ScientificNumber add(
        const ScientificNumber& first,
        const ScientificNumber& second
    );

    static ScientificNumber subtract(
        const ScientificNumber& first,
        const ScientificNumber& second
    );

    static ScientificNumber multiply(
        const ScientificNumber& first,
        const ScientificNumber& second
    );

    static ScientificNumber divideExact(
        const ScientificNumber& first,
        const ScientificNumber& second
    );

    static ScientificNumber divide(
        const ScientificNumber& first,
        const ScientificNumber& second,
        std::int32_t targetExponent,
        PrecisionMode mode
    );

    static std::int32_t compare(
        const ScientificNumber& first,
        const ScientificNumber& second
    );
};
