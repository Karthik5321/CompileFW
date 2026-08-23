#pragma once

#include "Tokens.h"
#include <regex>
class Token{
    public:
        TokenDef type;
        std::string value;
        Token() {};
        Token(TokenDef type, std::string value) : type(type) {
            this->value = value;
          
        };
};
enum class LexOutput{
    MATCHED_REPEAT_INPUT,
    SKIPPED
};
class Lex{
    public:
        Token* currentToken = nullptr;
        Token token;
        std::string buffer = "";
        bool isMatching = false;
        TokenDef commentingToken;
        bool isCommenting = false;
        LexOutput match(char input)
        {
            if(isCommenting){
                std::string testStr = buffer + input;
                if(std::regex_match(testStr, commentingToken.compiledRegex)){
                    buffer = "";
                    isMatching = false;
                    isCommenting = false;
                    if(currentToken != nullptr){
                        delete currentToken;
                        currentToken = nullptr;
                    }
                    return LexOutput::SKIPPED;
                }
                buffer += input;
                return LexOutput::SKIPPED;
            }
            bool anyMatch = false;
            std::string testStr = buffer + input;
            
            for(int i = 0; i < tokens.size(); i++){
                if(tokens[i].isComment && testStr.find(tokens[i].start) == 0){
                    buffer = "";
                    isMatching = false;
                    buffer = testStr;    
                    if(currentToken != nullptr){
                        delete currentToken;
                        currentToken = nullptr;
                    }
                    isCommenting = true;
                    commentingToken = tokens[i];
                    return LexOutput::SKIPPED;
                }
                if(std::regex_match(testStr, tokens[i].compiledRegex)){
                    if(tokens[i].isSkip){
                        buffer = "";
                        isMatching = false;   
                        if(currentToken != nullptr){
                            delete currentToken;
                            currentToken = nullptr;
                        }
                        
                        return LexOutput::SKIPPED;
                    }
                    
                    if(anyMatch && currentToken != nullptr && tokens[i].priorty > currentToken->type.priorty){
                        continue;
                    }
                    isMatching = true;
                    anyMatch = true;
                    currentToken = new Token(tokens[i], buffer + input);
                }
            }
            if(!anyMatch && isMatching){
                buffer = "";
                isMatching = false;
                return LexOutput::MATCHED_REPEAT_INPUT;
            }
            buffer += input;
        }
        std::vector<Token> tokenize(const std::string& input){
            std::vector<Token> result = {};
            int index = 0;
            while (index < input.length())
            {
                char c = input[index];
                LexOutput output = match(c);
                if(output == LexOutput::MATCHED_REPEAT_INPUT){
                    result.push_back(*currentToken);
                    delete currentToken;
                    currentToken = nullptr;
                    index--;
                }
                index++;
            }
            
            if(currentToken != nullptr){
                result.push_back(*currentToken);
                delete currentToken;
                currentToken = nullptr;
            }
            return result;
        }
        
        ~Lex(){
            delete currentToken;
        }
   
        
};