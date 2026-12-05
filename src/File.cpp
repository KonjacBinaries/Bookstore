#include "File.hpp"
#include "Data.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>

namespace FileSystem {
    namespace {
        // 此处未描述FileSystem专用配置文件
        constexpr const char *const FileName[] = {
            "user_info.bin", // 用户信息（按user_id排序）
            "user_block.bin" // 用户块（存储用于块状链表的索引）
        }; // 与FileSystem.hpp中的FileID维持同步
        constexpr const char *const Recycle[] = {
            "user_info.recycle",
            "user_block.recycle"
        }; // 空间回收
    }
    
    FileIO::FileIO() {
        std::fstream config("config.ini", std::ios::in);
        Data::first_run = !config;
        if (Data::first_run) {
            std::ofstream create_config("config.ini", std::ios::out);
            for (std::size_t id = 0; id < file_count; ++id) {
                create_config << "0 0\n";
                std::ofstream create_file(FileName[id], std::ios::out);
            }
            config.open("config.ini", std::ios::in);
        }
        for (std::size_t id = 0; id < file_count; ++id) {
            file_stream_[id].open(FileName[id], std::ios::binary | std::ios::in | std::ios::out);
            if (is_recycle_mode) {
                recycle_stream_[id].open(Recycle[id], std::ios::binary | std::ios::in | std::ios::out);
            }
            config >> last_free_index_[id] >> recycled_index_count_[id];
        }
        config.close();
    }
    FileIO::~FileIO() {
        std::fstream config("config.ini", std::ios::out);
        for (std::size_t id = 0; id < file_count; ++id) {
            if (is_recycle_mode) {
                recycle_stream_[id].close();
            }
            file_stream_[id].close();
            config << last_free_index_[id] << ' ' << recycled_index_count_[id] << '\n';
        }
        config.close();
    }
} // namespace FileSystem