#pragma once
/**
 * File.hpp
 * 负责管理磁盘读写和空间分配
 */

#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace File {
// 此处未描述File专用配置文件
enum class FileID : std::size_t {
    user_block, // 用户信息块
    user_index, // 用户块的索引
    __END__ // 编号为0-based，__END__恰好表示文件数量
}; // 与File.cpp中的FileName维持同步
constexpr std::size_t file_count = static_cast<std::size_t>(FileID::__END__);
extern const bool is_recycle_mode[file_count];

class FileIO final { // IO端口，调用方只允许创建一个FileIO对象
public:
    FileIO();
    ~FileIO();

    // 向index写入object。调用方必须保证index合法，也必须保证调用的数据始终为同一类型。
    template <FileID file, typename T>
    void Write(std::size_t index, const T &object) {
        std::size_t id = static_cast<std::size_t>(file);
        if ((!file_stream_[id].seekp(sizeof(T) * index, std::ios::beg))
            || (!file_stream_[id].write(reinterpret_cast<const char *>(&object), sizeof(T)))) {
                throw std::runtime_error("[Error] Fail to write.");
        }
    }
    // 从index读出object。调用方必须保证index合法，也必须保证调用的数据始终为同一类型。
    template <FileID file, typename T>
    void Read(std::size_t index, T &object) {
        std::size_t id = static_cast<std::size_t>(file);
        if ((!file_stream_[id].seekg(sizeof(T) * index, std::ios::beg))
            || (!file_stream_[id].read(reinterpret_cast<char *>(&object), sizeof(T)))) {
                throw std::runtime_error("[Error] Fail to read.");
        }
    }
    // 申请一个index
    template <FileID file>
    std::size_t Apply() {
        std::size_t id = static_cast<std::size_t>(file);
        if (is_recycle_mode[id] && recycled_index_count_[id]) {
            --recycled_index_count_[id];
            std::size_t temp = 0;
            if ((!recycle_stream_[id].seekg(sizeof(std::size_t) * recycled_index_count_[id], std::ios::beg))
                || (!recycle_stream_[id].read(reinterpret_cast<char *>(&temp), sizeof(std::size_t)))) {
                throw std::runtime_error("[Error] Fail to recycle.");
            }
            return temp;
        }
        return first_free_index_[id]++;
    }
    // 释放一个index。调用方必须保证index合法
    template <FileID file>
    void Release(std::size_t index) {
        std::size_t id = static_cast<std::size_t>(file);
        if (is_recycle_mode[id]) {
            if ((!recycle_stream_[id].seekp(sizeof(std::size_t) * recycled_index_count_[id], std::ios::beg))
                || (!recycle_stream_[id].write(reinterpret_cast<const char *>(&index), sizeof(std::size_t)))) {
                throw std::runtime_error("[Error] Fail to recycle.");
            }
            ++recycled_index_count_[id];
            return;
        }
    }
    // 重置文件状态（内容不清空）
    template <FileID file>
    void Reset() {
        std::size_t id = static_cast<std::size_t>(file);
        first_free_index_[id] = 1;
        recycled_index_count_[id] = 0;
    }

    // 防止多个FileIO对象基于自己的last_free_index_反复覆写同一位置
    FileIO(const FileIO &other) = delete;
    FileIO(FileIO &&other) = delete;
    FileIO &operator=(const FileIO &other) = delete;
    FileIO &operator=(FileIO &&other) = delete;
private:
    std::fstream file_stream_[file_count];
    std::fstream recycle_stream_[file_count];
    std::size_t first_free_index_[file_count]; // 首个可用下标（要求从未被数据写入）
    std::size_t recycled_index_count_[file_count]; // 回收的下标
};

} // namespace File