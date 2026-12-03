#include "Evaluator.hpp"

#include <stack>
#include <stdexcept>
#include <cmath>
#include <variant>
#include <numbers>
#include <limits>

namespace {
    //для констант отдельная таблица
    const std::unordered_map<std::string, double> constants = {
        {"PI", std::numbers::pi},
        {"E", std::numbers::e},
        {"PHI", std::numbers::phi},
        {"EPS", std::numeric_limits<double>::epsilon()}
    };

    double resolveValue(const std::variant<double, Token>& value, const std::unordered_map<std::string, double>& variables) {

        //double
        if (std::holds_alternative<double>(value)) return std::get<double>(value);

        //indefier
        else if (std::holds_alternative<Token>(value)) {
            const Token& identifier = std::get<Token>(value);

            //поиск среди пользовательских переменных
            auto it = variables.find(identifier.lex);
            if (it != variables.end()) return it->second;
            //среди констант
            auto itc = constants.find(identifier.lex);
            if (itc != constants.end()) return itc->second;

            throw EvaluatorError("unknown variable", identifier.pos);
        }
        else throw EvaluatorError("unknown variant", std::string::npos);
    }
}

double Evaluator::evaluate(const std::vector<Token>& tokens, std::unordered_map<std::string, double>& variables) {
    //стек хранит либо число, либо токен если это identifier. Хранит целый токен, а не только имя identifier, чтобы сохранить позицию для ошибок.
    std::stack<std::variant<double, Token>> stack;

    size_t sz = tokens.size();
    for (size_t i = 0; i < sz; i++) {
        switch (classify(tokens[i].type)) {
            case TokenClass::NUMBER: {
                double a;
                try { 
                    size_t processed = 0; //сколько символов обработано
                    a = std::stod(tokens[i].lex, &processed); 
                    if (processed != tokens[i].lex.size()) throw std::runtime_error("stod error");
                }
                catch (const std::exception& e) { throw EvaluatorError(std::string(e.what()), tokens[i].pos); }
                stack.push(a);
                break;
            }

            case TokenClass::IDENTIFIER:
                stack.push(tokens[i]);
                break;

            case TokenClass::FUNCTION: {
                FuncCalculator fcal(tokens[i].lex); //в конструкторе проверяет есть ли такая функция и устанавливает флаг, тип, кол-во аргументов.

                if (fcal.InvalidFuncName) throw EvaluatorError("invalid function name", tokens[i].pos);

                size_t argCount = tokens[i].argCount;
                if (!fcal.acceptsArgCount(argCount)) throw EvaluatorError("invalid number of arguments", tokens[i].pos);
                if (stack.size() < argCount) throw EvaluatorError("not enough arguments", tokens[i].pos);

                std::vector<double> args(argCount);
                for (size_t i = argCount; i > 0; i--) {
                    args[i-1] = resolveValue(stack.top(), variables);
                    stack.pop();
                }

                try { stack.push(fcal.calculate(args)); }
                catch (...) { throw EvaluatorError("error in calculating the function", tokens[i].pos); }

                break;
            }

            case TokenClass::OPERATOR: {
                OperatorInfo OpInf = getOperatorInfo(tokens[i].type);

                if (OpInf.arity == 1) {
                    if (stack.size() < 1) throw EvaluatorError("not enough operands", tokens[i].pos); //в стеке не хватает операднов

                    double a = resolveValue(stack.top(), variables);
                    stack.pop();

                    switch (tokens[i].type) {
                        case Type::UNARY_MINUS:
                            stack.push(-a);
                            break;
                        case Type::UNARY_PLUS:
                            stack.push(a);
                            break;
                        default: throw EvaluatorError("incorrect operator type", tokens[i].pos);
                    }
                }

                else if (OpInf.arity == 2) {
                    if (stack.size() < 2) throw EvaluatorError("not enough operands", tokens[i].pos); //в стеке не хватает операднов

                    //обработка присваивания
                    if (tokens[i].type == Type::ASSIGN) {
                        double right = resolveValue(stack.top(), variables);
                        stack.pop();

                        auto left = stack.top();
                        stack.pop();
                        if (std::holds_alternative<Token>(left) && std::get<Token>(left).type == Type::IDENTIFIER) {
                            const Token& leftToken = std::get<Token>(left);
                            //имена констант нельзя повторять:
                            auto it = constants.find(leftToken.lex);
                            if (it != constants.end()) throw EvaluatorError("cannot assign to constant", tokens[i].pos);

                            variables[leftToken.lex] = right;
                        }
                        else throw EvaluatorError("invalid assignment target", tokens[i].pos);

                        stack.push(right);
                        break;
                    }

                    double right = resolveValue(stack.top(), variables);
                    stack.pop();
                    double left = resolveValue(stack.top(), variables);
                    stack.pop();
                    
                    switch (tokens[i].type) {
                        case Type::DIVIDE:
                            if (right == 0.0) throw EvaluatorError("division by zero", tokens[i].pos);
                            stack.push(left / right);
                            break;
                        case Type::PLUS:
                            stack.push(left + right);
                            break;
                        case Type::MINUS:
                            stack.push(left - right);
                            break;
                        case Type::MULTIPLY:
                            stack.push(left * right);
                            break;
                        case Type::POW:
                            stack.push(std::pow(left, right));
                            break;
                        default: throw EvaluatorError("incorrect operator type", tokens[i].pos);
                    }
                }
                else throw EvaluatorError("incorrect arity", tokens[i].pos);
                break;
            }
            default: throw EvaluatorError("unexpected token", tokens[i].pos);
        }
    }

    if (stack.size() != 1) throw EvaluatorError("invalid postfix expression", std::string::npos);
    return resolveValue(stack.top(), variables);
}
