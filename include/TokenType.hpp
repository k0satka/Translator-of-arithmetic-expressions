#pragma once

#include <stdexcept>
#include <optional>
#include <vector>
#include <string>

//типы токенов
enum class Type { PLUS, MINUS, MULTIPLY, DIVIDE, POW, UNARY_PLUS, UNARY_MINUS, ASSIGN, INT, DOUBLE, COMMA, IDENTIFIER, FUNCTION, LEFTBRACKET, RIGHTBRACKET, size };
constexpr size_t OpCount = 8; //кол-во операторов

//классификации токенов
enum class TokenClass { NUMBER, OPERATOR, IDENTIFIER, FUNCTION, COMMA, LEFTBRACKET, RIGHTBRACKET, END, size };
TokenClass classify(Type type);

//информация об операторе
enum class Associativity { LEFT, RIGHT };

struct OperatorInfo {
    int priority;
    size_t arity;
    Associativity associativity;
};

bool isOperator(Type type);

OperatorInfo getOperatorInfo(Type type);

//функции и вычисление
class FuncCalculator {
    size_t minArgs = 0;
    std::optional<size_t> maxArgs;

public:
    std::string lex;
    bool InvalidFuncName;

    FuncCalculator(const std::string& lex_); //проверит есть ли функция по таблице и заполнит поля
    bool acceptsArgCount(size_t argCount) const;
    double calculate(const std::vector<double>& args); //найдёт функцию по лексеме в таблице и посчитает результат
};
