#pragma once
#include "core/Type/AST/AST.h"
#include <string>
#include "core/Lex/Lex.h"
#include <vector>
#include "core/Grammar/Grammar.h"
#include "core/Context/Context.h"
class Parser
{
    protected:
        int lookahead;
    public:
    Parser() : lookahead(0) {}
    virtual AST* parse(Token* token) = 0;
    virtual void uploadTable(std::string filename){}
    virtual void saveTable(std::string filename){}
    virtual void generateParseTable(Context context) = 0;
    int getLookaheadCount() {
        return lookahead;
    }
    virtual void setLookaheadCount(int newLookahead) {
        lookahead = newLookahead;
    }
};