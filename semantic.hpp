#pragma once
#include "ast.hpp"
#include <iosfwd>

bool analyze_program(Node* program, std::ostream& output);
