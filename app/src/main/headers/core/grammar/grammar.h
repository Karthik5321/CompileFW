#pragma once
#include<stdexcept>
#include<string>
#include<unordered_map>
#include<vector>
#include<set>

using SymbolID = int;
using TokenID = int;
class TokenDefition
{
    public:
        TokenID id;
        std::string name;
        std::string regex;
        bool isSeparator;
        int priority;
        bool needToSkip;
        bool isEOF;
        TokenDefition() : id(-1), isSeparator(false), priority(0), needToSkip(false), isEOF(false) {}
        TokenDefition(TokenID id, std::string name, bool isEOF)
        {
            this->id = id;
            this->name = name;
            this->isSeparator = false;
            this->priority = 0;
            this->needToSkip = false;
            this->isEOF = isEOF;
        }
        TokenDefition(TokenID id, std::string name,std::string regex, bool isSeparator, int priority, bool needToSkip)
        {
            this->id = id;
            this->name = name;
            this->regex = regex;
            this->isSeparator = isSeparator;
            this->priority = priority;
            this->needToSkip = needToSkip;
            this->isEOF = false;
        }

};

class Symbol{
    public:
    SymbolID symbolID;
    std::string symbolName;
    bool isTerminal;
    TokenID tokenID;
    Symbol(SymbolID symbolID, std::string symbolName)
    {
        this->symbolID = symbolID;
        this->symbolName = symbolName;
        this->isTerminal = false;
        this->tokenID = -1;
    }
    Symbol(SymbolID symbolID, std::string symbol, bool isTerminal, TokenID token)
    {
        this->symbolID = symbolID;
        this->symbolName = symbol;
        this->isTerminal = isTerminal;
        this->tokenID = token;
    }

};

class Rules{
    public:
    int id; // SymbolID of the left-hand side
    std::vector<SymbolID> symbols; // SymbolIDs of the right-hand side, empty for epsilon
};

class Grammar{
    public:
    std::vector<Symbol> symbols;
    std::vector<Rules> rules;
    std::vector<TokenDefition> tokenDef;
    std::vector<int> startSymbol;
    static constexpr SymbolID END_SYM = 0;
    static constexpr TokenID END_TOKEN = 0;
    Grammar(){
        tokenDef.push_back(TokenDefition(END_TOKEN,"$",true));
        symbols.push_back(Symbol(END_SYM,"$",true,END_TOKEN));

    }

    void addSymbol(const Symbol& symbol)
    {
        if(getSymbol(symbol.symbolID) != nullptr)
        {
            throw std::invalid_argument("Duplicate symbol id: " + std::to_string(symbol.symbolID));
        }
        symbols.push_back(symbol);
    }

    void addTokenDefition(const TokenDefition& token)
    {
        if(getTokenDefition(token.id) != nullptr)
        {
            throw std::invalid_argument("Duplicate token id: " + std::to_string(token.id));
        }
        tokenDef.push_back(token);
    }

    // A symbol can have several rules, one per alternative.
    // Symbols must be added before the rules that use them. Throws
    // std::invalid_argument if the left-hand side is unknown or a terminal,
    // if a right-hand side symbol is unknown, or if $ is used in a rule.
    void addRule(const Rules& rule)
    {
        const Symbol* lhs = getSymbol(rule.id);
        if(lhs == nullptr)
        {
            throw std::invalid_argument("Rule left-hand side is not a known symbol: " + std::to_string(rule.id));
        }
        if(lhs->isTerminal)
        {
            throw std::invalid_argument("Rule left-hand side must be a non-terminal: " + lhs->symbolName);
        }
        for(SymbolID sym : rule.symbols)
        {
            if(sym == END_SYM)
            {
                throw std::invalid_argument("$ cannot appear in a rule's right-hand side (rule for " + lhs->symbolName + ")");
            }
            if(getSymbol(sym) == nullptr)
            {
                throw std::invalid_argument("Rule for " + lhs->symbolName + " uses an unknown symbol: " + std::to_string(sym));
            }
        }
        rules.push_back(rule);
    }

    // Throws std::invalid_argument if the symbol is unknown or a terminal.
    void addStartSymbol(SymbolID symbolID)
    {
        const Symbol* symbol = getSymbol(symbolID);
        if(symbol == nullptr)
        {
            throw std::invalid_argument("Start symbol is not a known symbol: " + std::to_string(symbolID));
        }
        if(symbol->isTerminal)
        {
            throw std::invalid_argument("Start symbol must be a non-terminal: " + symbol->symbolName);
        }
        startSymbol.push_back(symbolID);
    }

    // Returns the start symbol ids in insertion order, empty if none were added.
    const std::vector<SymbolID>& getStartSymbol() const
    {
        return startSymbol;
    }

    // Returns nullptr if not found. The pointer is invalidated by addSymbol.
    const Symbol* getSymbol(SymbolID symbolID) const
    {
        for(const Symbol& symbol : symbols)
        {
            if(symbol.symbolID == symbolID)
            {
                return &symbol;
            }
        }
        return nullptr;
    }

    // Returns every rule whose left-hand side is symbolID, in insertion order.
    std::vector<Rules> getRules(SymbolID symbolID) const
    {
        std::vector<Rules> result;
        for(const Rules& rule : rules)
        {
            if(rule.id == symbolID)
            {
                result.push_back(rule);
            }
        }
        return result;
    }

    // Returns nullptr if not found. The pointer is invalidated by addTokenDefition.
    const TokenDefition* getTokenDefition(TokenID tokenID) const
    {
        for(const TokenDefition& token : tokenDef)
        {
            if(token.id == tokenID)
            {
                return &token;
            }
        }
        return nullptr;
    }

    const std::vector<Symbol>* getSymbol() const
    {
        return &this->symbols;
    }

};


class GrammarAnalysis
{
    public:
       Grammar g;
       // Keyed by SymbolID, so ids don't need to be contiguous.
       std::unordered_map<SymbolID, bool> nullable;
       std::unordered_map<SymbolID,std::set<SymbolID>> first;
       std::unordered_map<SymbolID,std::set<SymbolID>> follow;

       // Computes nullable, FIRST and FOLLOW right away, so they are always ready.
       explicit GrammarAnalysis(const Grammar& g) : g(g)
       {
           computeNull();
           computeFirst();
           computeFollow();
       }

       // A symbol is nullable if it has a rule whose right-hand side is empty,
       // or whose right-hand side symbols are all nullable. Repeats passes over
       // the rules until nothing changes. Terminals are never nullable.
       void computeNull()
       {
           nullable.clear();
           for(const Symbol& symbol : g.symbols)
           {
               nullable[symbol.symbolID] = false;
           }

           bool changed = true;
           while(changed)
           {
               changed = false;
               for(const Rules& rule : g.rules)
               {
                   if(isNullable(rule.id))
                   {
                       continue;
                   }

                   bool allNullable = true; // stays true for an empty (epsilon) rule
                   for(SymbolID sym : rule.symbols)
                   {
                       if(!isNullable(sym))
                       {
                           allNullable = false;
                           break;
                       }
                   }
                   if(allNullable)
                   {
                       nullable[rule.id] = true;
                       changed = true;
                   }
               }
           }
       }

       // Adds every element of src to dst. Returns true if dst grew.
       static bool addAll(std::set<SymbolID>& dst, const std::set<SymbolID>& src)
       {
          if(&dst == &src)
          {
              return false; // A -> A ...: adding a set to itself never adds anything
          }
          size_t before = dst.size();
          dst.insert(src.begin(), src.end());
          return dst.size() != before;
       }

       // Returns false for unknown symbols or if computeNull hasn't been run.
       bool isNullable(SymbolID symbolID) const
       {
           auto it = nullable.find(symbolID);
           return it != nullable.end() && it->second;
       }

       void computeFirst()
       {
            first.clear();
            for(const auto& sym : g.symbols)
            {
                first[sym.symbolID] = std::set<SymbolID>();
                if(sym.isTerminal)
                {
                    first[sym.symbolID].insert(sym.symbolID);
                }
            }
            bool changed = true;
            while(changed)
            {
                changed = false;
                for(const auto& rule : g.rules)
                {
                    for(SymbolID sym : rule.symbols)
                    {
                        if(addAll(first[rule.id], first[sym]))
                        {
                            changed = true;
                        }
                        if(!isNullable(sym))
                        {
                            break;
                        }
                    }
                }
             }
       }

        // FIRST of seq[from..]. allNullable is true if the whole slice can vanish
        // (an empty slice counts as nullable).
        std::set<SymbolID> firstOfSeq(const std::vector<SymbolID>& seq, size_t from, bool& allNullable) const
        {
            std::set<SymbolID> result;
            allNullable = true;
            for(size_t i = from; i < seq.size(); i++)
            {
                const std::set<SymbolID>& f = first.at(seq[i]);
                result.insert(f.begin(), f.end());
                if(!isNullable(seq[i]))
                {
                    allNullable = false;
                    break;
                }
            }
            return result;
        }

        // FOLLOW(B): terminals that can appear right after B. $ is added to
        // each start symbol; then for every X -> a B b, FIRST(b) goes into
        // FOLLOW(B), and FOLLOW(X) too when b is nullable or empty. Repeats
        // passes until nothing changes. Only non-terminals get a FOLLOW set.
        void computeFollow()
        {
            follow.clear();
            for(const auto& sym : g.symbols)
            {
                if(!sym.isTerminal)
                {
                    follow[sym.symbolID] = std::set<SymbolID>();
                }
            }
            for(SymbolID start : g.getStartSymbol())
            {
                follow[start].insert(Grammar::END_SYM);
            }

            bool isChanged = true;
            while(isChanged)
            {
                isChanged = false;
                for(const auto& rule : g.rules)
                {
                    for(size_t i = 0; i < rule.symbols.size(); i++)
                    {
                        SymbolID B = rule.symbols[i];
                        if(g.getSymbol(B)->isTerminal)
                        {
                            continue;
                        }
                        bool isNullableRest;
                        std::set<SymbolID> firstRest = firstOfSeq(rule.symbols, i + 1, isNullableRest);
                        if(addAll(follow[B], firstRest))
                        {
                            isChanged = true;
                        }
                        if(isNullableRest && addAll(follow[B], follow[rule.id]))
                        {
                            isChanged = true;
                        }
                    }
                }
            }
        }

};

