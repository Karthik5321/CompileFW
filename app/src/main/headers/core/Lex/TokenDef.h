#pragma once
#include<string>
#include<regex>

class TokenDef{
    public:
        std::string name;
        std::string regex;
        std::string start;
        bool isComment = false;
        int priorty;
        bool isSkip = false;
        std::regex compiledRegex;
        TokenDef() : name(""), start(""), regex(""), priorty(0) {}
        TokenDef(std::string name,std::string regex,int priorty){
            this->name=name;
            this->regex=regex;
            this->compiledRegex = std::regex(regex);
            this->priorty=priorty;
        }
        TokenDef(std::string name,std::string regex,int priorty,bool isSkip){
            this->name=name;
            this->regex=regex;
            this->compiledRegex = std::regex(regex);
            this->priorty=priorty;
            this->isSkip=isSkip;
        }
        TokenDef(std::string name,std::string start,std::string regex,int priorty,bool comment){
            this->name=name;
            this->regex=regex;
            this->compiledRegex = std::regex(regex);
            this->start=start;
            this->priorty=priorty;
            this->isComment=comment;
        }
        bool operator==(const TokenDef& other) const {
            return name == other.name && regex == other.regex && start == other.start && priorty == other.priorty && isComment == other.isComment && isSkip == other.isSkip;
        }

};
