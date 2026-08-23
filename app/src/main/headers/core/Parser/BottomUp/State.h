#pragma once
#include "core/Grammar/Grammar.h"
#include<vector>
#include<map>
#include<string>
#include "core/Type/UniqueList.h"
#include "core/Parser/BottomUp/AugmentedGrammar.h"
#include "core/Parser/BottomUp/LR.h"
class State{
    public:
    UniqueList<AugmentedGrammar> augmentedGrammars;
    State(UniqueList<AugmentedGrammar> augmentedGrammars) : augmentedGrammars(augmentedGrammars) {}
    bool isEqual(State* other){
        return augmentedGrammars == other->augmentedGrammars;
    }
    bool isEqualWithOutLookahead(State* other){
        if(augmentedGrammars.size() != other->augmentedGrammars.size()){
            return false;
        }
        for(int i = 0;i < augmentedGrammars.size();i++){
            bool isEqual = false;
            for(int j =0; j < other->augmentedGrammars.size();j++)
            {
                if(augmentedGrammars[i].isEqualWithoutLookahead(other->augmentedGrammars[j])){
                    isEqual = true;
                }
            }
            if(!isEqual)
            {
                return false;
            }
        }
        return true;
    }
    void insertAugmentedGrammar(AugmentedGrammar augmentedGrammar){
        augmentedGrammars.insert(augmentedGrammar);
    }
    friend std::ostream& operator<<(std::ostream& os, const State& state) {
        os << "State: " << std::endl;
        for(const auto& augmentedGrammar : state.augmentedGrammars) {
            os << "  Grammar: " << augmentedGrammar.grammar->name
               << ", Rule Index: " << augmentedGrammar.ruleIndex
               << ", Dot Index: " << augmentedGrammar.dotIndex
               << ", Lookahead: [";
            for(const auto& lookaheadSequence : augmentedGrammar.lookahead) {
                os << "[";
                for(const auto& grammar : lookaheadSequence) {
                    os << grammar->name << ",";
                }
                os << "]";
            }
            os << "]" << std::endl;
        }
        return os;
    }
};
