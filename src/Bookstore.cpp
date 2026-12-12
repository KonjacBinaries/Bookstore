#include "Shell.hpp"

#include<iostream>

int main() {
    Shell::Shell shell(std::cin, std::cout);
    Kernel::Kernel kernel;
    shell.Connect(kernel);
    kernel.Connect(shell);
    int x;
    std::cin >> x;
}