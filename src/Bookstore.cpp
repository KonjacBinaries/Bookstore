#include "Shell.hpp"
#include "Kernel.hpp"

#include <iostream>

int main() {
    Shell::Shell shell(std::cin, std::cout);
    Kernel::Kernel kernel;
    shell.Connect(kernel);
    kernel.Connect(shell);
    shell.Run();
    return 0;
}