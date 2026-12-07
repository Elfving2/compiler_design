/* Skeleton and definitions for generating a LALR(1) parser in C++ */
%skeleton "lalr1.cc" 

%defines
%define parse.error verbose
%define api.value.type variant
%define api.token.constructor

/* Required code included before the parser definition begins */
%code requires{
  #include <string>
  #include "Node.h"
  #define USE_LEX_ONLY false //change this macro to true if you want to isolate the lexer from the parser.
}

/* Code included in the parser implementation file */
%code{
  #define YY_DECL yy::parser::symbol_type yylex()
  YY_DECL;
  
  Node* root;
  extern int yylineno;
}

/* Token definitions for the grammar */
/* Tokens represent the smallest units of the language, like operators and parentheses */

%token <std::string> PLUSOP MINUSOP MULTOP DIVOP POWER
%token <std::string> OR AND EXCLAMATION_MARK
%token <std::string> EQTO NEQ LE GE LT GT
%token <std::string> LP RP SLB SRB LCB RCB DOT COMMA COLON ASSIGN
%token <std::string> RETURN PRINT READ BREAK CONTINUE
%token <std::string> IF ELSE FOR MAIN CLASS LENGTH
%token <std::string> INT FLOAT TRUE FALSE
%token <std::string> ID
%token <std::string> INT_TYPE FLOAT_TYPE BOOLEAN_TYPE VOID_TYPE VOLATILE
%token <std::string> COMMENT
%token <std::string> NEWLINE

%token END 0 "end of file"

/*
  Set Non-terminals to type of Node *
  Node is the only type currently view Node.h, If we wanted to add new types we have future proofed it  
*/

%type <Node *> root
%type <Node *> compilation_unit
%type <Node *> top_vars
%type <Node *> after_top_vars
%type <Node *> classes_nonempty
%type <Node *> class_def
%type <Node *> class_body
%type <Node *> methods_only
%type <Node *> entry
%type <Node *> parameters_opt
%type <Node *> parameters
%type <Node *> var
%type <Node *> var_init_opt
%type <Node *> type
%type <Node *> base_type
%type <Node *> stmtBl
%type <Node *> statements
%type <Node *> statement
%type <Node *> if_stmt
%type <Node *> for_stmt
%type <Node *> for_init_opt
%type <Node *> for_condition_opt
%type <Node *> expression
%type <Node *> logical_or
%type <Node *> logical_and
%type <Node *> equality
%type <Node *> relational
%type <Node *> additive
%type <Node *> multiplicative
%type <Node *> power
%type <Node *> unary
%type <Node *> postfix
%type <Node *> primary
%type <Node *> arguments_opt
%type <Node *> arguments
%type <Node *> array_literal
%type <Node *> array_values

/* Dangling else: else belongs to the closest unmatched if. */
%precedence IFX
%precedence ELSE

%%


root:
      blank_lines compilation_unit END
      {
        $$ = $2;
        root = $2;
      }
    ;

compilation_unit:
      stmtBl blank_lines
      {
        $$ = $1;
      }
    | top_vars after_top_vars
      {
        if ($2 == nullptr || $2->children.empty()) {
          $$ = $1;
        } else {
          $$ = new Node("Program", "", yylineno);
          if ($1 != nullptr) {
            for (Node* child : $1->children) {
              $$->children.push_back(child);
            }
          }
          if ($2 != nullptr) {
            for (Node* child : $2->children) {
              $$->children.push_back(child);
            }
          }
        }
      }

      /* Complete program without global variables. */
    | classes_nonempty entry blank_lines
      {
        $$ = new Node("Program", "", yylineno);
        if ($1 != nullptr) {
          for (Node* child : $1->children) {
            $$->children.push_back(child);
          }
        }
        if ($2 != nullptr) $$->children.push_back($2);
      }

      /* Complete program containing only main. */
    | entry blank_lines
      {
        $$ = new Node("Program", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    ;

/*
  Global variables.
  makes it possible to create variables outside classes and functions 

*/
top_vars:
      var stmtEnd blank_lines
      {
        $$ = new Node("Block", "Block", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    | top_vars var stmtEnd blank_lines
      {
        $$ = $1;
        if ($2 != nullptr) $$->children.push_back($2);
      }
      /* top_vars var makes it possible for the file to only have variables */
    | top_vars var
      {
        $$ = $1;
        if ($2 != nullptr) $$->children.push_back($2);
      }
    ;

after_top_vars:
      /* 
        Makes it possible for test0 to run correctly 
      */

      %empty
      {
        $$ = new Node("Block", "Block", yylineno);
      }
    | classes_nonempty entry blank_lines
      {
        $$ = new Node("Block", "Block", yylineno);
        if ($1 != nullptr) {
          for (Node* child : $1->children) {
            $$->children.push_back(child);
          }
        }
        if ($2 != nullptr) $$->children.push_back($2);
      }
    | entry blank_lines
      {
        $$ = new Node("Block", "Block", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    ;

/* Zero classes are handled by compilation_unit/after_top_vars.
   This non-terminal represents one or more classes. */
classes_nonempty:
      class_def stmtEnd blank_lines
      {
        $$ = new Node("Block", "Block", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    | classes_nonempty class_def stmtEnd blank_lines
      {
        $$ = $1;
        if ($2 != nullptr) $$->children.push_back($2);
      }
    ;

/* =========================================================
   CLASS

   Published grammar:
       class ::= "class" ID "{" (var stmtEnd)* (method stmtEnd)* "}"

   The rule is left-factored by looking at the token after the first ID.
   Variables are allowed only before the first method.
   ========================================================= */

class_def:
      CLASS ID LCB blank_lines class_body RCB
      {
        $$ = new Node("Class", $2, yylineno);
        if ($5 != nullptr) {
          for (Node* child : $5->children) {
            $$->children.push_back(child);
          }
        }
      }
    ;

class_body:
      %empty
      {
        $$ = new Node("Block", "Block", yylineno);
      }

      /* volatile variable */
    | VOLATILE ID COLON type var_init_opt stmtEnd blank_lines class_body
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("varDecl", "", yylineno);
        member->children.push_back(new Node("Modifier", $1, yylineno));
        member->children.push_back(new Node("Identifier", $2, yylineno));
        if ($4 != nullptr) member->children.push_back($4);
        if ($5 != nullptr) member->children.push_back($5);
        $$->children.push_back(member);
        if ($8 != nullptr) {
          for (Node* child : $8->children) {
            $$->children.push_back(child);
          }
        }
      }

      /* non-volatile variable */
    | ID COLON type var_init_opt stmtEnd blank_lines class_body
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("varDecl", "", yylineno);
        member->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr) member->children.push_back($3);
        if ($4 != nullptr) member->children.push_back($4);
        $$->children.push_back(member);
        if ($7 != nullptr) {
          for (Node* child : $7->children) {
            $$->children.push_back(child);
          }
        }
      }

      /* first normal method */
    | ID LP parameters_opt RP COLON type stmtBl stmtEnd blank_lines methods_only
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("function_def", "", yylineno);
        member->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr && !$3->children.empty()) {
          member->children.push_back($3);
        }
        Node* returnNode = new Node("Return_type", "", yylineno);
        if ($6 != nullptr) returnNode->children.push_back($6);
        member->children.push_back(returnNode);
        if ($7 != nullptr) member->children.push_back($7);
        $$->children.push_back(member);
        if ($10 != nullptr) {
          for (Node* child : $10->children) {
            $$->children.push_back(child);
          }
        }
      }

      /* Compatibility with supplied OperatorPriority.cpm:
         arithmetic : int() { ... }
         This form is NOT part of the published grammar. */
    | ID COLON type LP RP stmtBl stmtEnd blank_lines methods_only
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("function_def", "", yylineno);
        member->children.push_back(new Node("Identifier", $1, yylineno));
        Node* returnNode = new Node("Return_type", "", yylineno);
        if ($3 != nullptr) returnNode->children.push_back($3);
        member->children.push_back(returnNode);
        if ($6 != nullptr) member->children.push_back($6);
        $$->children.push_back(member);
        if ($9 != nullptr) {
          for (Node* child : $9->children) {
            $$->children.push_back(child);
          }
        }
      }
    ;

methods_only:
      %empty
      {
        $$ = new Node("Block", "Block", yylineno);
      }
    | ID LP parameters_opt RP COLON type stmtBl stmtEnd blank_lines methods_only
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("function_def", "", yylineno);
        member->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr && !$3->children.empty()) {
          member->children.push_back($3);
        }
        Node* returnNode = new Node("Return_type", "", yylineno);
        if ($6 != nullptr) returnNode->children.push_back($6);
        member->children.push_back(returnNode);
        if ($7 != nullptr) member->children.push_back($7);
        $$->children.push_back(member);
        if ($10 != nullptr) {
          for (Node* child : $10->children) {
            $$->children.push_back(child);
          }
        }
      }

      /* Compatibility with OperatorPriority.cpm. */
    | ID COLON type LP RP stmtBl stmtEnd blank_lines methods_only
      {
        $$ = new Node("Block", "Block", yylineno);
        Node* member = new Node("function_def", "", yylineno);
        member->children.push_back(new Node("Identifier", $1, yylineno));
        Node* returnNode = new Node("Return_type", "", yylineno);
        if ($3 != nullptr) returnNode->children.push_back($3);
        member->children.push_back(returnNode);
        if ($6 != nullptr) member->children.push_back($6);
        $$->children.push_back(member);
        if ($9 != nullptr) {
          for (Node* child : $9->children) {
            $$->children.push_back(child);
          }
        }
      }
    ;

/* =========================================================
   MAIN / METHOD / PARAMETERS
   ========================================================= */

entry:
      MAIN LP RP COLON INT_TYPE stmtBl
      {
        $$ = new Node("Main", $5, yylineno);
        if ($6 != nullptr) $$->children.push_back($6);
      }
    ;

parameters_opt:
      %empty
      {
        $$ = new Node("Parameters", "", yylineno);
      }
    | parameters
      {
        $$ = $1;
      }
    ;

parameters:
      ID COLON type
      {
        $$ = new Node("Parameters", "", yylineno);
        Node* parameter = new Node("Parameter", "", yylineno);
        parameter->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr) parameter->children.push_back($3);
        $$->children.push_back(parameter);
      }
    | parameters COMMA ID COLON type
      {
        $$ = $1;
        Node* parameter = new Node("Parameter", "", yylineno);
        parameter->children.push_back(new Node("Identifier", $3, yylineno));
        if ($5 != nullptr) parameter->children.push_back($5);
        $$->children.push_back(parameter);
      }
    ;

/* =========================================================
   VARIABLES / TYPES
   ========================================================= */

var:
      ID COLON type
      {
        $$ = new Node("varDecl", "", yylineno);
        $$->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | ID COLON type ASSIGN expression
      {
        $$ = new Node("varDecl", "", yylineno);
        $$->children.push_back(new Node("Identifier", $1, yylineno));
        if ($3 != nullptr) $$->children.push_back($3);
        if ($5 != nullptr) $$->children.push_back($5);
      }
    | VOLATILE ID COLON type
      {
        $$ = new Node("varDecl", "", yylineno);
        $$->children.push_back(new Node("Modifier", $1, yylineno));
        $$->children.push_back(new Node("Identifier", $2, yylineno));
        if ($4 != nullptr) $$->children.push_back($4);
      }
    | VOLATILE ID COLON type ASSIGN expression
      {
        $$ = new Node("varDecl", "", yylineno);
        $$->children.push_back(new Node("Modifier", $1, yylineno));
        $$->children.push_back(new Node("Identifier", $2, yylineno));
        if ($4 != nullptr) $$->children.push_back($4);
        if ($6 != nullptr) $$->children.push_back($6);
      }
    ;
    
var_init_opt:
      %empty
      {
        $$ = nullptr;
      }
    | ASSIGN expression
      {
        $$ = $2;
      }
    ;

type:
      base_type
      {
        $$ = $1;
      }
    | base_type SLB SRB
      {
        $$ = new Node("Type", $1->value + "[]", yylineno);
      }
    | ID
      {
        $$ = new Node("Type", $1, yylineno);
      }
    | VOID_TYPE
      {
        $$ = new Node("Type", $1, yylineno);
      }
    ;

base_type:
      INT_TYPE
      {
        $$ = new Node("Type", $1, yylineno);
      }
    | FLOAT_TYPE
      {
        $$ = new Node("Type", $1, yylineno);
      }
    | BOOLEAN_TYPE
      {
        $$ = new Node("Type", $1, yylineno);
      }
    ;

/* =========================================================
   STATEMENT BLOCKS / STATEMENTS
   ========================================================= */

stmtBl:
      LCB blank_lines statements RCB
      {
        $$ = $3;
        $$->type = "ScopeBlock";
      }
    ;

statements:
      %empty
      {
        $$ = new Node("Block", "Block", yylineno);
      }
    | statements statement blank_lines
      {
        $$ = $1;
        if ($2 != nullptr) $$->children.push_back($2);
      }
    ;

statement:
      stmtBl
      {
        $$ = $1;
      }
    | var stmtEnd
      {
        $$ = $1;
      }
    | expression ASSIGN expression stmtEnd
      {
        $$ = new Node("Assign", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | if_stmt
      {
        $$ = $1;
      }
    | for_stmt
      {
        $$ = $1;
      }
    | PRINT LP expression RP stmtEnd
      {
        $$ = new Node("Print", "", yylineno);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | READ LP expression RP stmtEnd
      {
        $$ = new Node("Read", "", yylineno);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | RETURN expression stmtEnd
      {
        $$ = new Node("Return", "", yylineno);
        if ($2 != nullptr) $$->children.push_back($2);
      }
    | BREAK stmtEnd
      {
        $$ = new Node("Break", $1, yylineno);
      }
    | CONTINUE stmtEnd
      {
        $$ = new Node("Continue", $1, yylineno);
      }
    | expression stmtEnd
      {
        $$ = $1;
      }
    ;

/* =========================================================
   IF
   Extra blank lines after ')' allow the supplied formatting where
   the body starts on the next line. This does not add a new statement.
   ========================================================= */
if_stmt:
      IF LP expression RP blank_lines statement %prec IFX
      {
        $$ = new Node("If_statement", "", yylineno);

        if ($3 != nullptr)
            $$->children.push_back($3);

        Node* block = nullptr;

        if ($6 != nullptr) {
            if ($6->type == "ScopeBlock") {
                block = $6;
            }
            else {
                block = new Node("Block", "Block", yylineno);
                block->children.push_back($6);
            }
        }

        if (block != nullptr)
            $$->children.push_back(block);
      }

    | IF LP expression RP blank_lines statement ELSE blank_lines statement
      {
        $$ = new Node("If_statement", "", yylineno);

        if ($3 != nullptr)
            $$->children.push_back($3);

        // IF-body
        Node* block = nullptr;

        if ($6 != nullptr) {
            if ($6->type == "ScopeBlock") {
                block = $6;
            }
            else {
                block = new Node("Block", "Block", yylineno);
                block->children.push_back($6);
            }
        }

        if (block != nullptr)
            $$->children.push_back(block);

        // ELSE-body
        Node* elseBlock = nullptr;

        if ($9 != nullptr) {
            if ($9->type == "ScopeBlock") {
                elseBlock = $9;
            }
            else {
                elseBlock = new Node("Block", "Block", yylineno);
                elseBlock->children.push_back($9);
            }
        }

        Node* elseNode = new Node("Else", "", yylineno);

        if (elseBlock != nullptr)
            elseNode->children.push_back(elseBlock);

        $$->children.push_back(elseNode);
      }
    ;

/* =========================================================
   FOR
   ========================================================= */

for_stmt:
      FOR LP for_init_opt COMMA for_condition_opt COMMA
      expression ASSIGN expression RP blank_lines statement
      {
        $$ = new Node("For_loop", "", yylineno);

        if ($3 != nullptr) {
          $3->value = "1";
          if ($3 != nullptr) $$->children.push_back($3);
        }

        if ($5 != nullptr) $$->children.push_back($5);

        Node* update = new Node("Assign", "2", yylineno);
        if ($7 != nullptr) update->children.push_back($7);
        if ($9 != nullptr) update->children.push_back($9);
        if (update != nullptr) $$->children.push_back(update);

        if ($12 != nullptr) $$->children.push_back($12);
      }
    ;

for_init_opt:
      %empty
      {
        $$ = nullptr;
      }
    | var
      {
        $$ = $1;
      }
    | expression ASSIGN expression
      {
        $$ = new Node("Assign", "1", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    ;

for_condition_opt:
      %empty
      {
        $$ = nullptr;
      }
    | expression
      {
        $$ = $1;
      }
    ;

/* =========================================================
   EXPRESSIONS

   Lowest precedence -> highest:
       |, &, = !=, < > <= >=, + -, * /, ^, !, postfix
   ========================================================= */

expression:
      logical_or
      {
        $$ = $1;
      }
    ;

logical_or:
      logical_or OR logical_and
      {
        $$ = new Node("Or", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | logical_and
      {
        $$ = $1;
      }
    ;

logical_and:
      logical_and AND equality
      {
        $$ = new Node("And", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | equality
      {
        $$ = $1;
      }
    ;

equality:
      equality EQTO relational
      {
        $$ = new Node("Equal_to", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | equality NEQ relational
      {
        $$ = new Node("Not_equal_to", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | relational
      {
        $$ = $1;
      }
    ;

relational:
      relational LT additive
      {
        $$ = new Node("Less_than", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | relational GT additive
      {
        $$ = new Node("Greater_than", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | relational LE additive
      {
        $$ = new Node("Less_than_or_equal_to", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | relational GE additive
      {
        $$ = new Node("Greater_than_or_equal_to", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | additive
      {
        $$ = $1;
      }
    ;

additive:
      additive PLUSOP multiplicative
      {
        $$ = new Node("Add", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | additive MINUSOP multiplicative
      {
        $$ = new Node("Minus", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | multiplicative
      {
        $$ = $1;
      }
    ;

multiplicative:
      multiplicative MULTOP power
      {
        $$ = new Node("Multiply", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | multiplicative DIVOP power
      {
        $$ = new Node("Divide", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | power
      {
        $$ = $1;
      }
    ;

/* Right associative: 2 ^ 3 ^ 4 == 2 ^ (3 ^ 4). */
power:
      unary POWER power
      {
        $$ = new Node("Power", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | unary
      {
        $$ = $1;
      }
    ;

unary:
      EXCLAMATION_MARK unary
      {
        $$ = new Node("!", "", yylineno);
        if ($2 != nullptr) $$->children.push_back($2);
      }
    | postfix
      {
        $$ = $1;
      }
    ;

/* =========================================================
   POSTFIX EXPRESSIONS

   Supports:
       a[i]
       a.length
       object.method(...)
       Calculator().sumArray(data)
       x.a1().a2().a3()
   ========================================================= */

postfix:
      primary
      {
        $$ = $1;
      }
    | postfix SLB expression SRB
      {
        $$ = new Node("Array", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);

        Node* index = new Node("Index", "", yylineno);
        if ($3 != nullptr) index->children.push_back($3);
        if (index != nullptr) $$->children.push_back(index);
      }
    | postfix DOT LENGTH
      {
        $$ = $1;
        $$->children.push_back(new Node("function_call", $3, yylineno));
      }
    | postfix DOT ID LP arguments_opt RP
      {
        $$ = $1;
        Node* call = new Node("function_call", $3, yylineno);
        if ($5 != nullptr) call->children.push_back($5);
        if (call != nullptr) $$->children.push_back(call);
      }
    ;

primary:
      INT
      {
        Node * value = new Node("Value", "", yylineno);
        value->children.push_back(new Node("Type", "int", yylineno));
        value->children.push_back(new Node("Val", $1, yylineno));
        $$ = value;
      }
    | FLOAT
      {
        Node * value = new Node("Value", "", yylineno);
        value->children.push_back(new Node("Type", "float", yylineno));
        value->children.push_back(new Node("Val", $1, yylineno));
        $$ = value;
      }
    | TRUE
      {
        Node * value = new Node("Value", "", yylineno);
        value->children.push_back(new Node("Type", "boolean", yylineno));
        value->children.push_back(new Node("Val", $1, yylineno));
        $$ = value;
      }
    | FALSE
      {
        Node * value = new Node("Value", "", yylineno);
        value->children.push_back(new Node("Type", "boolean", yylineno));
        value->children.push_back(new Node("Val", $1, yylineno));
        $$ = value;
      }
    | ID
      {
         $$ = new Node("Identifier", $1, yylineno);
      }
    | ID LP arguments_opt RP
      {
        $$ = new Node("function_call", $1, yylineno);
        if ($3 != nullptr) $$->children.push_back($3);
      }
    | array_literal
      {
        $$ = $1;
      }
    | LP expression RP
      {
        $$ = $2;
      }
    ;

arguments_opt:
      %empty
      {
        $$ = new Node("Arguments", "", yylineno);
      }
    | arguments
      {
        $$ = $1;
      }
    ;

arguments:
      expression
      {
        $$ = new Node("Arguments", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    | arguments COMMA expression
      {
        $$ = $1;
        if ($3 != nullptr) $$->children.push_back($3);
      }
    ;

/* =========================================================
   ARRAY CREATION
       int[1,2,3]
       float[1.0,2.0]
   ========================================================= */

array_literal:
      base_type SLB array_values SRB
      {
        $$ = new Node("Array_literal", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
        if ($3 != nullptr) {
          for (Node* child : $3->children) {
            $$->children.push_back(child);
          }
        }
      }
    ;

array_values:
      expression
      {
        $$ = new Node("Array_values", "", yylineno);
        if ($1 != nullptr) $$->children.push_back($1);
      }
    | array_values COMMA expression
      {
        $$ = $1;
        if ($3 != nullptr) $$->children.push_back($3);
      }
    ;

/* =========================================================
   NEWLINES

   A statement consumes one mandatory NEWLINE here. Any additional
   NEWLINEs are consumed by blank_lines in the surrounding list/block.
   Together this implements the published NEWLINE+ behavior without
   giving Bison two different rules that can consume the same newline.
   ========================================================= */

stmtEnd:
      NEWLINE
    ;

blank_lines:
      %empty
    | blank_lines NEWLINE
    ;

%%
