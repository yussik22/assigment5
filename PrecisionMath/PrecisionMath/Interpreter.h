#pragma once

#include "ScientificNumber.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct FunctionDefinition
{
    std::vector<std::string> parameters;
    std::string body;
};

struct ExpressionValue
{
    bool isNumber = true;
    ScientificNumber number;
    std::string word;

    static ExpressionValue fromNumber(const ScientificNumber& value);
    static ExpressionValue fromWord(const std::string& value);
};

class ExpressionParser;

class Interpreter
{
private:
    std::map<std::string, ScientificNumber> variables;
    std::map<std::string, FunctionDefinition> functions;

    static std::string trim(const std::string& text);
    static bool isValidIdentifier(const std::string& name);
    static bool isReservedName(const std::string& name);
    static std::vector<std::string> splitParameterNames(const std::string& text);
    static PrecisionMode readPrecisionMode(const ExpressionValue& value);
    static ScientificNumber readNumberArgument(
        const std::vector<ExpressionValue>& arguments,
        size_t index
    );
    static std::int32_t readInt32Argument(
        const std::vector<ExpressionValue>& arguments,
        size_t index,
        const std::string& description
    );

    ScientificNumber applyPrecision(
        const ScientificNumber& value,
        const std::vector<ExpressionValue>& arguments,
        size_t firstOptionalArgument
    ) const;

    ScientificNumber evaluate(
        const std::string& expression,
        const std::map<std::string, ScientificNumber>& localVariables = {},
        std::int32_t callDepth = 0
    );

    ScientificNumber getVariable(
        const std::string& name,
        const std::map<std::string, ScientificNumber>& localVariables
    ) const;

    bool hasUserFunction(const std::string& name) const;

    ExpressionValue callFunction(
        const std::string& name,
        const std::vector<ExpressionValue>& arguments,
        std::int32_t callDepth
    );

    ScientificNumber callUserFunction(
        const std::string& name,
        const std::vector<ExpressionValue>& arguments,
        std::int32_t callDepth
    );

    ScientificNumber calculatePower(
        const ScientificNumber& base,
        std::int64_t power,
        std::int32_t targetExponent,
        PrecisionMode mode
    );

    friend class ExpressionParser;

public:
    std::string execute(const std::string& input);
};
