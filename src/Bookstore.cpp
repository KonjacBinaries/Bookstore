#include "File.hpp"
#include "Structure.hpp"
#include <iostream>
#include <utility>
using namespace std;
Structure::String<30> fufuaaa{};
int main() {
    Structure::Array<Structure::String<30>, File::FileConfig::FileID::finance_block, File::FileConfig::FileID::finance_index, 6, 6>
    arr;
    bool fufu = false;
    while (1) {
        int a, c;
        std::string b;
        cin >> a;
        if (a == 0) {
            if (fufu) {
                cin >> b;
                arr.Insert(Structure::String<30>(b));
            } else {
                cin >> fufuaaa;
                arr.Insert(fufuaaa);
            }
            fufu ^= 1;
        } else if (a == 1) {
            cin >> a >> c;
            arr.Process(a, c, [](const Structure::String<30> &vava)->void {
                cout << "哈气: " << vava << endl;
            });
        }
        cout << "["<<arr.Size()<<"] ";
        for (std::size_t i = 0; i < arr.Size(); ++i) {
            arr.Write(i, arr.Read(i));
            std::cout << arr.Get(i) << ' ';
        }cout << endl;
    }
    return 0;
}