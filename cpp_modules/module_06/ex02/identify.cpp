#include "identify.hpp"
#include "A.hpp"
#include "B.hpp"
#include "C.hpp"

#include <cstddef>
#include <exception>
#include <iostream>

static const char *const UNKNOWN_TYPE = "Unknown type";

// A failed dynamic_cast to a pointer returns NULL
static const char *typeName(Base *p) {
  if (dynamic_cast<A *>(p) != NULL)
    return "A";
  if (dynamic_cast<B *>(p) != NULL)
    return "B";
  if (dynamic_cast<C *>(p) != NULL)
    return "C";
  return UNKNOWN_TYPE;
}

// Once dynamic_cast has found the real type, overloading picks its name
static const char *nameOf(const A &) { return "A"; }
static const char *nameOf(const B &) { return "B"; }
static const char *nameOf(const C &) { return "C"; }

// A reference can't be NULL, so a failed dynamic_cast to a reference throws
// std::bad_cast instead, which is a std::exception
template <typename T> static const char *nameIfType(Base &p) {
  try {
    return nameOf(dynamic_cast<T &>(p));
  } catch (std::exception &) {
    return NULL;
  }
}

static const char *typeName(Base &p) {
  const char *name = nameIfType<A>(p);
  if (name == NULL)
    name = nameIfType<B>(p);
  if (name == NULL)
    name = nameIfType<C>(p);
  if (name == NULL)
    name = UNKNOWN_TYPE;
  return name;
}

void identify(Base *p) { std::cout << typeName(p) << std::endl; }

void identify(Base &p) { std::cout << typeName(p) << std::endl; }
