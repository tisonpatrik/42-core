#include "identify.hpp"
#include "A.hpp"
#include "B.hpp"
#include "C.hpp"

#include <cstddef>
#include <exception>
#include <iostream>

// A failed dynamic_cast to a pointer returns NULL
void identify(Base *p) {
  if (dynamic_cast<A *>(p) != NULL)
    std::cout << "A" << std::endl;
  else if (dynamic_cast<B *>(p) != NULL)
    std::cout << "B" << std::endl;
  else if (dynamic_cast<C *>(p) != NULL)
    std::cout << "C" << std::endl;
  else
    std::cout << "Unknown type" << std::endl;
}

static void printType(const A &) { std::cout << "A" << std::endl; }

static void printType(const B &) { std::cout << "B" << std::endl; }

static void printType(const C &) { std::cout << "C" << std::endl; }

// A reference can't be NULL, so a failed dynamic_cast to a reference throws
// std::bad_cast instead, which is a std::exception
template <typename T> static bool printIfType(Base &p) {
  try {
    printType(dynamic_cast<T &>(p));
    return true;
  } catch (std::exception &) {
    return false;
  }
}

void identify(Base &p) {
  if (!printIfType<A>(p) && !printIfType<B>(p) && !printIfType<C>(p))
    std::cout << "Unknown type" << std::endl;
}
