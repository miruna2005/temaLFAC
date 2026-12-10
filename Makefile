CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic

all: tablang

tablang: lex.yy.c tablang.tab.c main.cpp semantic.cpp runtime.cpp semantic.hpp runtime.hpp ast.hpp
	$(CXX) $(CXXFLAGS) -o tablang lex.yy.c tablang.tab.c main.cpp semantic.cpp runtime.cpp -lfl

tablang.tab.c tablang.tab.h: tablang.y ast.hpp
	bison -Wall -Werror=conflicts-sr -Werror=conflicts-rr -d tablang.y

lex.yy.c: tablang.l tablang.tab.h
	flex tablang.l

clean:
	rm -f lex.yy.c *.tab.c *.tab.h *.output *.o tablang tables.txt
