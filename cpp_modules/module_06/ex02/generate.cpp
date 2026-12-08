#include "generate.hpp"
#include "A.hpp"
#include "B.hpp"
#include "C.hpp"

#include <cstdlib>
#include <ctime>

Base *generate(void) {
  static bool seeded = false;
  if (!seeded) {
    std::srand(std::time(0));
    seeded = true;
  }
  switch (std::rand() % 3) {
  case 0:
    return new A();
  case 1:
    return new B();
  default:
    return new C();
  }
}
