#pragma once
#include "core/Grammar/Grammar.h"
#include<vector>
#include<map>
#include<string>
#include "core/Type/UniqueList.h"
#include "core/Parser/Parser.h"
#include "core/Type/AST/AST.h"
#include "core/Parser/BottomUp/AugmentedGrammar.h"
#include "core/Context/Context.h"
#include "core/Parser/BottomUp/State.h"
#include "core/Type/Stack.h"
#include "core/Parser/Action.h"


class SHIFT : public Action
{
    public:
    int stateIndex;
    SHIFT(int stateIndex) : Action(), stateIndex(stateIndex) {}
    ActionType getType() override {
        return ActionType::SHIFT;
    }
    int process(Stack<StackValue>* stack,std::vector<std::vector<Action*>>* parseTable,std::vector<Grammar*>* columns) override
    {
        stack->push(StackValue(stateIndex));
        return 0;
    }
};
class REDUCE : public Action
{
    public:
    Grammar* grammar;
    int ruleIndex;
    REDUCE(Grammar* grammar, int ruleIndex) : Action(), grammar(grammar), ruleIndex(ruleIndex) {}
    int process(Stack<StackValue>* stack,std::vector<std::vector<Action*>>* parseTable,std::vector<Grammar*>* columns) override
    {
        for(int i = 0;i < grammar->rules[ruleIndex].size()-1;i++)
        {
            stack->pop();
            stack->pop();
        }
        stack->pop();
        int stateIndex = stack->peek().getState();
        stack->push(StackValue(grammar));
        return (*parseTable)[stateIndex][std::find(columns->begin(), columns->end(), grammar) - columns->begin()]->process(stack,parseTable,columns);

    }
    ActionType getType() override {
        return ActionType::REDUCE;
    }
};
class ACCEPT : public Action
{
    public:
    ActionType getType() override {
        return ActionType::ACCEPT;
    }
    int process(Stack<StackValue>* stack,std::vector<std::vector<Action*>>* parseTable,std::vector<Grammar*>* columns) override
    {
        return 1;
    }
};
class LR : public Parser
{
    public:
    std::vector<std::vector<Action*>> parseTable;
    std::vector<State> states;
    std::vector<Grammar*> columns;
    std::vector<Grammar*> rootAST;
    Stack<StackValue> stack = Stack<StackValue>();
    bool isAccepted = false;
    LR() : Parser() {
        stack.push(StackValue(0));
    }
    AST* parse(Token* token) override
    {
        Grammar* tokenGrammar = getGrammarForTokenDef(columns, token->type);
        if(parseTable.empty())
        {
            throw std::runtime_error("Parse table is empty");
        }
        if(tokenGrammar == nullptr)
        {
            throw std::runtime_error("Token grammar is null");
        }
        if(isAccepted)
        {
            throw std::runtime_error("Parsing has already been accepted");
        }
        if(stack.isEmpty())
        {
            throw std::runtime_error("Stack is empty");
        }
       
        StackValue top = stack.peek();
        if(top.getType() == ValueType::STATE)
        {
                int stateIndex = top.getState();
                if(stateIndex >= parseTable.size())
                {
                    throw std::runtime_error("State index out of bounds");
                }
                int columnIndex = -1;
                for(int i = 0;i < columns.size();i++)
                {
                    if(*columns[i] == *tokenGrammar)
                    {
                        columnIndex = i;
                        break;
                    }
                }
                if(columnIndex == -1)
                {
                    throw std::runtime_error("Column index not found for token grammar");
                }
                Action* action = parseTable[stateIndex][columnIndex];
                if(action == nullptr)
                {
                    throw std::runtime_error("No action found for state and column");
                }
                stack.push(StackValue(columnIndex));
                int status = action->process(&stack,&parseTable,&columns);
                if(status == 1)
                {
                    isAccepted = true;
                    return new AST();
                }
                else if(status == 0)
                {
                    return nullptr;
                }
                else
                {
                    throw std::runtime_error("Invalid action status");
                }
        }
        else 
        {
            throw std::runtime_error("Top of stack is not a state");
        }
        return nullptr;
        
    }
    
    void move(Context context,State state)
    {
        int currentStateIndex = -1;
        for(int j = 0;j < states.size();j++)
        {
            if(states[j].isEqual(&state))
            {
                currentStateIndex = j;
                break;
            }
        }
        if(currentStateIndex == -1)
        {
            throw std::runtime_error("State not found");
        }

        std::vector<State> stateList;
        for(int i = 0;i < columns.size();i++)
        {
            UniqueList<AugmentedGrammar> augmentedGrammars;
            for(int j = 0;j < state.augmentedGrammars.size();j++)
            {
                Grammar* itemGrammar = state.augmentedGrammars[j].grammar;
                int ruleIndex = state.augmentedGrammars[j].ruleIndex;
                int dotIndex = state.augmentedGrammars[j].dotIndex;
                if(dotIndex < itemGrammar->rules[ruleIndex].size())
                {
                    if(*(itemGrammar->rules[ruleIndex][dotIndex]) == *columns[i])
                    {
                        if(dotIndex < itemGrammar->rules[ruleIndex].size() - 1 && itemGrammar->rules[ruleIndex][dotIndex+1]->type == GrammarType::EPSILON)
                        {
                            dotIndex++;
                        }
                        AugmentedGrammar augmentedGrammar(itemGrammar,ruleIndex,dotIndex + 1,state.augmentedGrammars[j].lookahead);
                        UniqueList<std::vector<Grammar*>> lookahead = getlookahead(context,&augmentedGrammar,nullptr);
                        augmentedGrammar.lookahead = lookahead;
                        UniqueList<AugmentedGrammar> closureSet = closure(context,&augmentedGrammar,UniqueList<AugmentedGrammar>());
                        augmentedGrammars.insert(augmentedGrammar);
                        augmentedGrammars.extend(closureSet);
                    }
                }
            }
            if(augmentedGrammars.empty())
            {
                continue;
            }
            State newState(augmentedGrammars);

            int nextStateIndex = -1;
            for(int j = 0;j < states.size();j++)
            {
                if(states[j].isEqual(&newState))
                {
                    nextStateIndex = j;
                    break;
                }
            }
            if(nextStateIndex == -1)
            {
                states.push_back(newState);
                nextStateIndex = states.size() - 1;
                stateList.push_back(newState);
                parseTable.push_back(std::vector<Action*>(columns.size(),nullptr));
            }
            if(parseTable[currentStateIndex][i] != nullptr)
            {
                throw std::runtime_error("Parse table conflict");
            }
            parseTable[currentStateIndex][i] = new SHIFT(nextStateIndex);
        }

        // Completed items (dot at the end of a rule): emit REDUCE for each
        // lookahead terminal, or ACCEPT when the start symbol's own rule is
        // fully reduced with $ in its lookahead.
        for(int j = 0;j < state.augmentedGrammars.size();j++)
        {
            Grammar* itemGrammar = state.augmentedGrammars[j].grammar;
            int ruleIndex = state.augmentedGrammars[j].ruleIndex;
            int dotIndex = state.augmentedGrammars[j].dotIndex;
            if(dotIndex != itemGrammar->rules[ruleIndex].size())
            {
                continue;
            }
            const UniqueList<std::vector<Grammar*>>& itemLookahead = state.augmentedGrammars[j].lookahead;
            for(int k = 0;k < itemLookahead.size();k++)
            {
                const std::vector<Grammar*>& lookaheadSequence = itemLookahead[k];
                if(lookaheadSequence.empty())
                {
                    continue;
                }
                Grammar* terminal = lookaheadSequence[0];
                int columnIndex = -1;
                for(int c = 0;c < columns.size();c++)
                {
                    if(*columns[c] == *terminal)
                    {
                        columnIndex = c;
                        break;
                    }
                }
                if(columnIndex == -1)
                {
                    continue;
                }
                if(parseTable[currentStateIndex][columnIndex] != nullptr)
                {
                    throw std::runtime_error("Parse table conflict");
                }
                if(itemGrammar->isStartSymbol && itemGrammar->name == context.getStartGrammar()->name+"'" && terminal->type == GrammarType::END_SYMBOL)
                {
                    parseTable[currentStateIndex][columnIndex] = new ACCEPT();
                }
                else
                {
                    parseTable[currentStateIndex][columnIndex] = new REDUCE(itemGrammar, ruleIndex);
                }
            }
        }

        for(int i = 0; i < stateList.size(); i++)
        {
            move(context,stateList[i]);
        }
    }
    virtual void generateParseTable(Context context) {
        std::vector<Grammar*>  grammars = context.getGrammars();
        for(int i = 0;i < grammars.size();i++)
        {
            columns.push_back(grammars[i]);
        }
        bool hasEndSymbol = false;
        for(int i = 0;i < columns.size();i++)
        {
            if(columns[i]->type == GrammarType::END_SYMBOL)
            {
                hasEndSymbol = true;
                break;
            }
        }
        if(!hasEndSymbol)
        {
            columns.push_back(&END_SYMBOL);
        }

        // All start-symbol alternatives share a single initial state: their
        // kernel items (each with $ as lookahead, since nothing follows a
        // fully reduced start symbol) plus the closure of each are merged
        // into one item set, not one state per alternative.
        Grammar* startGrammar = context.getStartGrammar();
        UniqueList<AugmentedGrammar> items;
        Grammar* augmentedStartGrammar = new Grammar(context.allocateGrammarCode(), startGrammar->name + "'", GrammarType::NON_TERMINAL, std::vector<std::vector<Grammar*>>{std::vector<Grammar*>{startGrammar}});
        augmentedStartGrammar->setStartSymbol(true);
        for(int i = 0; i < augmentedStartGrammar->rules.size(); i++){
            UniqueList<std::vector<Grammar*>> lookahead;
            lookahead.insert(std::vector<Grammar*>{&END_SYMBOL});
            int dotIndex = 0;
            if(augmentedStartGrammar->rules[i][0]->type == GrammarType::EPSILON)
            {
                dotIndex = 1;
            }
            AugmentedGrammar augmentedGrammar(augmentedStartGrammar,i,dotIndex,lookahead);
            items.insert(augmentedGrammar);
            items.extend(closure(context,&augmentedGrammar,UniqueList<AugmentedGrammar>()));
        }
        State state(items);
        states.push_back(state);
        parseTable.push_back(std::vector<Action*>(columns.size(),nullptr));
        move(context,states[0]);
    }
    // Rule slots may hold a self-reference stub (a placeholder with the same
    // name but no rules of its own, used so a grammar can reference itself
    // while it is still being built) rather than the fully-defined symbol.
    // A stub marked `selfReference` refers to whichever grammar `parent` is
    // (the grammar whose own rule the stub was read from) — no scan needed.
    // Otherwise resolve by name against the authoritative grammar list before
    // trusting a symbol's own fields, the same way First_Helper/Follow_Helper do.
    Grammar* resolveGrammar(Context context, Grammar* symbol, Grammar* parent){
        if(symbol->selfReference){
            return parent;
        }
        for(Grammar* candidate : context.getGrammars()){
            if(candidate->type == symbol->type && candidate->name == symbol->name){
                return candidate;
            }
        }
        return symbol;
    }
    virtual UniqueList<AugmentedGrammar> closure(Context context,AugmentedGrammar* augmentedGrammar,UniqueList<AugmentedGrammar> result){
        std::vector<std::vector<Grammar*>> rules = augmentedGrammar->grammar->rules;
        int ruleIndex = augmentedGrammar->ruleIndex;
        int dotIndex = augmentedGrammar->dotIndex;
        if(dotIndex >= rules[ruleIndex].size()){
            return UniqueList<AugmentedGrammar>();
        }
        Grammar* nextGrammar = rules[ruleIndex][dotIndex];
        if(nextGrammar->type == GrammarType::NON_TERMINAL){
            Grammar* resolvedGrammar = resolveGrammar(context, nextGrammar, augmentedGrammar->grammar);
            std::vector<std::vector<Grammar*>> nextRules = resolvedGrammar->rules;
            for(int i = 0; i < nextRules.size(); i++){
                int nextDotIndex = 0;
                if(nextRules[i][0]->type == GrammarType::EPSILON){
                    nextDotIndex = 1;
                }
                AugmentedGrammar newAugmentedGrammar(resolvedGrammar,i,nextDotIndex,{});
                UniqueList<std::vector<Grammar*>> lookahead = getlookahead(context,&newAugmentedGrammar,augmentedGrammar);
                newAugmentedGrammar.lookahead = lookahead;
                if(result.find(newAugmentedGrammar) == UniqueList<AugmentedGrammar>::iterator(result.end()))
                {
                    result.insert(newAugmentedGrammar);
                    result.extend(closure(context,&newAugmentedGrammar,result));
                }
                
            }
        }
        return result;

    }
    virtual UniqueList<std::vector<Grammar*>> getlookahead(Context context,AugmentedGrammar* augmentedGrammar,AugmentedGrammar* parentAugmentedGrammar)
    {
        return FollowSet_K(context.getGrammars(), augmentedGrammar->grammar, 1);
    }
};