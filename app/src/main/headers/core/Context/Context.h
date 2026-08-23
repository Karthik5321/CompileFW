#pragma once
#include "core/Grammar/Grammar.h"
#include "core/Lex/Lex.h"
#include <vector>
class Context
{
    private:
        std::vector<Grammar*> grammars = {&END_SYMBOL};
        std::vector<Grammar*> tokens;
        std::vector<TokenDef*> tokenDefs;
        int nextGrammarCode = Grammar::MIN_USER_CODE;
        bool canGenerateParseTable = true;
        std::string parseTableFilePath = "";
        Grammar* startGrammar;
    public:
        std::vector<Grammar*> getGrammars(){
            return grammars;
        }
        std::vector<Grammar*> getTokens(){
            return tokens;
        }
        std::vector<TokenDef*> getTokenDefs(){
            return tokenDefs;
        }
        void addGrammar(Grammar* grammar){
            grammars.push_back(grammar);
            nextGrammarCode = std::max(nextGrammarCode, grammar->code + 1);
        }
        void addToken(Grammar* token){
            tokens.push_back(token);
            nextGrammarCode = std::max(nextGrammarCode, token->code + 1);
        }
        void addTokenDef(TokenDef* tokenDef){
            tokenDefs.push_back(tokenDef);
        }
        void setGrammars(std::vector<Grammar*> grammars){
            this->grammars = {&END_SYMBOL};
            this->grammars.insert(this->grammars.end(), grammars.begin(), grammars.end());
            nextGrammarCode = Grammar::MIN_USER_CODE;
            for(Grammar* grammar : grammars){
                nextGrammarCode = std::max(nextGrammarCode, grammar->code + 1);
            }
            
        }
        void setTokens(std::vector<Grammar*> tokens){
            this->tokens = tokens;
            nextGrammarCode = Grammar::MIN_USER_CODE;
            for(Grammar* token : tokens){
                nextGrammarCode = std::max(nextGrammarCode, token->code + 1);
            }
        }
        void setTokenDefs(std::vector<TokenDef*> tokenDefs){
            this->tokenDefs = tokenDefs;
        }
        void setStartGrammar(Grammar* startGrammar){
            this->startGrammar = startGrammar;
            nextGrammarCode = std::max(nextGrammarCode, startGrammar->code + 1);
        }
        Grammar* getStartGrammar(){
            return startGrammar;
        }
        // Hands out a code guaranteed not to collide with any grammar/token
        // the context already knows about. Use this for Grammar objects the
        // framework synthesizes internally (e.g. LALR's temporary lookahead
        // grammar) instead of a hardcoded constant, since Grammar::operator==
        // compares by code and a collision would corrupt code-keyed lookups
        // like the visited-sets in First_Helper/Follow_Helper.
        int allocateGrammarCode(){
            return nextGrammarCode++;
        }
        bool getCanGenerateParseTable(){
            return canGenerateParseTable;
        }
        void setCanGenerateParseTable(bool canGenerateParseTable){
            this->canGenerateParseTable = canGenerateParseTable;
        }
        std::string getParseTableFilePath(){
            return parseTableFilePath;
        }
        void setParseTableFilePath(std::string parseTableFilePath){
            this->parseTableFilePath = parseTableFilePath;
        }

};