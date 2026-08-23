#pragma once
#include "core/Lex/Lex.h"
#include "core/Parser/StackValue.h"
#include "core/Type/Stack.h"
enum class ActionType{
    ACCEPT,
    REDUCE,
    SHIFT
};
class Action
{
    public:
    virtual int process(Stack<StackValue>* stack,std::vector<std::vector<Action*>>* parseTable,std::vector<Grammar*>* columns) = 0;
    virtual ActionType getType() = 0;
};