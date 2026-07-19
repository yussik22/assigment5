#include "Interpreter.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace
{
    enum class TokenType
    {
        Number,
        Name,
        Plus,
        Minus,
        Multiply,
        Divide,
        LeftParenthesis,
        RightParenthesis,
        Comma,
        End
    };

    struct Token
    {
        TokenType type;
        string text;
    };

    class Tokenizer
    {
    private:
        string text;
        size_t position = 0;

    public:
        explicit Tokenizer(const string& text) : text(text)
        {
        }

        vector<Token> tokenize()
        {
            vector<Token> tokens;

            while (position < text.size())
            {
                char current = text[position];

                if (isspace(static_cast<unsigned char>(current)))
                {
                    position++;
                    continue;
                }

                if (isdigit(static_cast<unsigned char>(current)) || current == '.')
                {
                    size_t start = position;
                    bool hasDot = false;
                    bool hasDigit = false;

                    while (position < text.size())
                    {
                        char character = text[position];

                        if (isdigit(static_cast<unsigned char>(character)))
                        {
                            hasDigit = true;
                            position++;
                        }
                        else if (character == '.' && !hasDot)
                        {
                            hasDot = true;
                            position++;
                        }
                        else
                        {
                            break;
                        }
                    }

                    if (!hasDigit)
                        throw runtime_error("Invalid number");

                    if (position < text.size() &&
                        (text[position] == 'e' || text[position] == 'E'))
                    {
                        position++;

                        if (position < text.size() &&
                            (text[position] == '+' || text[position] == '-'))
                        {
                            position++;
                        }

                        size_t exponentStart = position;
                        while (position < text.size() &&
                               isdigit(static_cast<unsigned char>(text[position])))
                        {
                            position++;
                        }

                        if (exponentStart == position)
                            throw runtime_error("Invalid exponent");
                    }

                    tokens.push_back({
                        TokenType::Number,
                        text.substr(start, position - start)
                    });
                    continue;
                }

                if (isalpha(static_cast<unsigned char>(current)) || current == '_')
                {
                    size_t start = position;

                    while (position < text.size() &&
                           (isalnum(static_cast<unsigned char>(text[position])) ||
                            text[position] == '_'))
                    {
                        position++;
                    }

                    tokens.push_back({
                        TokenType::Name,
                        text.substr(start, position - start)
                    });
                    continue;
                }

                position++;

                if (current == '+')
                    tokens.push_back({TokenType::Plus, "+"});
                else if (current == '-')
                    tokens.push_back({TokenType::Minus, "-"});
                else if (current == '*')
                    tokens.push_back({TokenType::Multiply, "*"});
                else if (current == '/')
                    tokens.push_back({TokenType::Divide, "/"});
                else if (current == '(')
                    tokens.push_back({TokenType::LeftParenthesis, "("});
                else if (current == ')')
                    tokens.push_back({TokenType::RightParenthesis, ")"});
                else if (current == ',')
                    tokens.push_back({TokenType::Comma, ","});
                else
                    throw runtime_error(string("Unknown character: ") + current);
            }

            tokens.push_back({TokenType::End, ""});
            return tokens;
        }
    };
}

class ExpressionParser
{
private:
    Interpreter& interpreter;
    vector<Token> tokens;
    size_t position = 0;
    map<string, ScientificNumber> localVariables;
    std::int32_t callDepth;

    const Token& currentToken() const
    {
        return tokens[position];
    }

    bool match(TokenType type)
    {
        if (currentToken().type != type)
            return false;

        position++;
        return true;
    }

    void expect(TokenType type, const string& message)
    {
        if (!match(type))
            throw runtime_error(message);
    }

    ScientificNumber requireNumber(const ExpressionValue& value) const
    {
        if (!value.isNumber)
            throw runtime_error("A number was expected");

        return value.number;
    }

    ExpressionValue parseExpression()
    {
        ExpressionValue value = parseTerm();

        while (currentToken().type == TokenType::Plus ||
               currentToken().type == TokenType::Minus)
        {
            TokenType operation = currentToken().type;
            position++;

            ScientificNumber left = requireNumber(value);
            ScientificNumber right = requireNumber(parseTerm());

            value = ExpressionValue::fromNumber(
                operation == TokenType::Plus
                    ? ScientificNumber::add(left, right)
                    : ScientificNumber::subtract(left, right)
            );
        }

        return value;
    }

    ExpressionValue parseTerm()
    {
        ExpressionValue value = parseUnary();

        while (currentToken().type == TokenType::Multiply ||
               currentToken().type == TokenType::Divide)
        {
            TokenType operation = currentToken().type;
            position++;

            ScientificNumber left = requireNumber(value);
            ScientificNumber right = requireNumber(parseUnary());

            value = ExpressionValue::fromNumber(
                operation == TokenType::Multiply
                    ? ScientificNumber::multiply(left, right)
                    : ScientificNumber::divideExact(left, right)
            );
        }

        return value;
    }

    ExpressionValue parseUnary()
    {
        if (match(TokenType::Minus))
            return ExpressionValue::fromNumber(requireNumber(parseUnary()).negated());

        if (match(TokenType::Plus))
            return parseUnary();

        return parsePrimary();
    }

    ExpressionValue parsePrimary()
    {
        if (currentToken().type == TokenType::Number)
        {
            string text = currentToken().text;
            position++;
            return ExpressionValue::fromNumber(ScientificNumber::fromString(text));
        }

        if (currentToken().type == TokenType::Name)
        {
            string name = currentToken().text;
            position++;

            if (match(TokenType::LeftParenthesis))
            {
                vector<ExpressionValue> arguments;

                if (currentToken().type != TokenType::RightParenthesis)
                {
                    while (true)
                    {
                        arguments.push_back(parseExpression());

                        if (!match(TokenType::Comma))
                            break;
                    }
                }

                expect(TokenType::RightParenthesis, "Expected ')'");
                return interpreter.callFunction(name, arguments, callDepth);
            }

            if (name == "full" || name == "cut" || name == "round")
                return ExpressionValue::fromWord(name);

            auto localVariable = localVariables.find(name);
            if (localVariable != localVariables.end())
                return ExpressionValue::fromNumber(localVariable->second);

            auto globalVariable = interpreter.variables.find(name);
            if (globalVariable != interpreter.variables.end())
                return ExpressionValue::fromNumber(globalVariable->second);

            if (interpreter.hasUserFunction(name))
                return ExpressionValue::fromWord(name);

            throw runtime_error("Unknown variable: " + name);
        }

        if (match(TokenType::LeftParenthesis))
        {
            ExpressionValue value = parseExpression();
            expect(TokenType::RightParenthesis, "Expected ')'");
            return value;
        }

        throw runtime_error("Expected a number, variable or function");
    }

public:
    ExpressionParser(
        Interpreter& interpreter,
        const string& expression,
        const map<string, ScientificNumber>& localVariables,
        std::int32_t callDepth)
        : interpreter(interpreter),
          tokens(Tokenizer(expression).tokenize()),
          localVariables(localVariables),
          callDepth(callDepth)
    {
    }

    ExpressionValue parse()
    {
        ExpressionValue result = parseExpression();

        if (currentToken().type != TokenType::End)
            throw runtime_error("Unexpected text after expression");

        if (!result.isNumber)
            throw runtime_error("Expression did not return a number");

        return result;
    }
};

ExpressionValue ExpressionValue::fromNumber(const ScientificNumber& value)
{
    ExpressionValue result;
    result.number = value;
    return result;
}

ExpressionValue ExpressionValue::fromWord(const string& value)
{
    ExpressionValue result;
    result.isNumber = false;
    result.word = value;
    return result;
}

string Interpreter::trim(const string& text)
{
    size_t start = 0;
    while (start < text.size() && isspace(static_cast<unsigned char>(text[start])))
        start++;

    size_t end = text.size();
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1])))
        end--;

    return text.substr(start, end - start);
}

bool Interpreter::isValidIdentifier(const string& name)
{
    if (name.empty() ||
        (!isalpha(static_cast<unsigned char>(name[0])) && name[0] != '_'))
    {
        return false;
    }

    for (char character : name)
    {
        if (!isalnum(static_cast<unsigned char>(character)) && character != '_')
            return false;
    }

    return true;
}

bool Interpreter::isReservedName(const string& name)
{
    static const set<string> reservedNames = {
        "var", "def", "exit", "quit",
        "full", "cut", "round",
        "add", "sub", "mul", "div",
        "abs", "max", "min", "pow", "integral"
    };

    return reservedNames.find(name) != reservedNames.end();
}

vector<string> Interpreter::splitParameterNames(const string& text)
{
    vector<string> parameters;

    if (trim(text).empty())
        return parameters;

    string parameter;
    stringstream stream(text);
    set<string> usedNames;

    while (getline(stream, parameter, ','))
    {
        parameter = trim(parameter);

        if (!isValidIdentifier(parameter))
            throw runtime_error("Invalid parameter name: " + parameter);
        if (isReservedName(parameter))
            throw runtime_error("Reserved parameter name: " + parameter);
        if (!usedNames.insert(parameter).second)
            throw runtime_error("Duplicate parameter: " + parameter);

        parameters.push_back(parameter);
    }

    return parameters;
}

PrecisionMode Interpreter::readPrecisionMode(const ExpressionValue& value)
{
    if (value.isNumber)
        throw runtime_error("Expected full, cut or round");

    if (value.word == "full")
        return PrecisionMode::Full;
    if (value.word == "cut")
        return PrecisionMode::Cut;
    if (value.word == "round")
        return PrecisionMode::Round;

    throw runtime_error("Unknown precision mode: " + value.word);
}

ScientificNumber Interpreter::readNumberArgument(
    const vector<ExpressionValue>& arguments,
    size_t index)
{
    if (index >= arguments.size() || !arguments[index].isNumber)
        throw runtime_error("Expected a number argument");

    return arguments[index].number;
}

std::int32_t Interpreter::readInt32Argument(
    const vector<ExpressionValue>& arguments,
    size_t index,
    const string& description)
{
    std::int64_t value = readNumberArgument(arguments, index).toInteger();

    if (value < numeric_limits<std::int32_t>::min() ||
        value > numeric_limits<std::int32_t>::max())
    {
        throw runtime_error(description + " is outside int32 range");
    }

    return static_cast<std::int32_t>(value);
}

ScientificNumber Interpreter::applyPrecision(
    const ScientificNumber& value,
    const vector<ExpressionValue>& arguments,
    size_t firstOptionalArgument) const
{
    if (arguments.size() == firstOptionalArgument)
        return value;

    if (arguments.size() == firstOptionalArgument + 1)
    {
        PrecisionMode mode = readPrecisionMode(arguments[firstOptionalArgument]);

        if (mode != PrecisionMode::Full)
            throw runtime_error("Precision exponent is missing");

        return value;
    }

    if (arguments.size() == firstOptionalArgument + 2)
    {
        std::int32_t targetExponent = readInt32Argument(
            arguments,
            firstOptionalArgument,
            "Precision exponent"
        );
        PrecisionMode mode = readPrecisionMode(arguments[firstOptionalArgument + 1]);

        if (mode == PrecisionMode::Full)
            throw runtime_error("Use full without a precision exponent");

        return value.roundedTo(targetExponent, mode);
    }

    throw runtime_error("Wrong number of arguments");
}

ScientificNumber Interpreter::evaluate(
    const string& expression,
    const map<string, ScientificNumber>& localVariables,
    std::int32_t callDepth)
{
    if (trim(expression).empty())
        throw runtime_error("Expression is empty");

    ExpressionParser parser(*this, expression, localVariables, callDepth);
    return parser.parse().number;
}

ScientificNumber Interpreter::getVariable(
    const string& name,
    const map<string, ScientificNumber>& localVariables) const
{
    auto localVariable = localVariables.find(name);
    if (localVariable != localVariables.end())
        return localVariable->second;

    auto globalVariable = variables.find(name);
    if (globalVariable != variables.end())
        return globalVariable->second;

    throw runtime_error("Unknown variable: " + name);
}

bool Interpreter::hasUserFunction(const string& name) const
{
    return functions.find(name) != functions.end();
}

ScientificNumber Interpreter::callUserFunction(
    const string& name,
    const vector<ExpressionValue>& arguments,
    std::int32_t callDepth)
{
    if (callDepth >= 50)
        throw runtime_error("Too many nested function calls");

    auto functionIterator = functions.find(name);
    if (functionIterator == functions.end())
        throw runtime_error("Unknown function: " + name);

    const FunctionDefinition& function = functionIterator->second;

    if (arguments.size() != function.parameters.size())
        throw runtime_error("Wrong number of arguments for " + name);

    map<string, ScientificNumber> localVariables;

    for (size_t index = 0; index < arguments.size(); index++)
    {
        if (!arguments[index].isNumber)
            throw runtime_error("User functions accept only numbers");

        localVariables[function.parameters[index]] = arguments[index].number;
    }

    return evaluate(function.body, localVariables, callDepth + 1);
}

ScientificNumber Interpreter::calculatePower(
    const ScientificNumber& base,
    std::int64_t power,
    std::int32_t targetExponent,
    PrecisionMode mode)
{
    bool negativePower = power < 0;
    std::uint64_t remainingPower = negativePower
        ? static_cast<std::uint64_t>(-(power + 1)) + 1
        : static_cast<std::uint64_t>(power);

    ScientificNumber result(1, 0);
    ScientificNumber current = base;

    while (remainingPower > 0)
    {
        if (remainingPower % 2 == 1)
            result = ScientificNumber::multiply(result, current);

        remainingPower /= 2;

        if (remainingPower > 0)
            current = ScientificNumber::multiply(current, current);
    }

    if (negativePower)
    {
        return mode == PrecisionMode::Full
            ? ScientificNumber::divideExact(ScientificNumber(1, 0), result)
            : ScientificNumber::divide(
                ScientificNumber(1, 0),
                result,
                targetExponent,
                mode
            );
    }

    return mode == PrecisionMode::Full
        ? result
        : result.roundedTo(targetExponent, mode);
}

ExpressionValue Interpreter::callFunction(
    const string& name,
    const vector<ExpressionValue>& arguments,
    std::int32_t callDepth)
{
    if (name == "add" || name == "sub" || name == "mul")
    {
        if (arguments.size() < 2)
            throw runtime_error(name + " needs at least 2 arguments");

        ScientificNumber first = readNumberArgument(arguments, 0);
        ScientificNumber second = readNumberArgument(arguments, 1);
        ScientificNumber result = name == "add"
            ? ScientificNumber::add(first, second)
            : name == "sub"
                ? ScientificNumber::subtract(first, second)
                : ScientificNumber::multiply(first, second);

        return ExpressionValue::fromNumber(applyPrecision(result, arguments, 2));
    }

    if (name == "div")
    {
        if (arguments.size() == 2)
        {
            return ExpressionValue::fromNumber(
                ScientificNumber::divideExact(
                    readNumberArgument(arguments, 0),
                    readNumberArgument(arguments, 1)
                )
            );
        }

        if (arguments.size() == 3)
        {
            if (readPrecisionMode(arguments[2]) != PrecisionMode::Full)
                throw runtime_error("div(a, b, mode) supports only full");

            return ExpressionValue::fromNumber(
                ScientificNumber::divideExact(
                    readNumberArgument(arguments, 0),
                    readNumberArgument(arguments, 1)
                )
            );
        }

        if (arguments.size() != 4)
            throw runtime_error("div format: div(a, b) or div(a, b, exponent, cut/round)");

        std::int32_t targetExponent = readInt32Argument(
            arguments,
            2,
            "Precision exponent"
        );
        PrecisionMode mode = readPrecisionMode(arguments[3]);

        if (mode == PrecisionMode::Full)
            throw runtime_error("Use div(a, b, full) for exact division");

        return ExpressionValue::fromNumber(
            ScientificNumber::divide(
                readNumberArgument(arguments, 0),
                readNumberArgument(arguments, 1),
                targetExponent,
                mode
            )
        );
    }

    if (name == "abs")
    {
        if (arguments.empty())
            throw runtime_error("abs needs an argument");

        ScientificNumber result = readNumberArgument(arguments, 0).absolute();
        return ExpressionValue::fromNumber(applyPrecision(result, arguments, 1));
    }

    if (name == "max" || name == "min")
    {
        if (arguments.size() < 2)
            throw runtime_error(name + " needs 2 arguments");

        ScientificNumber first = readNumberArgument(arguments, 0);
        ScientificNumber second = readNumberArgument(arguments, 1);
        std::int32_t comparison = ScientificNumber::compare(first, second);
        ScientificNumber result = name == "max"
            ? (comparison >= 0 ? first : second)
            : (comparison <= 0 ? first : second);

        return ExpressionValue::fromNumber(applyPrecision(result, arguments, 2));
    }

    if (name == "pow")
    {
        if (arguments.size() != 2 &&
            arguments.size() != 3 &&
            arguments.size() != 4)
        {
            throw runtime_error(
                "pow format: pow(base, power), pow(base, power, full), "
                "or pow(base, power, exponent, cut/round)"
            );
        }

        ScientificNumber base = readNumberArgument(arguments, 0);
        std::int64_t power = readNumberArgument(arguments, 1).toInteger();
        std::int32_t targetExponent = 0;
        PrecisionMode mode = PrecisionMode::Full;

        if (arguments.size() == 3)
        {
            if (readPrecisionMode(arguments[2]) != PrecisionMode::Full)
                throw runtime_error("pow(base, power, mode) supports only full");
        }
        else if (arguments.size() == 4)
        {
            targetExponent = readInt32Argument(
                arguments,
                2,
                "Precision exponent"
            );
            mode = readPrecisionMode(arguments[3]);

            if (mode == PrecisionMode::Full)
                throw runtime_error("Use pow(base, power, full) for exact power");
        }

        return ExpressionValue::fromNumber(
            calculatePower(base, power, targetExponent, mode)
        );
    }

    if (name == "integral")
    {
        if (arguments.size() != 3 &&
            arguments.size() != 5 &&
            arguments.size() != 6)
        {
            throw runtime_error(
                "integral format: integral(function, a, b) or "
                "integral(function, a, b, exponent, cut/round, steps)"
            );
        }

        if (arguments[0].isNumber)
            throw runtime_error("The first integral argument must be a function name");

        string functionName = arguments[0].word;
        auto functionIterator = functions.find(functionName);

        if (functionIterator == functions.end())
            throw runtime_error("Unknown function: " + functionName);
        if (functionIterator->second.parameters.size() != 1)
            throw runtime_error("Integral function must have exactly one parameter");

        ScientificNumber leftNumber = readNumberArgument(arguments, 1);
        ScientificNumber rightNumber = readNumberArgument(arguments, 2);
        std::int32_t targetExponent = -6;
        PrecisionMode mode = PrecisionMode::Round;
        std::int32_t steps = 100;

        if (arguments.size() >= 5)
        {
            targetExponent = readInt32Argument(
                arguments,
                3,
                "Integral precision exponent"
            );
            mode = readPrecisionMode(arguments[4]);

            if (mode == PrecisionMode::Full)
                throw runtime_error("Integral needs cut or round precision");
        }

        if (arguments.size() == 6)
        {
            steps = readInt32Argument(arguments, 5, "Integral step count");
        }

        if (steps <= 0 || steps > 10000)
            throw runtime_error("Integral steps must be from 1 to 10000");

        ScientificNumber interval = ScientificNumber::subtract(
            rightNumber,
            leftNumber
        );

        if (interval.isZero())
            return ExpressionValue::fromNumber(ScientificNumber(0, 0));

        std::int64_t guardExponent =
            static_cast<std::int64_t>(targetExponent) - 6;
        std::int64_t stepDigits = static_cast<std::int64_t>(to_string(steps).size());
        std::int64_t intervalExponent =
            static_cast<std::int64_t>(interval.getExponent()) - stepDigits - 2;
        std::int64_t chosenExponent = min(guardExponent, intervalExponent);

        if (chosenExponent < numeric_limits<std::int32_t>::min() ||
            chosenExponent > numeric_limits<std::int32_t>::max())
        {
            throw runtime_error("Integral precision is outside int32 range");
        }

        std::int32_t internalExponent = static_cast<std::int32_t>(chosenExponent);
        ScientificNumber stepSize = ScientificNumber::divide(
            interval,
            ScientificNumber(steps, 0),
            internalExponent,
            PrecisionMode::Round
        );

        ScientificNumber weightedSum(0, 0);

        for (std::int32_t index = 0; index <= steps; index++)
        {
            ScientificNumber x = index == steps
                ? rightNumber
                : ScientificNumber::add(
                    leftNumber,
                    ScientificNumber::multiply(
                        stepSize,
                        ScientificNumber(index, 0)
                    )
                );

            vector<ExpressionValue> functionArguments = {
                ExpressionValue::fromNumber(x)
            };

            ScientificNumber y = callUserFunction(
                functionName,
                functionArguments,
                callDepth + 1
            );

            if (index != 0 && index != steps)
            {
                y = ScientificNumber::multiply(
                    y,
                    ScientificNumber(2, 0)
                );
            }

            weightedSum = ScientificNumber::add(weightedSum, y);
        }

        ScientificNumber answer = ScientificNumber::multiply(
            weightedSum,
            stepSize
        );
        answer = ScientificNumber::divideExact(
            answer,
            ScientificNumber(2, 0)
        );

        return ExpressionValue::fromNumber(
            answer.roundedTo(targetExponent, mode)
        );
    }

    return ExpressionValue::fromNumber(
        callUserFunction(name, arguments, callDepth)
    );
}

string Interpreter::execute(const string& input)
{
    string line = trim(input);

    if (line.empty())
        return "";

    if (line.rfind("var ", 0) == 0)
    {
        size_t equalPosition = line.find('=');

        if (equalPosition == string::npos)
            throw runtime_error("Variable format: var name = expression");

        string name = trim(line.substr(4, equalPosition - 4));
        string expression = trim(line.substr(equalPosition + 1));

        if (!isValidIdentifier(name))
            throw runtime_error("Invalid variable name: " + name);
        if (isReservedName(name))
            throw runtime_error("Reserved variable name: " + name);
        if (expression.empty())
            throw runtime_error("Variable expression is empty");
        if (variables.find(name) != variables.end())
            throw runtime_error("Variable '" + name + "' already exists");
        if (functions.find(name) != functions.end())
            throw runtime_error("A function named '" + name + "' already exists");

        ScientificNumber value = evaluate(expression);
        variables[name] = value;

        return name + " = " + value.toString();
    }

    if (line.rfind("def ", 0) == 0)
    {
        size_t leftParenthesis = line.find('(');
        size_t rightParenthesis = line.find(')', leftParenthesis);
        size_t leftBrace = line.find('{', rightParenthesis);
        size_t rightBrace = line.rfind('}');

        if (leftParenthesis == string::npos ||
            rightParenthesis == string::npos ||
            leftBrace == string::npos ||
            rightBrace == string::npos ||
            rightParenthesis > leftBrace ||
            rightBrace <= leftBrace)
        {
            throw runtime_error("Function format: def name(a, b) { expression }");
        }

        if (!trim(line.substr(rightParenthesis + 1, leftBrace - rightParenthesis - 1)).empty() ||
            !trim(line.substr(rightBrace + 1)).empty())
        {
            throw runtime_error("Unexpected text in function definition");
        }

        string name = trim(line.substr(4, leftParenthesis - 4));
        vector<string> parameters = splitParameterNames(
            line.substr(
                leftParenthesis + 1,
                rightParenthesis - leftParenthesis - 1
            )
        );
        string body = trim(
            line.substr(leftBrace + 1, rightBrace - leftBrace - 1)
        );

        if (!isValidIdentifier(name))
            throw runtime_error("Invalid function name: " + name);
        if (isReservedName(name))
            throw runtime_error("Reserved function name: " + name);
        if (body.empty())
            throw runtime_error("Function body is empty");
        if (functions.find(name) != functions.end())
            throw runtime_error("Function '" + name + "' already exists");
        if (variables.find(name) != variables.end())
            throw runtime_error("A variable named '" + name + "' already exists");

        functions[name] = {parameters, body};
        return "Function " + name + " created";
    }

    return evaluate(line).toString();
}
