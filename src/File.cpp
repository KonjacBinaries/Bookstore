#include "File.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>

namespace File {

bool FileIO::first_run_ = false;
std::size_t FileIO::file_io_count_ = 0;
std::fstream FileIO::file_stream_[FileConfig::file_count]{};
std::fstream FileIO::recycle_stream_[FileConfig::file_count]{};
std::size_t FileIO::first_free_index_[FileConfig::file_count]{};
std::size_t FileIO::recycled_index_count_[FileConfig::file_count]{};

FileIO::FileIO() {
    if (file_io_count_ == 0) {
        std::fstream config("config.ini", std::ios::in);
        first_run_ = !config;
        if (first_run_) {
            std::ofstream create_config("config.ini", std::ios::out);
            for (std::size_t id = 0; id < FileConfig::file_count; ++id) {
                create_config << "1 0\n";  // index 0 用于存储表头等信息
                std::ofstream create_file(FileConfig::FileName[id], std::ios::out);
                create_file.close();
                if (FileConfig::is_recycle_mode[id]) {
                    std::ofstream create_recycle(FileConfig::Recycle[id], std::ios::out);
                    create_recycle.close();
                }
            }
            create_config.close();
            config.open("config.ini", std::ios::in);
        }
        for (std::size_t id = 0; id < FileConfig::file_count; ++id) {
            file_stream_[id].open(FileConfig::FileName[id],
                                  std::ios::binary | std::ios::in | std::ios::out);
            if (FileConfig::is_recycle_mode[id]) {
                recycle_stream_[id].open(FileConfig::Recycle[id],
                                         std::ios::binary | std::ios::in | std::ios::out);
            }
            config >> first_free_index_[id] >> recycled_index_count_[id];
        }
        config.close();
    }
    ++file_io_count_;
}
FileIO::~FileIO() {
    if (file_io_count_ == 1) {
        std::fstream config("config.ini", std::ios::out);
        for (std::size_t id = 0; id < FileConfig::file_count; ++id) {
            if (FileConfig::is_recycle_mode[id]) {
                recycle_stream_[id].close();
            }
            file_stream_[id].close();
            config << first_free_index_[id] << ' ' << recycled_index_count_[id] << '\n';
        }
        config.close();
    }
    --file_io_count_;
}

}  // namespace File