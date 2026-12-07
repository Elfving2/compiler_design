    /*
        REMINDER if you want to add a comment inside this file u have to indent the comment becuase in some places
        it thinks the comment is a port of the language and the lexer will cast an error 
    */

%top{
    #include "../syntax_analysis/parser.tab.hh"
    #define YY_DECL yy::parser::symbol_type yylex()
    #include "../syntax_analysis/Node.h"

    int lexical_errors = 0;
}

    /*
        IN USE
        yylineno = Keeps track of what line the error accured. Helping error function to display what line the error accures
        noyywrap = This is needed to compile i dont really know why DO NOT REMOVE
        nounput = We never use the unput() method so we can remove it and increase performance 
        batch = We increase the batch instead reading character by character we can now read whole files, increasing performance / load 
        noinput = We remove the input() function becuase we never manually want insert an input
        
        NOT USING POTENTIAL FOR LATER 
        stack - We could add stack as an option if we wanted a multiline comment its a little expensive but a good solution currently i only use single line comment "//" 
    */

%option yylineno noyywrap nounput batch noinput

%%

    /*  KEYWORDS */

"return" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_RETURN(yytext);
}

"class" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_CLASS(yytext);
}

"main" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_MAIN(yytext);
}

"int" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_INT_TYPE(yytext);
}

"float" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_FLOAT_TYPE(yytext);
}

"boolean" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_BOOLEAN_TYPE(yytext);
}

"void" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_VOID_TYPE(yytext);
}

"volatile" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_VOLATILE(yytext);
}

"if" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_IF(yytext);
}

"else" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_ELSE(yytext);
}

"for" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_FOR(yytext);
}

"print" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_PRINT(yytext);
}

"read" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_READ(yytext);
}

"break" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_BREAK(yytext);
}

"continue" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_CONTINUE(yytext);
}

"true" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_TRUE(yytext);
}

"false" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_FALSE(yytext);
}

"length" {
    if(USE_LEX_ONLY) printf("KEYWORD\n");
    else return yy::parser::make_LENGTH(yytext);
}


    /* OPERATORS */

":=" {
    if(USE_LEX_ONLY) printf("ASSIGNOP\n");
    else return yy::parser::make_ASSIGN(yytext);
}

"!=" {
    if(USE_LEX_ONLY) printf("NEQOP\n");
    else return yy::parser::make_NEQ(yytext);
}

"<=" {
    if(USE_LEX_ONLY) printf("LEOP\n");
    else return yy::parser::make_LE(yytext);
}

">=" {
    if(USE_LEX_ONLY) printf("GEOP\n");
    else return yy::parser::make_GE(yytext);
}

"=" {
    if(USE_LEX_ONLY) printf("EQOP\n");
    else return yy::parser::make_EQTO(yytext);
}

"<" {
    if(USE_LEX_ONLY) printf("LTOP\n");
    else return yy::parser::make_LT(yytext);
}

">" {
    if(USE_LEX_ONLY) printf("GTOP\n");
    else return yy::parser::make_GT(yytext);
}

"+" {
    if(USE_LEX_ONLY) printf("PLUSOP\n");
    else return yy::parser::make_PLUSOP(yytext);
}

"-" {
    if(USE_LEX_ONLY) printf("MINUSOP\n");
    else return yy::parser::make_MINUSOP(yytext);
}

"*" {
    if(USE_LEX_ONLY) printf("MULTOP\n");
    else return yy::parser::make_MULTOP(yytext);
}

"/" {
    if(USE_LEX_ONLY) printf("DIVOP\n");
    else return yy::parser::make_DIVOP(yytext);
}

"^" {
    if(USE_LEX_ONLY) printf("POWER\n");
    else return yy::parser::make_POWER(yytext);
}

"&" {
    if(USE_LEX_ONLY) printf("AND\n");
    else return yy::parser::make_AND(yytext);
}

"|" {
    if(USE_LEX_ONLY) printf("OR\n");
    else return yy::parser::make_OR(yytext);
}

"!" {
    if(USE_LEX_ONLY) printf("NOT\n");
    else return yy::parser::make_EXCLAMATION_MARK(yytext);
}


    /* SYMBOLS */

"(" {
    if(USE_LEX_ONLY) printf("LP\n");
    else return yy::parser::make_LP(yytext);
}

")" {
    if(USE_LEX_ONLY) printf("RP\n");
    else return yy::parser::make_RP(yytext);
}

"[" {
    if(USE_LEX_ONLY) printf("SLB\n");
    else return yy::parser::make_SLB(yytext);
}

"]" {
    if(USE_LEX_ONLY) printf("SRB\n");
    else return yy::parser::make_SRB(yytext);
}

"{" {
    if(USE_LEX_ONLY) printf("LCB\n");
    else return yy::parser::make_LCB(yytext);
}

"}" {
    if(USE_LEX_ONLY) printf("RCB\n");
    else return yy::parser::make_RCB(yytext);
}

"." {
    if(USE_LEX_ONLY) printf("DOT\n");
    else return yy::parser::make_DOT(yytext);
}

"," {
    if(USE_LEX_ONLY) printf("COMMA\n");
    else return yy::parser::make_COMMA(yytext);
}

":" {
    if(USE_LEX_ONLY) printf("COLON\n");
    else return yy::parser::make_COLON(yytext);
}

    /* NEWLINE */

\r?\n {
    if(USE_LEX_ONLY) {
        printf("NEWLINE\n");
    }
    else {
        return yy::parser::make_NEWLINE(yytext);
    }
}


    /* NUMBERS */

[0-9]+\.[0-9]+ {
    if(USE_LEX_ONLY) printf("FLOAT\n");
    else return yy::parser::make_FLOAT(yytext);
}

0|[1-9][0-9]* {
    if(USE_LEX_ONLY) printf("INT\n");
    else return yy::parser::make_INT(yytext);
}


    /*
        IDENTIFIERS 
    */

[a-zA-Z_][a-zA-Z0-9_]* {
    if(USE_LEX_ONLY) printf("ID\n");
    else return yy::parser::make_ID(yytext);
}


    /*  COMMENT  */

"//"[^\n]* {
    /* 
        This is a single line comment
        Comments are only for humans so we dont want to send it to the parser, we only want the parser to ignore
        it 
    */
    if(USE_LEX_ONLY) printf("COMMENT\n");
} 


    /* WHITESPACE */

[\t ]+ {
    if(USE_LEX_ONLY) printf("SPACE\n");
}


    /*
        Error handling displays where the error in the test files are located and what type of error it is 
        ex: of an error

        Syntax errors found! See the logs below:
        @error at line 1. Cannot generate a syntax for this input:syntax error, unexpected end of file, expecting NEWLINE
    */

. {
    if(!lexical_errors)
        fprintf(stderr, "Lexical errors found! See the logs below:\n");

    fprintf(
        stderr,
        "\t@error at line %d. Character %s is not recognized\n",
        yylineno,
        yytext
    );

    lexical_errors = 1;
}


    /* 
        FLEX rule that tells us when were are done reading the file
    */
<<EOF>> {
    return yy::parser::make_END();
}

%%