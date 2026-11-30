#include <iostream>
#include <iterator>
#include "verify_core.h"
int main() {
    std::string in((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    std::cout << bubble::verifyJson(in) << "\n";
}
