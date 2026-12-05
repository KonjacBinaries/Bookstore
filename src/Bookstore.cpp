#include "File.hpp"
#include "Data.hpp"
#include <iostream>
int main() {
    Data::Storage::BlockMap<int, int, File::FileID::user_block, File::FileID::user_index, 8> bkm;
    bkm.Output();
    while (1) {
        int opc;
        std::cin >> opc;
        if (opc == 0) {
            int a, b;
            std::cin >> a >> b;
            if (bkm.Insert(a, b)) {
                std::cout << "成功地完成了插入\n";
            } else {
                std::cout << "不兑，有问题\n";
            }
        } else if (opc == 1) {
            int keke;
            std::cin >> keke;
            if (bkm.Erase(keke)) {
                std::cout << "删掉了\n";
            } else {
                std::cout << "没删掉\n";
            }
        }
        
        bkm.Output();
    }
    return 0;
}