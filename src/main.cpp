#include "Translator.hpp"
#include "TranslatorError.hpp"
#include <iostream>
#include <exception>

namespace {
    void printHelp() {
        std::cout << R"(Enter one expression per line.

Numbers: 42, 3.14, .5, 12.
Operators: +, -, *, /, ^. Use parentheses to group expressions.
Unary signs are allowed: -2^2 gives -4, and 2^-3 gives 0.125.
Powers group from right to left: 2^3^2 gives 512.

Variables: enter x=2, then use x in later expressions.
Names are case-sensitive and start with a letter or underscore.
After the first character, digits are allowed.

Constants: PI, E, PHI (golden ratio), EPS (machine epsilon).
Constants cannot be reassigned.

Functions: sin(x), cos(x), sqrt(x), exp(x), log(x), atan2(y, x).
Angles are in radians. log is the natural logarithm.
min and max take one or more comma-separated arguments.

Examples: 2*(3+4), sin(PI/2), max(1, 2^3, sqrt(9)).
Type 'exit' to quit.
)";
    }
}

int main() {
    Translator translator;

    std::string str;

    std::cout << "Translator of arithmetic expressions.\n";
    std::cout << "Type 'help' for help or 'exit' to quit.\n\n";

    while (true) {
        std::cout << ">>> ";

        if (!std::getline(std::cin, str)) break;

        if (str == "exit") break;

        if (str == "help") { printHelp(); continue; }

        if (str.empty()) continue;

        try {
            std::cout << translator.translate(str) << '\n';
        }
        catch (const TranslatorError& e) {
            if (e.position() != std::string::npos) {
                std::cout << str << '\n' << std::string(e.position(), ' ') << '^' << '\n';
            }

            std::cout << e.stage() << ": " << e.what() << '\n';
        }
        catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
        }
    }
    //на мой взгляд такой интерфейс максимально практичный, поэтому принципиально не делаю красивый
    
    return 0;
}