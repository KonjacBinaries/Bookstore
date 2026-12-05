#include "DataSystem.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>

namespace FileSystem {
    // 此处未描述FileSystem专用配置文件
    namespace {
        constexpr const char *const FileName[] = {
            "user_info.bin", // 用户信息（按user_id排序）
            "user_block.idx" // 用户块（存储用于块状链表的索引）
        }; // 与FileSystem.hpp中的FileID维持同步
        constexpr std::size_t data_unit_size[file_count] = {
            sizeof(DataUnit::UserInfo),
            sizeof(DataUnit::UserBlock)
        }; // 数据单元的大小
    }
    
    bool FileIO::is_initialized = false;
    FileIO::FileIO() {
        if (is_initialized) {
            throw std::runtime_error("[Error] FileIO already initialized.");
        }
        is_initialized = true;
        std::fstream config("config.ini", std::ios::in);
        DataSystem::first_run = !config;
        if (DataSystem::first_run) {
            std::ofstream create_config("config.ini", std::ios::out);
            for (std::size_t id = 0; id < file_count; ++id) {
                create_config << 0 << '\n';
                std::ofstream create_file(FileName[id], std::ios::out);
            }
            config.open("config.ini", std::ios::in);
        }
        for (std::size_t id = 0; id < file_count; ++id) {
            file_stream_[id].open(FileName[id], std::ios::binary | std::ios::in | std::ios::out);
            config >> last_free_index_[id];
        }
        config.close();
    }
    FileIO::~FileIO() {
        for (std::size_t id = 0; id < file_count; ++id) {
            file_stream_[id].close();
        }
    }
} // namespace FileSystem