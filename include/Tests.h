#ifndef TESTS_H
#define TESTS_H

#include <iostream>

// Runs the built-in test cases and prints PASS/FAIL for each one.
// Returns the number of failed tests. Uses its own data, so the user's
// process table is not touched.
int runAllTests(std::ostream& out);

#endif
