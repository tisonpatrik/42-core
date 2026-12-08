#include "detect.hpp"
#include "numeric.hpp"

#include <cctype>
#include <cstddef>
#include <cstdlib>

// isdigit expects an unsigned char value, a negative char would be undefined
static bool isDigit(char c) {
  return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

// a: one character on its own. A single digit like 5 is an int, not a char
static bool isPlainChar(const std::string &literal) {
  return literal.length() == 1 && !isDigit(literal[0]);
}

// 'a': three characters, the char between two quotes
bool isQuotedChar(const std::string &literal) {
  return literal.length() == 3 && literal[0] == '\'' && literal[2] == '\'';
}

// The special values from the subject, written as float or as double
static bool isPseudoFloat(const std::string &literal) {
  return literal == "nanf" || literal == "inff" || literal == "+inff" ||
         literal == "-inff";
}

static bool isPseudoDouble(const std::string &literal) {
  return literal == "nan" || literal == "inf" || literal == "+inf" ||
         literal == "-inf";
}

// How many digits follow one after another, starting at pos
static size_t countDigits(const std::string &literal, size_t pos) {
  size_t count = 0;
  while (pos + count < literal.length() && isDigit(literal[pos + count]))
    count++;
  return count;
}

// Reads the literal from left to right, the way a number is written:
//   sign   whole part   dot   fraction   f
//    -         4         .       2       f
// Only the decimal notation is used, so there is no exponent like 1e10
static LiteralType detectNumber(const std::string &literal) {
  size_t end = literal.length();
  size_t pos = 0;

  // Optional sign
  if (literal[pos] == '+' || literal[pos] == '-')
    pos++;

  // Whole part: 42
  size_t wholeDigits = countDigits(literal, pos);
  pos += wholeDigits;
  if (pos == end && wholeDigits > 0)
    return INT;

  // A float or a double needs a dot after the whole part: 4.2
  if (pos == end || literal[pos] != '.')
    return INVALID;
  pos++;

  // Fraction: .2 Either the whole part or the fraction may be missing (5. or
  // .5), but not both
  size_t fractionDigits = countDigits(literal, pos);
  pos += fractionDigits;
  if (wholeDigits == 0 && fractionDigits == 0)
    return INVALID;
  if (pos == end)
    return DOUBLE;

  // A float ends with an f, and nothing may come after it: 4.2f
  bool endsWithF = literal[pos] == 'f' && pos + 1 == end;
  if (endsWithF)
    return FLOAT;
  return INVALID;
}

LiteralType detectType(const std::string &literal) {
  if (literal.empty())
    return INVALID;
  if (isPseudoFloat(literal))
    return FLOAT;
  if (isPseudoDouble(literal))
    return DOUBLE;
  if (isPlainChar(literal) || isQuotedChar(literal))
    return CHAR;

  LiteralType type = detectNumber(literal);
  if (type == INVALID)
    return INVALID;

  // A number that doesn't fit its own type is handled as a double, one that
  // doesn't even fit a double is invalid. strtod(text, end): end is NULL,
  // detectNumber already checked the whole text
  double value = std::strtod(literal.c_str(), NULL);
  if (isInf(value))
    return INVALID;
  if (type == INT && !fitsInt(value))
    return DOUBLE;
  if (type == FLOAT && !fitsFloat(value))
    return DOUBLE;
  return type;
}
