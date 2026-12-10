#pragma once
#include "ast.hpp"
#include <iosfwd>

bool execute_program(Node* program, std::ostream& output, std::ostream& errors);
