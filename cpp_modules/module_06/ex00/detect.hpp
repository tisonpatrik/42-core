#ifndef DETECT_HPP
#define DETECT_HPP

#include <string>

enum LiteralType { CHAR, INT, FLOAT, DOUBLE, INVALID };

LiteralType detectType(const std::string &literal);
bool isQuotedChar(const std::string &literal);

#endif
