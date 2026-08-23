#this file for prototype methods
from enum import Enum
class GrammarType(Enum):
    TERMINAL = 1
    NON_TERMINAL = 2
    START_SYMBOL = 3
    EPSILON = 4

class Grammar:
    def __init__(self, name, type, production = []):
        self.name = name
        self.type = type
        self.production = production

def first_k(grammarList,gremmar,k):
    result = []
    for i in range(len(grammarList)):
        if grammarList[i].type == GrammarType.TERMINAL:
            result.append(grammarList[i])
    return result
