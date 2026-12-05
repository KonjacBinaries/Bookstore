#pragma once

#include "DataSystem.hpp"

#include <cstddef>
#include <fstream>

namespace FileSystem {

    // 此处未描述FileSystem专用配置文件
    enum class FileID : std::size_t {
        user_info, // 用户信息（按user_id排序）
        user_block, // 用户块（存储用于块状链表的索引）
        __END__ // 编号为0-based，__END__恰好表示文件数量
    }; // 与FileSystem.cpp中的FileName维持同步

    constexpr std::size_t file_count = static_cast<std::size_t>(FileID::__END__);
    
    class FileIO final { // IO端口
    public:
        FileIO();
        ~FileIO();

        // 防止多个FileIO对象基于自己的last_free_index_反复覆写同一位置
        
        FileIO(const FileIO &other) = delete;
        FileIO(FileIO &&other) = delete;
        FileIO &operator=(const FileIO &other) = delete;
        FileIO &operator=(FileIO &&other) = delete;
    private:
        static bool is_initialized;
        std::fstream file_stream_[file_count];
        std::size_t last_free_index_[file_count]; // 最后的从未写入数据的坐标（而不是地址）
    };
} // namespace FileSystem