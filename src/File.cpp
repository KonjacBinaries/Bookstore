#include "File.hpp"
#include "Data.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>

namespace File {
namespace {
    // 此处未描述File专用配置文件
    constexpr const char *const FileName[] = {
        "user_block.bin",
        "user_index.bin" 
    }; // 与File.hpp中的FileID维持同步
    constexpr const char *const Recycle[] = {
        "user_block.recycle",
        "user_index.recycle"
    }; // 空间回收
} // namespace

const bool is_recycle_mode[file_count] = {true, false};

FileIO::FileIO() {
    std::fstream config("config.ini", std::ios::in);
    Data::first_run = !config;
    if (Data::first_run) {
        std::ofstream create_config("config.ini", std::ios::out);
        for (std::size_t id = 0; id < file_count; ++id) {
            create_config << "1 0\n"; // index 0 用于存储表头等信息
            std::ofstream create_file(FileName[id], std::ios::out); create_file.close();
            if (is_recycle_mode[id]) {
                std::ofstream create_recycle(Recycle[id], std::ios::out); create_recycle.close();
            }
        }
        create_config.close();
        config.open("config.ini", std::ios::in);
    }
    for (std::size_t id = 0; id < file_count; ++id) {
        file_stream_[id].open(FileName[id], std::ios::binary | std::ios::in | std::ios::out);
        if (is_recycle_mode[id]) {
            recycle_stream_[id].open(Recycle[id], std::ios::binary | std::ios::in | std::ios::out);
        }
        config >> first_free_index_[id] >> recycled_index_count_[id];
    }
    config.close();
}
FileIO::~FileIO() {
    std::fstream config("config.ini", std::ios::out);
    for (std::size_t id = 0; id < file_count; ++id) {
        if (is_recycle_mode[id]) {
            recycle_stream_[id].close();
        }
        file_stream_[id].close();
        config << first_free_index_[id] << ' ' << recycled_index_count_[id] << '\n';
    }
    config.close();
}

} // namespace File