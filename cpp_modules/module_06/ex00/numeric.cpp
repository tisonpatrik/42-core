#include "numeric.hpp"

#include <limits>

// NaN is the only value that is not equal to itself
bool isNan(double value) { return value != value; }

bool isInf(double value) {
  return value == std::numeric_limits<double>::infinity() ||
         value == -std::numeric_limits<double>::infinity();
}

// Every comparison with NaN is false, so NaN is never in range
static bool isInRange(double value, double min, double max) {
  return value >= min && value <= max;
}

bool fitsChar(double value) {
  return isInRange(value, std::numeric_limits<char>::min(),
                   std::numeric_limits<char>::max());
}

bool fitsInt(double value) {
  return isInRange(value, std::numeric_limits<int>::min(),
                   std::numeric_limits<int>::max());
}

// A float can hold NaN and infinity too, only a finite number can be too big
bool fitsFloat(double value) {
  return isNan(value) || isInf(value) ||
         isInRange(value, -std::numeric_limits<float>::max(),
                   std::numeric_limits<float>::max());
}
