#include "detect.hpp"
#include "numeric.hpp"

#include <cctype>
#include <cstdlib>

static bool isChar(const std::string &literal) {
  if (literal.length() == 1)
    return !std::isdigit(static_cast<unsigned char>(literal[0]));
  return literal.length() == 3 && literal[0] == '\'' && literal[2] == '\'';
}

// Decimal notation only: [+-]digits[.digits][f] with at least one digit
static LiteralType detectNumber(const std::string &literal) {
  size_t i = 0;
  size_t digits = 0;
  bool hasDot = false;

  if (literal[i] == '+' || literal[i] == '-')
    i++;
  for (; i < literal.length(); i++) {
    if (std::isdigit(static_cast<unsigned char>(literal[i])))
      digits++;
    else if (literal[i] == '.' && !hasDot)
      hasDot = true;
    else
      break;
  }
  if (digits == 0)
    return INVALID;
  if (i == literal.length() && hasDot)
    return DOUBLE;
  if (i == literal.length())
    return INT;
  if (literal[i] == 'f' && hasDot && i + 1 == literal.length())
    return FLOAT;
  return INVALID;
}

LiteralType detectType(const std::string &literal) {
  if (literal.empty())
    return INVALID;
  if (literal == "nanf" || literal == "+inff" || literal == "-inff" ||
      literal == "inff")
    return FLOAT;
  if (literal == "nan" || literal == "+inf" || literal == "-inf" ||
      literal == "inf")
    return DOUBLE;
  if (isChar(literal))
    return CHAR;

  LiteralType type = detectNumber(literal);
  if (type == INVALID)
    return INVALID;

  // A number that doesn't fit its own type is handled as a double, one that
  // doesn't even fit a double is invalid
  double value = std::strtod(literal.c_str(), 0);
  if (isInf(value))
    return INVALID;
  if (type == INT && !fitsInt(value))
    return DOUBLE;
  if (type == FLOAT && !fitsFloat(value))
    return DOUBLE;
  return type;
}
