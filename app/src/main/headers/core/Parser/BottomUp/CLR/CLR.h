#pragma once
#include "core/Grammar/Grammar.h"
#include<vector>
#include<map>
#include<string>
#include "core/Type/UniqueList.h"
#include "core/Parser/Parser.h"
#include "core/Type/AST/AST.h"
#include "core/Parser/BottomUp/AugmentedGrammar.h"
#include "core/Parser/BottomUp/State.h"
#include "core/Parser/BottomUp/LR.h"
class CLR : public LR
{
    public:
    CLR() : LR() {
        LR::lookahead = 1;
    }
    virtual UniqueList<std::vector<Grammar*>> getlookahead(Context context,AugmentedGrammar* augmentedGrammar,AugmentedGrammar* parentAugmentedGrammar){
        if(parentAugmentedGrammar == nullptr){
            return augmentedGrammar->lookahead;
        }
        int index = parentAugmentedGrammar->dotIndex;
        int ruleIndex = parentAugmentedGrammar->ruleIndex;
        UniqueList<std::vector<Grammar*>> lookaheadSet;
        Grammar* grammar = parentAugmentedGrammar->grammar;
        if(grammar->rules[ruleIndex].size() <= index){
            return parentAugmentedGrammar->lookahead;
        }
        Grammar* nextGrammar = grammar->rules[ruleIndex][index];
        if(nextGrammar->type == GrammarType::NON_TERMINAL){
            std::vector<Grammar*> newSequence;
            for(int i = index + 1; i < grammar->rules[ruleIndex].size(); i++){
                newSequence.push_back(grammar->rules[ruleIndex][i]);
            }
          
            std::vector<std::vector<Grammar*>> newSequenceWithoutEpsilon;
            for(const std::vector<Grammar*>& lookaheadSequence : parentAugmentedGrammar->lookahead){
                std::vector<Grammar*> tempSeq;
                tempSeq.insert(tempSeq.end(),newSequence.begin(),newSequence.end());
                for(Grammar* lookaheadGrammar : lookaheadSequence){
                    tempSeq.push_back(lookaheadGrammar);
                }
                newSequenceWithoutEpsilon.push_back(tempSeq);
            }
            Grammar newGrammar(context.allocateGrammarCode(), "TEMP", GrammarType::NON_TERMINAL,false, newSequenceWithoutEpsilon);
            return FirstSet_K(context.getGrammars(), &newGrammar, LR::lookahead);
        }
        else{
            return parentAugmentedGrammar->lookahead;
        }
    }
};