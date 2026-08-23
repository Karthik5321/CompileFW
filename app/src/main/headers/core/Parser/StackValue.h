#pragma once
#include <variant>
#include "core/Grammar/Grammar.h"
#include "core/Lex/Lex.h"
enum class ValueType
{
    GRAMMAR,
    STATE
};
class StackValue
{
    private:
    ValueType type;
    std::variant<int,Grammar*> value;
    public:
    StackValue(int value)
    {
        this->value = value;
        this->type = ValueType::STATE;
    }
    StackValue(Grammar* value)
    {
        this->type = ValueType::GRAMMAR;
        this->value = value;
    }
    Grammar* getGrammar()
    {
        return std::get<Grammar*>(value);
    }
    int getState()
    {
        return std::get<int>(value);
    }
    ValueType getType()
    {
        return type;
    }
    void setGrammar(Grammar* value)
    {
        this->value = value;
        this->type = ValueType::GRAMMAR;
    }
    void setState(int value)
    {
        this->value = value;
        this->type = ValueType::STATE;
    }

};