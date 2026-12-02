#include "PostfixConverter.hpp"

#include <stack>
#include <stdexcept>

namespace {
//условие извлечения операторов из стека. Здесь влияет приоритет и ассоциативность
bool shouldPopOperator(Type top, Type cur) {
    if (top == Type::LEFTBRACKET) return false;

    OperatorInfo topInf = getOperatorInfo(top);
    OperatorInfo curInf = getOperatorInfo(cur);

    if (topInf.priority > curInf.priority) return true;
    if (topInf.priority == curInf.priority && curInf.associativity == Associativity::LEFT) return true;

    return false;
}
}

std::vector<Token> PostfixConverter::convert(const std::vector<Token>& tokens) {
    std::vector<Token> res;
    std::stack<Token> stack;

    size_t sz = tokens.size();
    bool expOperand = true; //флаг для возможности унарных операторов

    for (size_t i = 0; i <= sz; i++) {
        TokenClass tClass = i < sz ? classify(tokens[i].type) : TokenClass::END;

        switch (tClass) {
        case TokenClass::NUMBER: res.push_back(tokens[i]); expOperand = false; break;

        case TokenClass::IDENTIFIER: {
            if (i < sz - 1 && classify(tokens[i+1].type) == TokenClass::LEFTBRACKET) {
                Token fu = tokens[i];
                fu.type = Type::FUNCTION;
                stack.push(fu);
                expOperand = true;
            }
            else {
                res.push_back(tokens[i]); 
                expOperand = false;
            }
            break;
        }

        case TokenClass::LEFTBRACKET: stack.push(tokens[i]); expOperand = true; break;
        
        case TokenClass::RIGHTBRACKET: 
            while (true) {
                if (stack.empty()) throw PostfixError("unexpected closing parenthesis", tokens[i].pos);
                if (stack.top().type == Type::LEFTBRACKET) break;
                res.push_back(stack.top());
                stack.pop();
            }
            stack.pop();
            if (!stack.empty() && stack.top().type == Type::FUNCTION) { //переносим функцию
                res.push_back(stack.top());
                stack.pop();
            }
            expOperand = false;
            break;

        case TokenClass::OPERATOR: {
            Token op = tokens[i];

            //унарные плюс и минус относятся к операнду, перехватываем их тут с помощью флага
            if (expOperand) {
                if (op.type == Type::PLUS) { op.type = Type::UNARY_PLUS; stack.push(op); }
                else if (op.type == Type::MINUS) { op.type = Type::UNARY_MINUS; stack.push(op); }
                else throw PostfixError("expected operand", tokens[i].pos);
            }
            else {
                while (!stack.empty() && shouldPopOperator(stack.top().type, tokens[i].type)) {
                    res.push_back(stack.top());
                    stack.pop();
                }
                stack.push(tokens[i]);
            }
            expOperand = true;
            break;
        }
        
        case TokenClass::END:
            while (!stack.empty()) {
                if (stack.top().type == Type::LEFTBRACKET) throw PostfixError("unclosed opening parenthesis", stack.top().pos);
                res.push_back(stack.top());
                stack.pop();
            }
            break;
            
        default: break;
        }
    }

    return res;
}