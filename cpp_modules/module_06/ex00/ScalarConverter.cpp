#include "ScalarConverter.hpp"
#include "detect.hpp"
#include "print.hpp"

#include <cstdlib>
#include <limits>

ScalarConverter::ScalarConverter(void) {}

ScalarConverter::ScalarConverter(const ScalarConverter &) {}

ScalarConverter &ScalarConverter::operator=(const ScalarConverter &) {
  return *this;
}

ScalarConverter::~ScalarConverter(void) {}

// Detect the type, convert the string to that type, then pass it on as a
// double, which every char, int and float fits in
void ScalarConverter::convert(const std::string &literal) {
  switch (detectType(literal)) {
  case CHAR: {
    // Either a or 'a'
    char c = literal[0];
    if (literal.length() == 3)
      c = literal[1];
    printAll(static_cast<double>(c), std::numeric_limits<double>::digits10);
    break;
  }
  case INT: {
    int i = static_cast<int>(std::strtol(literal.c_str(), 0, 10));
    printAll(static_cast<double>(i), std::numeric_limits<double>::digits10);
    break;
  }
  case FLOAT: {
    float f = static_cast<float>(std::strtod(literal.c_str(), 0));
    printAll(static_cast<double>(f), std::numeric_limits<float>::digits10);
    break;
  }
  case DOUBLE:
    printAll(std::strtod(literal.c_str(), 0),
             std::numeric_limits<double>::digits10);
    break;
  case INVALID:
    printImpossible();
    break;
  }
}
