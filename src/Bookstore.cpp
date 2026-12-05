#include "File.hpp"
#include "Data.hpp"

#include <iostream>

int main() {
    FileSystem::FileIO debug;
    std::cout << std::boolalpha << Data::first_run << std::endl;
    DataUnit::UserInfo A = {2147483647, 63};
    debug.Write<FileSystem::FileID::user_info>(debug.Apply<FileSystem::FileID::user_info>(), A);

    return 0;
}