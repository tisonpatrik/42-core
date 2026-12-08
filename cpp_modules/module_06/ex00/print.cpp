#include "print.hpp"
#include "numeric.hpp"

#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

// Whole numbers get ".0" so that 42 is shown as 42.0
static std::string toString(double value, int precision) {
  std::ostringstream os;
  os.precision(precision);
  os << value;
  std::string str = os.str();
  if (!isNan(value) && !isInf(value) &&
      str.find_first_of(".e") == std::string::npos)
    str += ".0";
  return str;
}

static void printChar(double value) {
  std::cout << "char: ";
  if (!fitsChar(value)) {
    std::cout << "impossible";
  } else {
    char c = static_cast<char>(value);
    if (std::isprint(static_cast<unsigned char>(c)))
      std::cout << "'" << c << "'";
    else
      std::cout << "Non displayable";
  }
  std::cout << std::endl;
}

static void printInt(double value) {
  std::cout << "int: ";
  if (!fitsInt(value))
    std::cout << "impossible";
  else
    std::cout << static_cast<int>(value);
  std::cout << std::endl;
}

static void printFloat(double value) {
  std::cout << "float: ";
  if (!fitsFloat(value))
    std::cout << "impossible";
  else
    std::cout << toString(static_cast<double>(static_cast<float>(value)),
                          std::numeric_limits<float>::digits10)
              << "f";
  std::cout << std::endl;
}

static void printDouble(double value, int precision) {
  std::cout << "double: " << toString(value, precision) << std::endl;
}

// Every int, float and char fits in a double without losing anything, so the
// printers take a double and check the range of their own type. The double
// is shown with the precision of the original type, so 4.2f stays 4.2
void printAll(double value, int precision) {
  printChar(value);
  printInt(value);
  printFloat(value);
  printDouble(value, precision);
}

void printImpossible(void) {
  std::cout << "char: impossible" << std::endl
            << "int: impossible" << std::endl
            << "float: impossible" << std::endl
            << "double: impossible" << std::endl;
}
