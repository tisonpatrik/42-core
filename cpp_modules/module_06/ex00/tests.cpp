#include "ScalarConverter.hpp"

#include <iostream>
#include <string>

static void printTestName(const char *name) {
  std::cout << std::endl << "=== " << name << " ===" << std::endl;
}

// Shows which literal is converted, so each block of 4 lines has a label and
// an empty line above it
static void showConversion(const std::string &literal) {
  std::cout << std::endl << "convert(\"" << literal << "\")" << std::endl;
  ScalarConverter::convert(literal);
}

static void testSubjectExamples(void) {
  printTestName("testSubjectExamples");

  // Act + Assert: the same output as the examples in the subject
  showConversion("0");
  showConversion("nan");
  showConversion("42.0f");
}

static void testChars(void) {
  printTestName("testChars");

  // Act + Assert: 'a' (97) both times, then '*' (42)
  showConversion("a");
  showConversion("'a'");
  showConversion("*");
}

static void testIntLimits(void) {
  printTestName("testIntLimits");

  // Act + Assert: -42 is not displayable as char, INT_MAX still fits an int,
  // one more makes the int impossible
  showConversion("-42");
  showConversion("2147483647");
  showConversion("2147483648");
}

static void testFloatsAndDoubles(void) {
  printTestName("testFloatsAndDoubles");

  // Act + Assert: 4.2 stays 4.2, the int part is cut off, the double keeps
  // all its digits while the float keeps only 6
  showConversion("4.2f");
  showConversion("-4.2");
  showConversion("3.14159265358979");
}

static void testPseudoLiterals(void) {
  printTestName("testPseudoLiterals");

  // Act + Assert: char and int impossible, float and double keep inf / nan
  showConversion("-inff");
  showConversion("+inff");
  showConversion("nanf");
  showConversion("-inf");
  showConversion("+inf");
}

static void testInvalidInput(void) {
  printTestName("testInvalidInput");

  // Act + Assert: impossible on all 4 lines every time
  showConversion("");
  showConversion("abc");
  showConversion("42f");
  showConversion("4.2.1");
}

int main(void) {
  testSubjectExamples();
  testChars();
  testIntLimits();
  testFloatsAndDoubles();
  testPseudoLiterals();
  testInvalidInput();
  return 0;
}
