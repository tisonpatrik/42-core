#include "A.hpp"
#include "B.hpp"
#include "Base.hpp"
#include "C.hpp"
#include "generate.hpp"
#include "identify.hpp"

#include <iostream>

static void printTestName(const char *name) {
  std::cout << std::endl << "=== " << name << " ===" << std::endl;
}

static void testKnownTypes(void) {
  printTestName("testKnownTypes");

  // Arrange
  A a;
  B b;
  C c;

  // Act + Assert: "A", "A", "B", "B", "C", "C"
  identify(&a);
  identify(a);
  identify(&b);
  identify(b);
  identify(&c);
  identify(c);
}

static void testGenerate(void) {
  printTestName("testGenerate");

  for (int i = 0; i < 5; i++) {
    // Arrange
    Base *base = generate();

    // Act + Assert: both lines name the same random type
    identify(base);
    identify(*base);

    delete base;
  }
}

static void testUnknownType(void) {
  printTestName("testUnknownType");

  // Arrange
  Base base;

  // Act + Assert: "Unknown type" twice, a plain Base is none of A, B, C
  identify(&base);
  identify(base);
}

int main(void) {
  testKnownTypes();
  testGenerate();
  testUnknownType();
  return 0;
}
