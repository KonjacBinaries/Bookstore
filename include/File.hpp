#pragma once
/**
 * File.hpp
 * 负责管理磁盘读写和空间分配
 */

#include <cstddef>
#include <fstream>
#include <iostream>
namespace File {
// 此处未描述File专用配置文件
namespace FileConfig {

enum class FileID : std::size_t {
    user_block,  // 用户信息块
    user_index,  // 用户块的索引
    book_block,  // 图书信息块
    book_index,  // 图书块的索引
    book_trait_block,
    book_trait_index,
    finance_block,
    finance_index,
    __END__  // 编号为0-based，__END__恰好表示文件数量
};  // 与File.cpp中的FileName维持同步
constexpr std::size_t file_count = static_cast<std::size_t>(FileID::__END__);

constexpr const char *const FileName[] = {"user_block.bin",       "user_index.bin",
                                          "book_block.bin",       "book_index.bin",
                                          "book_trait_block.bin", "book_trait_index.bin",
                                          "finance_block.bin",    "finance_index.bin"};  // 文件名

constexpr const char *const Recycle[] = {"user_block.idx",       "user_index.idx",
                                         "book_block.idx",       "book_index.idx",
                                         "book_trait_block.idx", "book_trait_index.idx",
                                         "finance_block.idx",    "finance_index.idx"};  // 空间回收
constexpr bool is_recycle_mode[] = {true, false, true,  false,
                                    true, false, false, false};  // 是否启用回收

}  // namespace FileConfig

class FileIO final {
public:
    FileIO();
    ~FileIO();

    // 向index写入object。调用方必须保证index合法，也必须保证调用的数据始终为同一类型。
    // 如果调用方不保证调用的数据始终为同一类型，那么正确性由调用方自行保证。
    template <FileConfig::FileID file, typename T>
    void Write(std::size_t index, const T &object) {
        std::size_t id = static_cast<std::size_t>(file);
        file_stream_[id].seekp(sizeof(T) * index, std::ios::beg);
        file_stream_[id].write(reinterpret_cast<const char *>(&object), sizeof(T));
    }
    // 从index读出object。调用方必须保证index合法，也必须保证调用的数据始终为同一类型。
    // 如果调用方不保证调用的数据始终为同一类型，那么正确性由调用方自行保证。
    template <FileConfig::FileID file, typename T>
    void Read(std::size_t index, T &object) {
        std::size_t id = static_cast<std::size_t>(file);
        file_stream_[id].seekg(sizeof(T) * index, std::ios::beg);
        file_stream_[id].read(reinterpret_cast<char *>(&object), sizeof(T));
    }
    // 申请一个index
    template <FileConfig::FileID file>
    std::size_t Apply() {
        std::size_t id = static_cast<std::size_t>(file);
        if (FileConfig::is_recycle_mode[id] && recycled_index_count_[id]) {
            --recycled_index_count_[id];
            std::size_t temp = 0;
            recycle_stream_[id].seekg(sizeof(std::size_t) * recycled_index_count_[id],
                                      std::ios::beg);
            recycle_stream_[id].read(reinterpret_cast<char *>(&temp), sizeof(std::size_t));
            return temp;
        }
        return first_free_index_[id]++;
    }
    // 释放一个index。调用方必须保证index合法
    template <FileConfig::FileID file>
    void Release(std::size_t index) {
        std::size_t id = static_cast<std::size_t>(file);
        if (FileConfig::is_recycle_mode[id]) {
            recycle_stream_[id].seekp(sizeof(std::size_t) * recycled_index_count_[id],
                                      std::ios::beg);
            recycle_stream_[id].write(reinterpret_cast<const char *>(&index), sizeof(std::size_t));
            ++recycled_index_count_[id];
            return;
        }
    }
    // 重置文件状态（内容不清空）
    template <FileConfig::FileID file>
    void Reset() {
        std::size_t id = static_cast<std::size_t>(file);
        first_free_index_[id] = 1;
        recycled_index_count_[id] = 0;
    }

    // 之所以不把这个函数声明为static，是为了防止在没有任何FileIO对象构造的情况下，first_run_就被访问
    bool isFirstRun() const {
        return first_run_;
    }

    // FileIO对象原则上不允许复制
    FileIO(const FileIO &other) = delete;
    FileIO(FileIO &&other) = delete;
    FileIO &operator=(const FileIO &other) = delete;
    FileIO &operator=(FileIO &&other) = delete;

private:
    static bool first_run_;
    static std::size_t file_io_count_;
    static std::fstream file_stream_[FileConfig::file_count];
    static std::fstream recycle_stream_[FileConfig::file_count];
    static std::size_t
        first_free_index_[FileConfig::file_count];  // 首个可用下标（要求从未被数据写入）
    static std::size_t recycled_index_count_[FileConfig::file_count];  // 回收的下标
};

}  // namespace File