#include "ScalarConverter.hpp"
#include "detect.hpp"
#include "print.hpp"

#include <cstddef>
#include <cstdlib>
#include <limits>

ScalarConverter::ScalarConverter(void) {}

ScalarConverter::ScalarConverter(const ScalarConverter &) {}

ScalarConverter &ScalarConverter::operator=(const ScalarConverter &) {
  return *this;
}

ScalarConverter::~ScalarConverter(void) {}

// 'a' -> a: a quoted char sits in the middle, between the two quotes
static char extractChar(const std::string &literal) {
  if (isQuotedChar(literal))
    return literal[1];
  return literal[0];
}

// Detect the type, convert the string to that type, then pass it on as a
// double, which every char, int and float fits in
void ScalarConverter::convert(const std::string &literal) {
  switch (detectType(literal)) {
  case CHAR: {
    char c = extractChar(literal);
    printAll(static_cast<double>(c), std::numeric_limits<double>::digits10);
    break;
  }
  case INT: {
    // strtol(text, end, base): end could tell where the number stops, but
    // detectType already checked the whole text, so NULL. Base 10 = decimal
    int i = static_cast<int>(std::strtol(literal.c_str(), NULL, 10));
    printAll(static_cast<double>(i), std::numeric_limits<double>::digits10);
    break;
  }
  case FLOAT: {
    // strtod(text, end): same end as strtol, it stops at the 'f'. C++98 has
    // no strtof, so the double is cast down to a float
    float f = static_cast<float>(std::strtod(literal.c_str(), NULL));
    printAll(static_cast<double>(f), std::numeric_limits<float>::digits10);
    break;
  }
  case DOUBLE:
    // strtod(text, end): end is NULL, detectType already checked the text
    printAll(std::strtod(literal.c_str(), NULL),
             std::numeric_limits<double>::digits10);
    break;
  case INVALID:
    printImpossible();
    break;
  }
}
