CXX = g++
CFLAGS = -g -w
CXXFLAGS = -std=c++14

OBJECTS = syntax_analysis/parser.tab.o \
	semantic_analysis/semantic_analysis.o \
	semantic_analysis/type/variable_declaration.o \
	semantic_analysis/scope.o \
	semantic_analysis/type/function.o \
	intermediate_representation/IR.o code_generation/codeGen.o
HEADERS = $(wildcard syntax_analysis/*.h semantic_analysis/*.h semantic_analysis/type/*.h intermediate_representation/*.hpp code_generation/*.hpp)

compiler: lexical_analysis/lex.yy.c $(OBJECTS) main.cc $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) $(OBJECTS) lexical_analysis/lex.yy.c main.cc -o compiler

syntax_analysis/parser.tab.cc: syntax_analysis/parser.yy
	bison --defines=syntax_analysis/parser.tab.hh -o $@ $<

# Restore the generated header if it is removed independently of the .cc file.
syntax_analysis/parser.tab.hh: syntax_analysis/parser.tab.cc
	@test -f $@ || bison --defines=$@ -o syntax_analysis/parser.tab.cc syntax_analysis/parser.yy

lexical_analysis/lex.yy.c: lexical_analysis/lexer.flex syntax_analysis/parser.tab.hh
	flex -o $@ $<

syntax_analysis/parser.tab.o: syntax_analysis/parser.tab.cc syntax_analysis/parser.tab.hh syntax_analysis/Node.h
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

semantic_analysis/semantic_analysis.o: semantic_analysis/semantic_analysis.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

semantic_analysis/type/variable_declaration.o: semantic_analysis/type/variable_declaration.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

semantic_analysis/scope.o: semantic_analysis/scope.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

semantic_analysis/type/function.o: semantic_analysis/type/function.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

intermediate_representation/IR.o: intermediate_representation/IR.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

code_generation/codeGen.o: code_generation/codeGen.cpp $(HEADERS)
	$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

tree:
	dot -Tpdf syntax_analysis/tree.dot -o syntax_analysis/tree.pdf

cfg:
	dot -Tpdf intermediate_representation/cfg.dot -o intermediate_representation/cfg.pdf

program: code_generation/codeGenOut.cpp
	$(CXX) $(CXXFLAGS) $< -o execution/output

assembly: code_generation/codeGenOut.cpp
	$(CXX) $(CXXFLAGS) -S $< -o code_generation/codeGenOut.s

test-backend: compiler
	python3 tests/backend_test.py

clean:
	rm -f $(OBJECTS) compiler lexical_analysis/lex.yy.c \
		syntax_analysis/parser.tab.cc syntax_analysis/parser.tab.hh \
		syntax_analysis/stack.hh syntax_analysis/position.hh syntax_analysis/location.hh \
		syntax_analysis/tree.dot syntax_analysis/tree.pdf \
		intermediate_representation/cfg.dot intermediate_representation/cfg.pdf \
		code_generation/codeGenOut.cpp code_generation/codeGenOut.s execution/output

.PHONY: tree cfg program assembly test-backend clean
