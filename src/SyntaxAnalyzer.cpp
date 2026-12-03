#include "SyntaxAnalyzer.hpp"

#include <stack>
#include <stdexcept>

namespace {
//состояния КА
enum class State { EXP_OPERAND, EXP_OPERATOR, size }; 

//возможные действия
enum class Action { NONE, PUSH, POP, SEPARATE_ARGUMENT, CHECK_STACK, SEND_ERROR, size };

struct Parenthesis {
    Token token;
    bool functionCall;
};

struct Cell {
    State nextState;
    Action action;
};

//таблица с правилами, где по состоянию и токену можно посмотреть следующее состояние и действие
constexpr Cell table[static_cast<size_t>(State::size)][static_cast<size_t>(TokenClass::size)] = {
    /*EXP_OPERAND*/{
        {State::EXP_OPERATOR, Action::NONE}, //number
        {State::EXP_OPERAND, Action::SEND_ERROR}, //operator
        {State::EXP_OPERATOR, Action::NONE}, //identifier
        {State::EXP_OPERATOR, Action::SEND_ERROR}, //function
        {State::EXP_OPERAND, Action::SEND_ERROR}, //comma
        {State::EXP_OPERAND, Action::PUSH}, //leftbracket
        {State::EXP_OPERAND, Action::SEND_ERROR}, //rightbracket
        {State::EXP_OPERAND, Action::SEND_ERROR}, //end
    },
    /*EXP_OPERATOR*/{
        {State::EXP_OPERATOR, Action::SEND_ERROR}, //number
        {State::EXP_OPERAND, Action::NONE}, //operator
        {State::EXP_OPERATOR, Action::SEND_ERROR}, //identifier
        {State::EXP_OPERATOR, Action::SEND_ERROR}, //function
        {State::EXP_OPERAND, Action::SEPARATE_ARGUMENT}, //comma
        {State::EXP_OPERATOR, Action::SEND_ERROR}, //leftbracket
        {State::EXP_OPERATOR, Action::POP}, //rightbracket
        {State::EXP_OPERATOR, Action::CHECK_STACK}, //end
    }
};
}

void SyntaxAnalyzer::analyze(const std::vector<Token>& tokens) {
    State state = State::EXP_OPERAND; //начальное состояние
    TokenClass tClass; //тип символа
    std::stack<Parenthesis> stack; //для проверки скобок

    size_t i = 0;
    size_t len = tokens.size();

    while (i <= len) {
        tClass = i < len ? classify(tokens[i].type) : TokenClass::END;

        //исключение из правил для унарных +-
        if (i < len && state == State::EXP_OPERAND && (tokens[i].type == Type::PLUS || tokens[i].type == Type::MINUS)) {
            ++i;
            continue;
        }

        //исключение из правил для функций. паттерн: name(
        if (i + 1 < len && state == State::EXP_OPERAND && tokens[i].type == Type::IDENTIFIER && tokens[i + 1].type == Type::LEFTBRACKET) {
            stack.push({tokens[i+1], true});
            i += 2;
            continue;
        }

        Cell toDo = table[static_cast<size_t>(state)][static_cast<size_t>(tClass)];

        switch (toDo.action) {
            case Action::NONE: break;
            case Action::PUSH: stack.push({tokens[i], false}); break;
            case Action::POP: if (stack.empty()) throw SyntaxError("unexpected closing parenthesis", tokens[i].pos); else stack.pop(); break;
            case Action::SEPARATE_ARGUMENT:
                if (stack.empty() || !stack.top().functionCall)
                    throw SyntaxError("unexpected comma", tokens[i].pos);
                break;
            case Action::CHECK_STACK: if (!stack.empty()) throw SyntaxError("unclosed opening parenthesis", stack.top().token.pos); break;
            case Action::SEND_ERROR: 
                if (state == State::EXP_OPERAND) {
                    if (tokens.empty()) throw SyntaxError("expected operand", 0);
                    if (i == len) throw SyntaxError("expected operand", tokens.back().pos == std::string::npos ? tokens.back().pos : tokens.back().pos + tokens.back().lex.size());
                    throw SyntaxError("expected operand", tokens[i].pos);
                }
                else throw SyntaxError("expected operator", tokens[i].pos);
                break;
            default: break;
        }

        if (tClass == TokenClass::END) break;

        state = toDo.nextState;
        i += 1;
    }
}
