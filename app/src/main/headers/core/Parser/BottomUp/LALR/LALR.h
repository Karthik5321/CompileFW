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
#include "core/Grammar/Grammar.h"
#include "core/Parser/BottomUp//CLR/CLR.h"
class LALR : public CLR
{

    public:
    LALR() : CLR() {
        CLR::lookahead = 1;
    }
    bool chekReduceConflict(std::vector<Action*> actions,std::vector<Action*> newActions)
    {
        for(int i = 0; i < actions.size(); i++)
        {
            if(actions[i] == nullptr || newActions[i] == nullptr)
            {
                continue;
            }
            if(actions[i]->getType() == ActionType::REDUCE)
            {
                    if(dynamic_cast<REDUCE*>(actions[i])->grammar != dynamic_cast<REDUCE*>(newActions[i])->grammar)
                    {
                        return true;
                    }
            }
        }
        return false;
    }
    // A (correctedIndex, index) pair, one per state. Must stay a plain
    // vector, not a UniqueList: UniqueList's element-level dedup silently
    // collapses {correctedIndex, index} down to one element whenever the two
    // happen to be equal (the common case - every state starts out mapped to
    // itself before any merge is found), which corrupted stateGroup[1] reads
    // below into an out-of-bounds access.
    std::vector<std::vector<int>> getCorrectedIndex(Context context, std::vector<State> states,std::vector<std::vector<Action*>>* parseTable)
    {
        std::vector<std::vector<int>> correctIndex;
        for(int i = 0; i < states.size(); i++)
        {
            int correctedIndex = i;
            for(int j = 0; j < i; j++)
            {   
                if(states[i].isEqualWithOutLookahead(&states[j]))
                {
                    std::cout << "Matched With "<< states[i] << " New State " << states[j] << std::endl;
                    if(chekReduceConflict((*parseTable)[i],(*parseTable)[j]))
                    {
                        throw std::runtime_error("Conflict in parser table");
                    }
                    for(int k = 0; k < correctIndex.size(); k++)
                    {
                        std::vector<int> stateGroup = correctIndex[k];
                        if(stateGroup[1] == j)
                        {
                            correctedIndex = stateGroup[0];
                            break;
                        }
                    }
                    if(correctedIndex != i)
                    {
                     correctIndex.push_back(std::vector<int>{correctedIndex, i});
                    }
                }
            }
            
        }
        return correctIndex;
    }
    void handleRepetativeState(Context context, std::vector<std::vector<int>> correctIndex)
    {
        for(int i =0; i < CLR::parseTable.size(); i++)
        {
          for(int j = 0; j < CLR::parseTable[i].size(); j++)
          {
            Action* action = CLR::parseTable[i][j];
            if(action != nullptr)
            {
               if(action->getType() == ActionType::SHIFT)
               {
                   SHIFT* shiftAction = dynamic_cast<SHIFT*>(action);
                   if(shiftAction != nullptr)
                   {
                       int stateIndex = shiftAction->stateIndex;
                        for(int k = 0; k < correctIndex.size(); k++)
                        {
                            std::vector<int> stateGroup = correctIndex[k];
                            if(stateGroup[1] == stateIndex)
                            {
                                 shiftAction->stateIndex = stateGroup[0];
                                 break;
                            }
                        }
                   }
               }
            }
          }
        }
        for(int i =0; i < correctIndex.size(); i++)
        {
            std::vector<int> stateGroup = correctIndex[i];
            CLR::states.erase(CLR::states.begin() + stateGroup[1]);
            CLR::parseTable.erase(CLR::parseTable.begin() + stateGroup[1]);
        }
    }
    virtual void generateParseTable(Context context) override {
        CLR::generateParseTable(context);
        std::vector<std::vector<int>> correctIndex = getCorrectedIndex(context, CLR::states,&(CLR::parseTable));
        handleRepetativeState(context, correctIndex);
    }
   
    void setLookahead(int newLookahead) {
        if(newLookahead < 1){
            newLookahead = 1;
        }
        LR::lookahead = newLookahead;
    }

};