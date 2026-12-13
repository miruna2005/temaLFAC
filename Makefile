CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic

all: tablang

tablang: lex.yy.c tablang.tab.c main.cpp
	$(CXX) $(CXXFLAGS) -o tablang lex.yy.c tablang.tab.c main.cpp -lfl

tablang.tab.c tablang.tab.h: tablang.y
	bison -Wall -Werror=conflicts-sr -Werror=conflicts-rr -d tablang.y

lex.yy.c: tablang.l tablang.tab.h
	flex tablang.l

test: tablang
	sh tests/run_tests.sh

clean:
	rm -f lex.yy.c *.tab.c *.tab.h *.output *.o tablang tables.txt
