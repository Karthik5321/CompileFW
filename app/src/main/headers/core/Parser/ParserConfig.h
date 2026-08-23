#pragma once

enum class ParserType{
    LR,
    LALR
};

class ParserConfig
{
    private:
        ParserType parserType;
        int lookahead;
    public:
        ParserConfig() {}
        ParserConfig(ParserType parserType, int lookahead) : parserType(parserType), lookahead(lookahead) {}
        ParserType getParserType() {
            return parserType;
        }

        int getLookahead() {
            return lookahead;
        }

        void setParserType(ParserType parserType) {
            this->parserType = parserType;
        }

        void setLookahead(int lookahead) {
            this->lookahead = lookahead;
        }
};