#pragma once
#include "core/Grammar/Grammar.h"
#include "core/Type/UniqueList.h"
#include "core/Lex/Lex.h"
class AST
{
    public:
     struct TreeNode{
        Token* grammar;
        UniqueList<TreeNode*> children;
        TreeNode(Token* grammar) : grammar(grammar) {}
     };
     TreeNode* node;
    AST(Token* grammar) : node(new TreeNode(grammar)) {}
    AST(){}
};