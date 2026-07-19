#include "Interpreter.h"

#include <exception>
#include <iostream>
#include <string>

using namespace std;

void printCommands()
{
    cout << "Available commands and syntax:" << endl;
    cout << "  Number: 123, 1.25, 123e-2" << endl;
    cout << "  Expression: a + b, a - b, a * b, a / b, (expression)" << endl;
    cout << "  Variable: var name = expression" << endl;
    cout << "  Function: def name(a, b) { expression }" << endl;
    cout << "  Function call: name(a, b)" << endl;
    cout << "  add(a, b) | add(a, b, full) | add(a, b, exponent, cut/round)" << endl;
    cout << "  sub(a, b) | sub(a, b, full) | sub(a, b, exponent, cut/round)" << endl;
    cout << "  mul(a, b) | mul(a, b, full) | mul(a, b, exponent, cut/round)" << endl;
    cout << "  div(a, b) | div(a, b, full) | div(a, b, exponent, cut/round)" << endl;
    cout << "  abs(x) | abs(x, full) | abs(x, exponent, cut/round)" << endl;
    cout << "  max(a, b) | max(a, b, full) | max(a, b, exponent, cut/round)" << endl;
    cout << "  min(a, b) | min(a, b, full) | min(a, b, exponent, cut/round)" << endl;
    cout << "  pow(base, power) | pow(base, power, full)" << endl;
    cout << "  pow(base, power, exponent, cut/round)" << endl;
    cout << "  integral(function, a, b)" << endl;
    cout << "  integral(function, a, b, exponent, cut/round, steps)" << endl;
    cout << "  Exit: exit or quit" << endl;
    cout << endl;
}

int main()
{
    Interpreter interpreter;
    string line;

    cout << "PrecisionMath interpreter" << endl;
    printCommands();

    while (true)
    {
        cout << "> ";

        if (!getline(cin, line) || line == "exit" || line == "quit")
            break;

        try
        {
            string result = interpreter.execute(line);

            if (!result.empty())
                cout << result << endl;
        }
        catch (const exception& error)
        {
            cout << "Error: " << error.what() << endl;
        }
    }

    return 0;
}
