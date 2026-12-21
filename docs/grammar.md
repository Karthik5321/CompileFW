# Basic Language

## Types

- Integer \- \d+
- String \- ".*"
- Boolean \- true,false
- Float \- \d+.\d+
- Array \- [value separated by comma]

## Operators

- Arthmetic
    - \+ Addition
    - \- Subtraction
    - \* Multiplication
    - \/ Division
    - \% Modulus
- Logical
    - and Logical And
    - or Logical Or
    - xor Logical Exclusive Or
    - not Logical Not
- Bitwise
    - \& And
    - \| Or
    - \^ XOR
    - \~ Not
    - \<< Left shift
    - \>> Right shift
- Conditional
    - == Equal to
    - != Not equal to
    - \> Greater than
    - < Less than
    - \>= Greater than or equal to
    - <= Less than or equal to
- Assignment
    - \= Assignment
    - += Addition assignment
    - -= Subtraction assignment
    - *= Multiplication assignment
    - /= Division assignment
    - %= Modulus assignment
    - &= And assignment
    - \|= Or assignment
    - \^= XOR assignment
    - \~= Not assignment
    - \<<= Left shift
    - \>>= Right shift

### Operator precedence

- Level 0
    - ()
- Level 1
    - /
    - \*
- Level 2
    - +, -
- Level 3
    - \&, \|, \^, ~
- Level 4
    - \<<, \>>
- Level 5
    - \=, +=, -=, *=, /=, %=, &=, \|=, \^=, \<<=, \>>=
- Level 6
    - ==, !=, >, <, >=, <=
- Level 7
    - and, or, xor, not

## Statements

- Display Statement
   > `Print(args:Any)`

- User Input Statement
   > `Input(String)` returns the input

- assignment Statement
   > `variable assignment_operator experience_stmt`

- Conditional Statement
   > `If(codition){stmt}`

   > `If(condition){stmt} else {stmt}`

   > `If(condition){stmt} elif (condition) {stmt} else {stmt}`

- Loop Statement
    > `While(condition){stmt}`

    > `for(assignment;condition;experience_stmt){stmt}`

- Function Defination
    > `func function_name(parameter_list){stmt}`

- Function Call
    > `function_name(parameter_list)`

- experience statement
    > `operand operator operand`

- array access
    > `array_name[index]`


## Grammar(With Left Recursion)

    > <Program> ::= <Statements> EOF

    > <Statements> ::= <Statements> <Statement> | ε

    > <Statement> ::= <If_Statement> | <While_Statement> | <Function_Definition> | <Block> | <Simple_Statement> ";"

    > <Simple_Statement> ::= <Assignment> | <Output_Statement> | <Return_Statement> | "break" | "continue" | <Expression>

    > <Block> ::= "{" <Statements> "}"

    > <If_Statement> ::= "if" "(" <Expression> ")" <Block> <Elif_List> <Else_Part>

    > <Elif_List> ::= <Elif_List> "elif" "(" <Expression> ")" <Block> | ε

    > <Else_Part> ::= "else" <Block> | ε

    > <While_Statement> ::= "while" "(" <Expression> ")" <Block>

    > <Function_Definition> ::= "func" <Identifier> "(" <Opt_Parameters> ")" <Block>

    > <Opt_Parameters> ::= <Parameters> | ε

    > <Parameters> ::= <Parameters> "," <Identifier> | <Identifier>

    > <Return_Statement> ::= "return" <Opt_Expression>

    > <Opt_Expression> ::= <Expression> | ε

    > <Output_Statement> ::= "print" "(" <Opt_Arguments> ")"

    > <Assignment> ::= <Postfix> <Assign_Op> <Expression>

    > <Assign_Op> ::= "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>="

    > <Expression> ::= <Logical_Or>

    > <Logical_Or> ::= <Logical_Or> "or" <Logical_And> | <Logical_And>

    > <Logical_And> ::= <Logical_And> "and" <Logical_Not> | <Logical_Not>

    > <Logical_Not> ::= "not" <Logical_Not> | <Comparison>

    > <Comparison> ::= <Comparison> <Comp_Op> <Bit_Or> | <Bit_Or>

    > <Comp_Op> ::= "<" | ">" | "<=" | ">=" | "==" | "!="

    > <Bit_Or> ::= <Bit_Or> "|" <Bit_Xor> | <Bit_Xor>

    > <Bit_Xor> ::= <Bit_Xor> "^" <Bit_And> | <Bit_And>

    > <Bit_And> ::= <Bit_And> "&" <Shift> | <Shift>

    > <Shift> ::= <Shift> "<<" <Additive> | <Shift> ">>" <Additive> | <Additive>

    > <Additive> ::= <Additive> "+" <Term> | <Additive> "-" <Term> | <Term>

    > <Term> ::= <Term> "*" <Unary> | <Term> "/" <Unary> | <Term> "%" <Unary> | <Unary>

    > <Unary> ::= "-" <Unary> | "+" <Unary> | "~" <Unary> | <Postfix>

    > <Postfix> ::= <Indexed> | <Atom>

    > <Indexed> ::= <Indexed> <Indexing> | <Indexable>

    > <Indexable> ::= <Call> | <Identifier> | <Array> | <String>

    > <Call> ::= <Identifier> "(" <Opt_Arguments> ")"

    > <Indexing> ::= "[" <Expression> "]"

    > <Atom> ::= <Integer> | <Float> | <Boolean> | <Input_Expr> | "(" <Expression> ")"

    > <Array> ::= "[" <Opt_Arguments> "]"

    > <Opt_Arguments> ::= <Arguments> | ε

    > <Arguments> ::= <Arguments> "," <Expression> | <Expression>

    > <Input_Expr> ::= "input" "(" <Opt_String> ")"

    > <Opt_String> ::= <String> | ε

    > <Boolean> ::= "True" | "False"

    > <Integer> ::= Token[Integer]

    > <Float> ::= Token[Float]

    > <String> ::= Token[String]

    > <Identifier> ::= Token[Identifier]

## EBNF Grammar

    > Program = { Statement } EOF ;

    > Statement = If_Statement | While_Statement | Function_Definition | Block | Simple_Statement ";" ;

    > Simple_Statement = Assignment | Output_Statement | Return_Statement | "break" | "continue" | Expression ;

    > Block = "{" { Statement } "}" ;

    > If_Statement = "if" "(" Expression ")" Block { "elif" "(" Expression ")" Block } [ "else" Block ] ;

    > While_Statement = "while" "(" Expression ")" Block ;

    > Function_Definition = "func" Identifier "(" [ Parameters ] ")" Block ;

    > Parameters = Identifier { "," Identifier } ;

    > Return_Statement = "return" [ Expression ] ;

    > Output_Statement = "print" "(" [ Arguments ] ")" ;

    > Assignment = Postfix Assign_Op Expression ;

    > Assign_Op = "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>=" ;

    > Expression = Logical_Or ;

    > Logical_Or = Logical_And { "or" Logical_And } ;

    > Logical_And = Logical_Not { "and" Logical_Not } ;

    > Logical_Not = "not" Logical_Not | Comparison ;

    > Comparison = Bit_Or { Comp_Op Bit_Or } ;

    > Comp_Op = "<" | ">" | "<=" | ">=" | "==" | "!=" ;

    > Bit_Or = Bit_Xor { "|" Bit_Xor } ;

    > Bit_Xor = Bit_And { "^" Bit_And } ;

    > Bit_And = Shift { "&" Shift } ;

    > Shift = Additive { ( "<<" | ">>" ) Additive } ;

    > Additive = Term { ( "+" | "-" ) Term } ;

    > Term = Unary { ( "*" | "/" | "%" ) Unary } ;

    > Unary = ( "-" | "+" | "~" ) Unary | Postfix ;

    > Postfix = Indexable { Indexing } | Atom ;

    > Indexable = Call | Identifier | Array | String ;

    > Call = Identifier "(" [ Arguments ] ")" ;

    > Indexing = "[" Expression "]" ;

    > Atom = Integer | Float | Boolean | Input_Expr | "(" Expression ")" ;

    > Array = "[" [ Arguments ] "]" ;

    > Arguments = Expression { "," Expression } ;

    > Input_Expr = "input" "(" [ String ] ")" ;

    > Boolean = "True" | "False" ;

    > Integer = Token[Integer] ;

    > Float = Token[Float] ;

    > String = Token[String] ;

    > Identifier = Token[Identifier] ;





