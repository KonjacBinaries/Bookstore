#include "File.hpp"
#include "Data.hpp"
#include <iostream>
int main() {
    Data::BlockMap<double, double, File::FileID::user_block, File::FileID::user_index, 4> bkm;
    while (1) {
        double a, b;
        std::cin >> a >> b;
        if (bkm.Insert(a, b)) {
            std::cout << "成功地完成了插入\n";
        } else {
            std::cout << "不兑，有问题\n";
        }
        bkm.Output();
    }
    return 0;
}