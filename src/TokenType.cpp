#include "TokenType.hpp"
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <functional>

namespace {
    //таблица с информацией
    constexpr OperatorInfo table[OpCount] = { //priority, arity, asociativity
        /*PLUS*/ {1, 2, Associativity::LEFT},
        /*MINUS*/ {1, 2, Associativity::LEFT},
        /*MULTIPLY*/ {2, 2, Associativity::LEFT},
        /*DIVIDE*/ {2, 2, Associativity::LEFT},
        /*POW*/ {4, 2, Associativity::RIGHT},
        /*UNARY_PLUS*/ {3, 1, Associativity::RIGHT},
        /*UNARY_MINUS*/ {3, 1, Associativity::RIGHT},
        /*ASSIGN*/ {0, 2, Associativity::RIGHT},
    };

    struct FuncInfo {
        size_t minArgs;
        std::optional<size_t> maxArgs;
        std::function<double(const std::vector<double>&)> operation;
    };

    std::unordered_map<std::string, FuncInfo> FunctionInfo = {
        {"sin", {1, 1, [](const std::vector<double>& args) { return std::sin(args[0]); }}},
        {"cos", {1, 1, [](const std::vector<double>& args) { return std::cos(args[0]); }}},
        {"sqrt", {1, 1, [](const std::vector<double>& args) { return std::sqrt(args[0]); }}},
        {"exp", {1, 1, [](const std::vector<double>& args) { return std::exp(args[0]); }}},
        {"log", {1, 1, [](const std::vector<double>& args) { return std::log(args[0]); }}},
        {"atan2", {2, 2, [](const std::vector<double>& args) { return std::atan2(args[0], args[1]); }}},
        {"max", {1, std::nullopt, [](const std::vector<double>& args) { return *std::max_element(args.begin(), args.end()); }}},
        {"min", {1, std::nullopt, [](const std::vector<double>& args) { return *std::min_element(args.begin(), args.end()); }}}
    };
}

TokenClass classify(Type t) {
    switch (t) {
        case Type::INT:
        case Type::DOUBLE: return TokenClass::NUMBER;

        case Type::PLUS:
        case Type::MINUS:
        case Type::MULTIPLY:
        case Type::POW:
        case Type::UNARY_MINUS:
        case Type::UNARY_PLUS:
        case Type::ASSIGN:
        case Type::DIVIDE: return TokenClass::OPERATOR;

        case Type::IDENTIFIER: return TokenClass::IDENTIFIER;

        case Type::FUNCTION: return TokenClass::FUNCTION;

        case Type::COMMA: return TokenClass::COMMA;

        case Type::LEFTBRACKET: return TokenClass::LEFTBRACKET;
        case Type::RIGHTBRACKET: return TokenClass::RIGHTBRACKET;

        default: throw std::runtime_error("classify error");
    }
}

bool isOperator(Type type) {
    return static_cast<size_t>(type) < OpCount;
}

OperatorInfo getOperatorInfo(Type type) {
    //достаём из таблицы информацию о типе
    if (static_cast<size_t>(type) >= OpCount) throw std::invalid_argument("unknown type");
    
    return table[static_cast<size_t>(type)];
}

//функции и вычисление
FuncCalculator::FuncCalculator(const std::string& lex_) {
    auto it = FunctionInfo.find(lex_);
    if (it == FunctionInfo.end()) { FuncCalculator::InvalidFuncName = true; return; }

    FuncCalculator::minArgs = (it->second).minArgs;
    FuncCalculator::maxArgs = (it->second).maxArgs;
    FuncCalculator::lex = lex_;
    FuncCalculator::InvalidFuncName = false;
}

bool FuncCalculator::acceptsArgCount(size_t argCount) const {
    return !InvalidFuncName && argCount >= minArgs && (!maxArgs || argCount <= *maxArgs);
}

double FuncCalculator::calculate(const std::vector<double>& args) {
    if (FuncCalculator::InvalidFuncName) throw std::runtime_error("invalid function name");
    if (!acceptsArgCount(args.size())) throw std::runtime_error("invalid number of arguments");

    auto it = FunctionInfo.find(FuncCalculator::lex);
    if (it != FunctionInfo.end()) return (it->second).operation(args);
    throw std::runtime_error("invalid function name");
}
