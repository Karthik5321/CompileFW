#pragma once
#include "core/Grammar/Grammar.h"
#include "core/Type/UniqueList.h"

class AugmentedGrammar{
public:
   Grammar* grammar;
   int ruleIndex;
   int dotIndex;
   UniqueList<std::vector<Grammar*>> lookahead;
   AugmentedGrammar(Grammar* grammar, int ruleIndex, int dotIndex, UniqueList<std::vector<Grammar*>> lookahead) : grammar(grammar), ruleIndex(ruleIndex), dotIndex(dotIndex), lookahead(lookahead) {}
   void moveDot(Grammar* grammar){
    if(grammar == nullptr) return;
    if(grammar->rules[ruleIndex].size() > dotIndex)
        {
            if(grammar->rules[ruleIndex][dotIndex] == grammar){
                dotIndex++;
            }
        }
    }
    bool operator<(const AugmentedGrammar& other) const {
        if(grammar != other.grammar) return grammar < other.grammar;
        if(ruleIndex != other.ruleIndex) return ruleIndex < other.ruleIndex;
        if(dotIndex != other.dotIndex) return dotIndex < other.dotIndex;
        return lookahead < other.lookahead;
    }
    bool operator==(const AugmentedGrammar& other) const {
        return grammar == other.grammar && ruleIndex == other.ruleIndex && dotIndex == other.dotIndex && lookahead == other.lookahead;
    }
    bool operator!=(const AugmentedGrammar& other) const {
        return !(*this == other);
    }
    bool isEqualWithoutLookahead(const AugmentedGrammar& other) const {
        return grammar == other.grammar && ruleIndex == other.ruleIndex && dotIndex == other.dotIndex;
    }
   
};
