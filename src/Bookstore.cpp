#include <iostream>

#include "Kernel.hpp"
#include "Shell.hpp"

int main() {
    Shell::Shell shell(std::cin, std::cout);
    Kernel::Kernel kernel;
    shell.Connect(kernel);
    kernel.Connect(shell);
    shell.Run();
    return 0;
}