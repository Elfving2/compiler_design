# C+-

# How to run the project
1. make 
2. Run the compiler with a valid test file: ./compiler test_files/valid/<TEST_FILE>.cpm
3. Compile the generated program: make program 
4. Execute the generated program: ./execution/output

# Additional Features
Syntax Tree (AST)
make tree - The generated syntax tree can be found in the syntax_analysis folder.

Control-Flow Graph (CFG)
make cfg - To visualize the generated Control-Flow Graph.



LARL(1)

## Lexical Analysis 
### Lexer
Lexer defines which patterns of characters are recognized by the language. These patterns can represent things such as numbers, identifiers, keywords, operators and symbols. When the lexer recognizes one of these patterns in the source code it converts it into a token. If not recognized error is displayed. Tokens are then passed to the parser/Flex. The grammer for the language can be found in syntax_analysis/grammar.g file and the lexer in lexical_analysis/lexer.flex file.
Here are some examples of tokens.
if -> IF
123 -> INT
123.5 -> FLOAT

## Syntax Analysis
### Flex
The parser receives the tokens produced by the lexer and checks whether they are arranged according to the grammar rules of the language. If the tokens follow the grammar, the parser then builds the Abstract Syntax Tree (AST). If the tokens do not follow the grammar, the parser reports a syntax error. The syntax tree can look like this
(INSERT IMAGE) OF TEST 4 AST. 

limitation of the parser, here i give an example of a limitation 

result = a + 2 parser sees expression = expression + INT, the parser sees this as correct. It dosent understand that a is not decleared or what type it is. That happens in the next stage 

## Sematic Analysis 
Semantic analysis is where we check if the logical rules of programing language (c+-). This can be for an example 

volatile result : int := 2
volatile result : int := 3

accourding to syntax analysis this is correct but when it goes through the semantic analysis it should give the error that result has already been created. 

ex 2:

Init(sz : int): int {
    size := sz
    number := int[20,7,12,18,2,11,6,9,19,5]
    return 0
}

Init("test");

This is also incorrect but the syntax analysis will se this as correct even though the type is wrong, but the semantic analysis should find the error 


Names / Symbol Table
* duplicate declarations
* undeclared identifiers
* scope
* classes/methods exist
│
Types
* variable initialization
* assignment
* arithmetic operators
* boolean operators
* comparison operators
* equality operators
│
Control Flow
* if condition
* for condition
* break
* continue
* return
│
Methods
* method exists
* argument count
* argument types
* return type
│
Arrays
* array index = int
* target is array
* element types
* .length only on arrays
│
Classes
* class exists
* member exists
* correct object type
* chained calls type-check



# Intermediate represenatation 
Intermediate Representation (IR) is an intermediate form of a program generated from its Abstract Syntax Tree (AST). Its purpose is to simplify the program before code generation. Complex expressions are divided into simple instructions called three-address code (TAC), which are grouped into basic blocks. These blocks are connected in a control-flow graph (CFG), showing how execution moves through conditions and loops. In our project, IR is used to generate C++ or assembly code, and the CFG can be exported as a .dot file for visualization

The next stage begins when main.cc calls ir.generate(root). The implementation in intermediate_representation/IR.cpp translates the AST into three-address code (TAC). The function expression() handles calculations and creates temporary variables, while statement() handles assignments, conditions, loops, and return statements. The instructions are grouped into basic blocks, which are connected through jumps and conditional branches to form a control-flow graph (CFG). Calling ir.generateCFG() exports this graph to intermediate_representation/cfg.dot


# Code generation 

Code generation starts when main.cc calls generator.generateCode(ir, assembly). The implementation in code_generation/codeGen.cpp traverses each function’s CFG from its entry block and avoids generating the same block more than once. The function instruction() translates TAC instructions into C++ statements, preserving control flow through labels and jumps. When --asm is enabled, addition, subtraction, multiplication, and division are translated into inline x86-64 assembly. The generated source is saved in code_generation/codeGenOut.cpp


# Compilation and Execution

Finally, make program uses g++ to compile the generated C++ source into the executable execution/output. Running ./execution/output executes the translated C+- program and produces its output. The compiler and the generated program therefore have separate roles: ./compiler translates the source code, while ./execution/output runs the resulting program. 

### Improvments that can be made 

1. Only support single line comment
2. 