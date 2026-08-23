#pragma once

#include <cassert>
#include <string>
#include <vector>
#include "core/Lex/TokenDef.h"
#include "core/Type/UniqueList.h"
enum class GrammarType{
    TERMINAL,
    NON_TERMINAL,
    END_SYMBOL,
    EPSILON
};

class Grammar{
    public:
        // Codes 0 and 1 are reserved by the framework for the EPSILON and
        // END_SYMBOL sentinels (see globals below). Every other Grammar —
        // every TERMINAL/NON_TERMINAL a grammar author defines — must use
        // MIN_USER_CODE (2) or above so it can never collide with those
        // sentinels in code-indexed tables.
        static constexpr int MIN_USER_CODE = 2;

        const int code;
        std::string name;
        GrammarType type;
        TokenDef  tokenDef;
        bool isStartSymbol = false;
        std::vector<std::vector<Grammar*>> rules;
        // Marks a self-reference "stub" (see docs/constraints.md §1) used
        // inside a grammar's own rule to refer to that same grammar (direct
        // recursion, e.g. `A -> A b`). When true, resolving the stub is just
        // "whichever grammar's rule this slot came from" — no need to scan
        // context.getGrammars() by name. Forward/mutual references to a
        // *different* grammar's stub still fall back to that scan.
        bool selfReference = false;


        Grammar(int code,std::string name, GrammarType type, std::vector<std::vector<Grammar*>> rules) : code(code),name(name), type(type), rules(rules) { checkCode(code, type); };
        Grammar(int code,std::string name, GrammarType type, TokenDef tokenDef) :code(code), name(name), type(type), tokenDef(tokenDef) { checkCode(code, type); };
        Grammar(int code,std::string name, GrammarType type, bool isStartSymbol, std::vector<std::vector<Grammar*>> rules) :code(code), name(name), type(type), isStartSymbol(isStartSymbol), rules(rules) { checkCode(code, type); };
        Grammar(int code,std::string name, GrammarType type, std::vector<std::vector<Grammar*>> rules,bool selfReference) :code(code), name(name), type(type), rules(rules) {
            this->selfReference = selfReference;
            checkCode(code, type);
        };
        Grammar(int code,std::string name, GrammarType type, bool isStartSymbol,bool selfReference, std::vector<std::vector<Grammar*>> rules) :code(code), name(name), type(type), isStartSymbol(isStartSymbol), rules(rules) {
            this->selfReference = selfReference;
            checkCode(code, type);
        };
        // Enforces the code-0/1 reservation above. EPSILON/END_SYMBOL are the
        // only types allowed to use those low codes; everything else must be
        // >= MIN_USER_CODE.
        static void checkCode(int code, GrammarType type){
            assert((code >= MIN_USER_CODE || type == GrammarType::EPSILON || type == GrammarType::END_SYMBOL)
                && "Grammar code 0/1 is reserved for the framework's EPSILON/END_SYMBOL sentinels; use Grammar::MIN_USER_CODE (2) or higher");
        }
        bool isSelfReference()
        {
            return selfReference;
        }
        void setSelfReference(bool selfReference)
        {
            this->selfReference = selfReference;
        }
        static Grammar getGrammarByName(std::vector<Grammar> grammarList, std::string name){
            for(int i = 0; i < grammarList.size(); i++){
                if(grammarList[i].name == name){
                    return grammarList[i];
                }
            }
            return Grammar(0,"EPSILON", GrammarType::EPSILON, std::vector<std::vector<Grammar*>>());
        }
        bool operator<(const Grammar& other) const {
            if(name != other.name) return name < other.name;
            return this->code < other.code;
        }
        void setStartSymbol(bool isStartSymbol)
        {
            this->isStartSymbol = isStartSymbol;
        }
        bool operator>(const Grammar& other) const {
            if(name != other.name) return name > other.name;
            return this->code > other.code;
        }
        bool operator==(const Grammar& other) const {
            return this->code == other.code;
        }
};

Grammar EPSILON(0,"EPSILON", GrammarType::EPSILON, std::vector<std::vector<Grammar*>>());
Grammar END_SYMBOL(1,"$", GrammarType::END_SYMBOL, TokenDef("$", "", 0));

UniqueList<Grammar*> First_Helper(std::vector<Grammar*> grammarList, Grammar* grammar, UniqueList<Grammar*> visited){
    if(visited.find(grammar) != visited.end()){
        return UniqueList<Grammar*>();
    }
    UniqueList<Grammar*> result;

    if(grammar->type == GrammarType::TERMINAL){
        result.insert(grammar);
        return result;
    }
    if(grammar->type == GrammarType::EPSILON){
        result.insert(grammar);
        return result;
    }
    if(grammar->type == GrammarType::END_SYMBOL){
        result.insert(grammar);
        return result;
    }
    visited.insert(grammar);
    if(grammar->type == GrammarType::NON_TERMINAL){
   
    Grammar* currentGrammar = grammar;
    if(grammar->selfReference)
    {
        for(int i = 0; i < grammarList.size(); i++){
            if(grammarList[i]->name == grammar->name){
                currentGrammar = grammarList[i];
                break;
            }
        }
    }
    for(int j = 0; j < currentGrammar->rules.size(); j++){
         
        std::vector<Grammar*> rule = currentGrammar->rules[j];
        bool hasEpsilon = rule.empty();
        for(int k = 0; k < rule.size(); k++){
            Grammar* symbol = rule[k];
            hasEpsilon = false;
            UniqueList<Grammar*> temp = First_Helper(grammarList, symbol, visited);
            if(temp.find(&EPSILON) != temp.end()){
                    hasEpsilon = true;
                    temp.erase(&EPSILON);
                    result.insert(temp.begin(), temp.end());
            } else {
                result.insert(temp.begin(), temp.end());
                break;
            }
        }
        if(hasEpsilon){
            result.insert(&EPSILON);
        }
    }
    return result;

    }

}

UniqueList<Grammar*> Follow_Helper(std::vector<Grammar*> grammarList, Grammar* grammar, UniqueList<Grammar*> visited){
    if(visited.find(grammar) != visited.end()){
        return UniqueList<Grammar*>();
    }
    if(grammar->type == GrammarType::TERMINAL || grammar->type == GrammarType::EPSILON || grammar->type == GrammarType::END_SYMBOL){
        return UniqueList<Grammar*>();
    }
    UniqueList<Grammar*> result;
    if(grammar->isStartSymbol){
        result.insert(&END_SYMBOL);
    }

    visited.insert(grammar);
    for(int i = 0; i < grammarList.size(); i++){
        Grammar* currentGrammar = grammarList[i];
        for(int j = 0; j < currentGrammar->rules.size(); j++){
            std::vector<Grammar*> rule = currentGrammar->rules[j];
            bool found = false;
            for(int k = 0; k < rule.size(); k++){
                    if(found)
                    {
                        UniqueList<Grammar*> temp = First_Helper(grammarList, rule[k], UniqueList<Grammar*>());
                        if(temp.find(&EPSILON) != temp.end()){
                            temp.erase(&EPSILON);
                            result.insert(temp.begin(), temp.end());
                        } else {
                            found = *rule[k] == *grammar;
                            result.insert(temp.begin(), temp.end());
                        }
                    }
                    if(*rule[k] == *grammar){
                        found = true;
                    }

            }
            if(found){
                UniqueList<Grammar*> temp = Follow_Helper(grammarList, currentGrammar, visited);
                result.insert(temp.begin(), temp.end());
            }
        }
    }
    return result;
};

UniqueList<Grammar*> FollowSet(std::vector<Grammar*> grammarList, Grammar* grammar)
{
    return Follow_Helper(grammarList, grammar, UniqueList<Grammar*>());
}
UniqueList<Grammar*> FirstSet(std::vector<Grammar*> grammarList, Grammar* grammar){
    return First_Helper(grammarList, grammar, UniqueList<Grammar*>());
}
void concat( std::vector<Grammar*>* list, std::vector<Grammar*> list2, int k)
{
    if(list->size() >= k)
    {
        return;
    }
    for(int i = 0; i < list2.size(); i++){
        if(list2[i] == &EPSILON)
        {
            continue;
        }
        if(list->size() < k)
        {
            list->push_back(list2[i]);
        }
        if(list->size() >= k)
        {
            return;
        }
    }
}

UniqueList<std::vector<Grammar*>> FirstSet_K(std::vector<Grammar*> grammarList, Grammar* grammar, int k)
{
   UniqueList<std::vector<Grammar*>> result;
   UniqueList<Grammar*> firstSet = FirstSet(grammarList, grammar);
   for(int i = 0; i < firstSet.size(); i++){
    result.insert(std::vector<Grammar*>({firstSet[i]}));
   }
   return result; 
};

UniqueList<std::vector<Grammar*>> FollowSet_K(std::vector<Grammar*> grammarList, Grammar* grammar, int k)
{
   UniqueList<std::vector<Grammar*>> result;
   UniqueList<Grammar*> followSet = FollowSet(grammarList, grammar);
   for(int i = 0; i < followSet.size(); i++){
    result.insert(std::vector<Grammar*>({followSet[i]}));
   }
   return result; 
};

Grammar* getGrammarForTokenDef(std::vector<Grammar*> grammarList, TokenDef tokenDef)
{
    for(int i = 0; i < grammarList.size(); i++)
    {
        if(grammarList[i]->tokenDef == tokenDef)
        {
            return grammarList[i];
        }
    }
    return nullptr;
}