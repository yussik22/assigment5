#include "ScientificNumber.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace std;

namespace
{
    constexpr size_t MAX_DIGITS = 10000;

    string removeLeadingZeros(const string& value)
    {
        size_t position = value.find_first_not_of('0');
        return position == string::npos ? "0" : value.substr(position);
    }

    void checkDigitLimit(size_t count)
    {
        if (count > MAX_DIGITS)
            throw runtime_error("Number has too many digits");
    }

    std::int32_t checkedExponent(std::int64_t value)
    {
        if (value < numeric_limits<std::int32_t>::min() ||
            value > numeric_limits<std::int32_t>::max())
        {
            throw runtime_error("Exponent is too large");
        }

        return static_cast<std::int32_t>(value);
    }

    std::int32_t compareUnsigned(const string& first, const string& second)
    {
        if (first.size() < second.size())
            return -1;
        if (first.size() > second.size())
            return 1;
        if (first < second)
            return -1;
        if (first > second)
            return 1;
        return 0;
    }

    string addUnsigned(const string& first, const string& second)
    {
        string result;
        result.reserve(max(first.size(), second.size()) + 1);

        std::int64_t firstIndex = static_cast<std::int64_t>(first.size()) - 1;
        std::int64_t secondIndex = static_cast<std::int64_t>(second.size()) - 1;
        std::int32_t carry = 0;

        while (firstIndex >= 0 || secondIndex >= 0 || carry != 0)
        {
            std::int32_t sum = carry;

            if (firstIndex >= 0)
                sum += first[static_cast<size_t>(firstIndex--)] - '0';
            if (secondIndex >= 0)
                sum += second[static_cast<size_t>(secondIndex--)] - '0';

            result.push_back(static_cast<char>('0' + sum % 10));
            carry = sum / 10;
        }

        reverse(result.begin(), result.end());
        checkDigitLimit(result.size());
        return removeLeadingZeros(result);
    }

    string subtractUnsigned(const string& first, const string& second)
    {
        // first must be greater than or equal to second.
        string result;
        result.reserve(first.size());

        std::int64_t firstIndex = static_cast<std::int64_t>(first.size()) - 1;
        std::int64_t secondIndex = static_cast<std::int64_t>(second.size()) - 1;
        std::int32_t borrow = 0;

        while (firstIndex >= 0)
        {
            std::int32_t digit = first[static_cast<size_t>(firstIndex)] - '0' - borrow;
            std::int32_t otherDigit = secondIndex >= 0
                ? second[static_cast<size_t>(secondIndex)] - '0'
                : 0;

            if (digit < otherDigit)
            {
                digit += 10;
                borrow = 1;
            }
            else
            {
                borrow = 0;
            }

            result.push_back(static_cast<char>('0' + digit - otherDigit));
            firstIndex--;
            secondIndex--;
        }

        reverse(result.begin(), result.end());
        return removeLeadingZeros(result);
    }

    string multiplyBySmall(const string& value, std::int32_t multiplier)
    {
        if (multiplier < 0 || multiplier > 10)
            throw runtime_error("Internal multiplication error");
        if (value == "0" || multiplier == 0)
            return "0";

        string result;
        result.reserve(value.size() + 1);
        std::int32_t carry = 0;

        for (std::int64_t index = static_cast<std::int64_t>(value.size()) - 1;
             index >= 0;
             index--)
        {
            std::int32_t product =
                (value[static_cast<size_t>(index)] - '0') * multiplier + carry;
            result.push_back(static_cast<char>('0' + product % 10));
            carry = product / 10;
        }

        while (carry > 0)
        {
            result.push_back(static_cast<char>('0' + carry % 10));
            carry /= 10;
        }

        reverse(result.begin(), result.end());
        checkDigitLimit(result.size());
        return removeLeadingZeros(result);
    }

    string multiplyUnsigned(const string& first, const string& second)
    {
        if (first == "0" || second == "0")
            return "0";

        checkDigitLimit(first.size() + second.size());
        vector<std::int32_t> result(first.size() + second.size(), 0);

        for (std::int64_t firstIndex = static_cast<std::int64_t>(first.size()) - 1;
             firstIndex >= 0;
             firstIndex--)
        {
            for (std::int64_t secondIndex = static_cast<std::int64_t>(second.size()) - 1;
                 secondIndex >= 0;
                 secondIndex--)
            {
                size_t resultIndex = static_cast<size_t>(firstIndex + secondIndex + 1);
                result[resultIndex] +=
                    (first[static_cast<size_t>(firstIndex)] - '0') *
                    (second[static_cast<size_t>(secondIndex)] - '0');
            }
        }

        for (std::int64_t index = static_cast<std::int64_t>(result.size()) - 1;
             index > 0;
             index--)
        {
            result[static_cast<size_t>(index - 1)] +=
                result[static_cast<size_t>(index)] / 10;
            result[static_cast<size_t>(index)] %= 10;
        }

        string text;
        text.reserve(result.size());
        size_t start = 0;
        while (start + 1 < result.size() && result[start] == 0)
            start++;

        for (size_t index = start; index < result.size(); index++)
            text.push_back(static_cast<char>('0' + result[index]));

        checkDigitLimit(text.size());
        return text;
    }

    pair<string, std::int32_t> divideBySmall(
        const string& value,
        std::int32_t divisor)
    {
        if (divisor <= 0)
            throw runtime_error("Internal division error");

        string quotient;
        quotient.reserve(value.size());
        std::int32_t remainder = 0;

        for (char character : value)
        {
            std::int32_t current = remainder * 10 + (character - '0');
            quotient.push_back(static_cast<char>('0' + current / divisor));
            remainder = current % divisor;
        }

        return {removeLeadingZeros(quotient), remainder};
    }

    pair<string, string> divideUnsigned(
        const string& dividend,
        const string& divisor)
    {
        if (divisor == "0")
            throw runtime_error("Division by zero");

        if (compareUnsigned(dividend, divisor) < 0)
            return {"0", dividend};

        string quotient;
        quotient.reserve(dividend.size());
        string remainder = "0";

        for (char character : dividend)
        {
            if (remainder == "0")
                remainder = string(1, character);
            else
                remainder.push_back(character);

            remainder = removeLeadingZeros(remainder);
            std::int32_t quotientDigit = 0;

            while (compareUnsigned(remainder, divisor) >= 0)
            {
                remainder = subtractUnsigned(remainder, divisor);
                quotientDigit++;
            }

            quotient.push_back(static_cast<char>('0' + quotientDigit));
        }

        return {removeLeadingZeros(quotient), removeLeadingZeros(remainder)};
    }

    string greatestCommonDivisor(string first, string second)
    {
        while (second != "0")
        {
            string remainder = divideUnsigned(first, second).second;
            first = second;
            second = remainder;
        }

        return first;
    }

    string appendZeros(const string& value, std::int64_t zeroCount)
    {
        if (zeroCount < 0)
            throw runtime_error("Internal exponent error");
        if (value == "0")
            return value;

        if (zeroCount > static_cast<std::int64_t>(MAX_DIGITS) ||
            value.size() + static_cast<size_t>(zeroCount) > MAX_DIGITS)
        {
            throw runtime_error("Number has too many digits");
        }

        return value + string(static_cast<size_t>(zeroCount), '0');
    }

    std::int32_t parseExponent(const string& text)
    {
        if (text.empty())
            throw runtime_error("Invalid exponent");

        size_t position = 0;
        bool negative = false;

        if (text[position] == '+' || text[position] == '-')
        {
            negative = text[position] == '-';
            position++;
        }

        if (position == text.size())
            throw runtime_error("Invalid exponent");

        std::uint64_t value = 0;
        std::uint64_t limit = negative
            ? static_cast<std::uint64_t>(numeric_limits<std::int32_t>::max()) + 1
            : static_cast<std::uint64_t>(numeric_limits<std::int32_t>::max());

        for (; position < text.size(); position++)
        {
            char character = text[position];
            if (!isdigit(static_cast<unsigned char>(character)))
                throw runtime_error("Invalid exponent");

            std::uint32_t digit = static_cast<std::uint32_t>(character - '0');
            if (value > (limit - digit) / 10)
                throw runtime_error("Exponent is too large");

            value = value * 10 + digit;
        }

        if (negative)
        {
            if (value == static_cast<std::uint64_t>(numeric_limits<std::int32_t>::max()) + 1)
                return numeric_limits<std::int32_t>::min();
            return -static_cast<std::int32_t>(value);
        }

        return static_cast<std::int32_t>(value);
    }

    std::uint64_t absoluteInt64(std::int64_t value)
    {
        if (value >= 0)
            return static_cast<std::uint64_t>(value);

        return static_cast<std::uint64_t>(-(value + 1)) + 1;
    }
}

ScientificNumber::ScientificNumber(
    const string& digits,
    bool negative,
    std::int32_t exponent)
    : digits(removeLeadingZeros(digits)),
      negative(negative),
      exponent(exponent)
{
    checkDigitLimit(this->digits.size());
    normalize();
}

ScientificNumber::ScientificNumber(
    std::int64_t mantissa,
    std::int32_t exponent)
    : digits(to_string(absoluteInt64(mantissa))),
      negative(mantissa < 0),
      exponent(exponent)
{
    normalize();
}

void ScientificNumber::normalize()
{
    digits = removeLeadingZeros(digits);

    if (digits == "0")
    {
        negative = false;
        exponent = 0;
        return;
    }

    size_t trailingZeros = 0;
    while (trailingZeros < digits.size() &&
           digits[digits.size() - 1 - trailingZeros] == '0')
    {
        trailingZeros++;
    }

    if (trailingZeros > 0)
    {
        exponent = checkedExponent(
            static_cast<std::int64_t>(exponent) +
            static_cast<std::int64_t>(trailingZeros)
        );
        digits.erase(digits.size() - trailingZeros);
    }
}

ScientificNumber ScientificNumber::fromString(const string& text)
{
    if (text.empty())
        throw runtime_error("Invalid number");

    size_t ePosition = text.find_first_of("eE");
    if (ePosition != string::npos &&
        text.find_first_of("eE", ePosition + 1) != string::npos)
    {
        throw runtime_error("Invalid number");
    }

    string numberPart = ePosition == string::npos
        ? text
        : text.substr(0, ePosition);
    std::int32_t writtenExponent = ePosition == string::npos
        ? 0
        : parseExponent(text.substr(ePosition + 1));

    bool isNegative = false;
    size_t start = 0;

    if (!numberPart.empty() &&
        (numberPart[0] == '+' || numberPart[0] == '-'))
    {
        isNegative = numberPart[0] == '-';
        start = 1;
    }

    if (start == numberPart.size())
        throw runtime_error("Invalid number");

    bool hasDot = false;
    size_t decimalDigits = 0;
    string integerDigits;
    integerDigits.reserve(numberPart.size());

    for (size_t index = start; index < numberPart.size(); index++)
    {
        char character = numberPart[index];

        if (character == '.')
        {
            if (hasDot)
                throw runtime_error("Invalid number");
            hasDot = true;
            continue;
        }

        if (!isdigit(static_cast<unsigned char>(character)))
            throw runtime_error("Invalid number");

        integerDigits.push_back(character);
        if (hasDot)
            decimalDigits++;
    }

    if (integerDigits.empty())
        throw runtime_error("Invalid number");

    if (decimalDigits > static_cast<size_t>(numeric_limits<std::int32_t>::max()))
        throw runtime_error("Number has too many decimal digits");

    std::int32_t finalExponent = checkedExponent(
        static_cast<std::int64_t>(writtenExponent) -
        static_cast<std::int64_t>(decimalDigits)
    );

    return ScientificNumber(integerDigits, isNegative, finalExponent);
}

string ScientificNumber::toString() const
{
    return (negative ? "-" : "") + digits + "e" + to_string(exponent);
}

std::int64_t ScientificNumber::toInteger() const
{
    if (isZero())
        return 0;

    if (exponent < 0)
        throw runtime_error("Expected an integer value");

    string integerText = appendZeros(digits, exponent);
    const string positiveLimit = "9223372036854775807";
    const string negativeLimit = "9223372036854775808";
    const string& limit = negative ? negativeLimit : positiveLimit;

    if (compareUnsigned(integerText, limit) > 0)
        throw runtime_error("Integer value is too large");

    std::uint64_t value = 0;
    for (char character : integerText)
        value = value * 10 + static_cast<std::uint64_t>(character - '0');

    if (!negative)
        return static_cast<std::int64_t>(value);

    if (value == static_cast<std::uint64_t>(numeric_limits<std::int64_t>::max()) + 1)
        return numeric_limits<std::int64_t>::min();

    return -static_cast<std::int64_t>(value);
}

std::int32_t ScientificNumber::getExponent() const
{
    return exponent;
}

bool ScientificNumber::isZero() const
{
    return digits == "0";
}

ScientificNumber ScientificNumber::negated() const
{
    if (isZero())
        return *this;

    return ScientificNumber(digits, !negative, exponent);
}

ScientificNumber ScientificNumber::absolute() const
{
    return ScientificNumber(digits, false, exponent);
}

ScientificNumber ScientificNumber::roundedTo(
    std::int32_t targetExponent,
    PrecisionMode mode) const
{
    if (mode == PrecisionMode::Full || isZero() || exponent >= targetExponent)
        return *this;

    std::int64_t difference =
        static_cast<std::int64_t>(targetExponent) - exponent;
    string keptDigits = "0";
    bool shouldRound = false;

    if (difference < static_cast<std::int64_t>(digits.size()))
    {
        size_t splitPosition = digits.size() - static_cast<size_t>(difference);
        keptDigits = digits.substr(0, splitPosition);
        shouldRound = digits[splitPosition] >= '5';
    }
    else if (difference == static_cast<std::int64_t>(digits.size()))
    {
        shouldRound = digits[0] >= '5';
    }

    if (mode == PrecisionMode::Round && shouldRound)
        keptDigits = addUnsigned(keptDigits, "1");

    return ScientificNumber(keptDigits, negative, targetExponent);
}

ScientificNumber ScientificNumber::add(
    const ScientificNumber& first,
    const ScientificNumber& second)
{
    if (first.isZero())
        return second;
    if (second.isZero())
        return first;

    std::int32_t commonExponent = min(first.exponent, second.exponent);
    string firstAligned = appendZeros(
        first.digits,
        static_cast<std::int64_t>(first.exponent) - commonExponent
    );
    string secondAligned = appendZeros(
        second.digits,
        static_cast<std::int64_t>(second.exponent) - commonExponent
    );

    if (first.negative == second.negative)
    {
        return ScientificNumber(
            addUnsigned(firstAligned, secondAligned),
            first.negative,
            commonExponent
        );
    }

    std::int32_t comparison = compareUnsigned(firstAligned, secondAligned);
    if (comparison == 0)
        return ScientificNumber(0, 0);

    if (comparison > 0)
    {
        return ScientificNumber(
            subtractUnsigned(firstAligned, secondAligned),
            first.negative,
            commonExponent
        );
    }

    return ScientificNumber(
        subtractUnsigned(secondAligned, firstAligned),
        second.negative,
        commonExponent
    );
}

ScientificNumber ScientificNumber::subtract(
    const ScientificNumber& first,
    const ScientificNumber& second)
{
    return add(first, second.negated());
}

ScientificNumber ScientificNumber::multiply(
    const ScientificNumber& first,
    const ScientificNumber& second)
{
    std::int32_t resultExponent = checkedExponent(
        static_cast<std::int64_t>(first.exponent) + second.exponent
    );

    return ScientificNumber(
        multiplyUnsigned(first.digits, second.digits),
        first.negative != second.negative,
        resultExponent
    );
}

ScientificNumber ScientificNumber::divideExact(
    const ScientificNumber& first,
    const ScientificNumber& second)
{
    if (second.isZero())
        throw runtime_error("Division by zero");
    if (first.isZero())
        return ScientificNumber(0, 0);

    string divisor = greatestCommonDivisor(first.digits, second.digits);
    string numerator = divideUnsigned(first.digits, divisor).first;
    string denominator = divideUnsigned(second.digits, divisor).first;

    std::int32_t powersOfTwo = 0;
    std::int32_t powersOfFive = 0;

    while (true)
    {
        auto division = divideBySmall(denominator, 2);
        if (division.second != 0)
            break;
        denominator = division.first;
        powersOfTwo++;
    }

    while (true)
    {
        auto division = divideBySmall(denominator, 5);
        if (division.second != 0)
            break;
        denominator = division.first;
        powersOfFive++;
    }

    if (denominator != "1")
    {
        throw runtime_error(
            "Division has an infinite decimal result; use div(a, b, exponent, cut/round)"
        );
    }

    std::int32_t decimalPlaces = max(powersOfTwo, powersOfFive);

    for (std::int32_t i = powersOfTwo; i < decimalPlaces; i++)
        numerator = multiplyBySmall(numerator, 2);
    for (std::int32_t i = powersOfFive; i < decimalPlaces; i++)
        numerator = multiplyBySmall(numerator, 5);

    std::int32_t resultExponent = checkedExponent(
        static_cast<std::int64_t>(first.exponent) - second.exponent - decimalPlaces
    );

    return ScientificNumber(
        numerator,
        first.negative != second.negative,
        resultExponent
    );
}

ScientificNumber ScientificNumber::divide(
    const ScientificNumber& first,
    const ScientificNumber& second,
    std::int32_t targetExponent,
    PrecisionMode mode)
{
    if (mode == PrecisionMode::Full)
        return divideExact(first, second);
    if (second.isZero())
        throw runtime_error("Division by zero");
    if (first.isZero())
        return ScientificNumber(0, 0);

    std::int64_t shift =
        static_cast<std::int64_t>(first.exponent) -
        second.exponent -
        targetExponent;

    string numerator = first.digits;
    string denominator = second.digits;

    if (shift >= 0)
        numerator = appendZeros(numerator, shift);
    else
        denominator = appendZeros(denominator, -shift);

    auto division = divideUnsigned(numerator, denominator);
    string quotient = division.first;
    const string& remainder = division.second;

    if (mode == PrecisionMode::Round && remainder != "0")
    {
        string doubledRemainder = addUnsigned(remainder, remainder);
        if (compareUnsigned(doubledRemainder, denominator) >= 0)
            quotient = addUnsigned(quotient, "1");
    }

    return ScientificNumber(
        quotient,
        first.negative != second.negative,
        targetExponent
    );
}

std::int32_t ScientificNumber::compare(
    const ScientificNumber& first,
    const ScientificNumber& second)
{
    if (first.isZero() && second.isZero())
        return 0;

    if (first.negative != second.negative)
        return first.negative ? -1 : 1;

    std::int64_t firstHighestPosition =
        static_cast<std::int64_t>(first.digits.size()) - 1 + first.exponent;
    std::int64_t secondHighestPosition =
        static_cast<std::int64_t>(second.digits.size()) - 1 + second.exponent;

    std::int32_t magnitudeComparison = 0;

    if (firstHighestPosition < secondHighestPosition)
    {
        magnitudeComparison = -1;
    }
    else if (firstHighestPosition > secondHighestPosition)
    {
        magnitudeComparison = 1;
    }
    else
    {
        size_t maximumLength = max(first.digits.size(), second.digits.size());

        for (size_t index = 0; index < maximumLength; index++)
        {
            char firstDigit = index < first.digits.size()
                ? first.digits[index]
                : '0';
            char secondDigit = index < second.digits.size()
                ? second.digits[index]
                : '0';

            if (firstDigit < secondDigit)
            {
                magnitudeComparison = -1;
                break;
            }
            if (firstDigit > secondDigit)
            {
                magnitudeComparison = 1;
                break;
            }
        }
    }

    return first.negative ? -magnitudeComparison : magnitudeComparison;
}
