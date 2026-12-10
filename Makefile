CXX = g++
CXXFLAGS = -std=c++17 -Wall

all: tablang

tablang: lex.yy.c tablang.tab.c
	$(CXX) $(CXXFLAGS) -o tablang lex.yy.c tablang.tab.c -lfl

tablang.tab.c tablang.tab.h: tablang.y
	bison -d tablang.y

lex.yy.c: tablang.l tablang.tab.h
	flex tablang.l

clean:
	rm -f lex.yy.c *.tab.c *.tab.h *.output *.o tablang tables.txt
