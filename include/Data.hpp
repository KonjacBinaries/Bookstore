#pragma once
/**
 * Data.hpp
 * 负责管理用户和图书数据
 * User:
 *  职责在于管理一切用户数据，包括查找、增删，也要维护登录栈
 */
#define DEBUG

#include "File.hpp"

#include <map>
#include <vector>

#ifdef DEBUG
#include <iostream>
using std::cout;
#endif

namespace Data {

extern bool first_run;
extern File::FileIO FileIO;
template <typename Key, typename Value, // 键类型和值类型（Key需要重载小于号）
          File::FileID BlockFile, // 存储信息块的文件
          File::FileID IndexFile, // 存储块索引的文件
          std::size_t BlockCapacity = 128> // 单块数据量（实际上是触发分裂的数据量）
class BlockMap { // 块状映射
private:
    struct Unit {
        Key key_{};
        Value value_{};
    };
    struct Block {
        Unit data_[BlockCapacity];
    }TempR, TempW;
    struct Index {
        Key min_key_{}, max_key_{};
        std::size_t data_count_ = 0; // 表头的data_count_存的是Index的数量
        std::size_t block_index_ = 0; // 注意，这里的index是Index对应的Block在BlockFile中的下标
    }Head;
    std::map<Key, Index> max_key_to_index{}; // 用max_key反查索引
    // 把恰好填满的一组index和block分开，传入的参数存储先前的数据。要求index已经被移出map。
    void Split(Index &index, Block &block) {
        Index new_index;
        Block new_block;
        index.data_count_ = BlockCapacity >> 1;
        new_index.data_count_ = BlockCapacity - index.data_count_;

        new_index.max_key_ = index.max_key_;
        new_index.min_key_ = block.data_[index.data_count_].key_;
        index.max_key_ = block.data_[index.data_count_ - 1].key_;

        new_index.block_index_ = FileIO.Apply<BlockFile>(); // 申请一个block存储
        for (std::size_t i = 0; i < new_index.data_count_; ++i) {
            new_block.data_[i] = block.data_[index.data_count_ + i];
        }
        
        FileIO.Write<BlockFile>(index.block_index_, block);
        FileIO.Write<BlockFile>(new_index.block_index_, new_block);

        max_key_to_index.emplace(index.max_key_, index);
        max_key_to_index.emplace(new_index.max_key_, new_index);
    }
    // 合并。要求两组数据已经从map移除，合并总大小不得达到或超过BlockCapacity。顺序是this->right
    void Merge(Index &index, Block &block, Index &right_index, Block &right_block) {
        // min_key_不变
        index.max_key_ = right_index.max_key_; // 更新max_key_
        // block_index_以index的数据为准，不变
        for (std::size_t i = 0; i < right_index.data_count_; ++i) {
            block.data_[index.data_count_ + i] = right_block.data_[i];
        }
        index.data_count_ += right_index.data_count_;

        FileIO.Release<BlockFile>(right_index.block_index_); // 释放右块
        FileIO.Write<BlockFile>(index.block_index_, block);

        max_key_to_index.emplace(index.max_key_, index);
    }
public:
    #ifdef DEBUG
    void Output() {
        if (max_key_to_index.empty()) {
            cout << "滚木\n";
            return;
        }
        std::size_t cncn = 0;
        for (auto [max_key, index] : max_key_to_index) {
            ++cncn;
            cout << "[Key Range: " << index.min_key_ << " ~ " << index.max_key_ << ", Data Count: " << index.data_count_ << ", Block Index: " << index.block_index_ << "] : ";
            Block dede;
            FileIO.Read<BlockFile>(index.block_index_, dede);
            for (std::size_t i = 0; i < index.data_count_; ++i) {
                cout << "(" << dede.data_[i].key_ << ", " << dede.data_[i].value_ << ")";
                if (i + 1 < index.data_count_) {
                    cout << " -> ";
                }
            }
            if (cncn != max_key_to_index.size()) cout << "\n     | |\n";
            else cout << "\n";
        }
    }
    #endif
    BlockMap() {
        if (first_run) {
            FileIO.Write<IndexFile>(0, Index{});
        }
        FileIO.Read<IndexFile>(0, Head); // 表头
        max_key_to_index.clear();
        for (std::size_t index = 1; index <= Head.data_count_; ++index) {
            Index temp;
            FileIO.Read<IndexFile>(index, temp);
            max_key_to_index.emplace(temp.max_key_, temp);
        }
    }
    ~BlockMap() {
        FileIO.Reset<IndexFile>(); // 重置空闲指针状态
        std::size_t count = 0;
        for (auto &[max_key, index] : max_key_to_index) {
            ++count;
            FileIO.Write<IndexFile>(FileIO.Apply<IndexFile>(), index); // 按照代码写法，这样恰好是按序插入
        }
        Head.data_count_ = count;
        FileIO.Write<IndexFile>(0, Head);
    }
    bool Insert(const Key &key, const Value &value) {
        if (max_key_to_index.empty()) { // 不存在原始块，首次插入
            Index Temp{key, key, 1, FileIO.Apply<BlockFile>()};
            TempW.data_[0] = Unit{key, value};
            FileIO.Write<BlockFile>(Temp.block_index_, TempW);
            max_key_to_index.emplace(Temp.max_key_, Temp);
            return true;
        } 
        auto it = max_key_to_index.begin();
        while (it != max_key_to_index.end()) {
            if (key == it->first) {
                return false;
            } // 重复插入
            if (key < it->first) { // 定位成功
                Index index = it->second;
                FileIO.Read<BlockFile>(index.block_index_, TempR);
                for (std::size_t i = 0; i < index.data_count_; ++i) {
                    if (TempR.data_[i].key_ == key) {
                        return false;
                    } // 重复插入
                }
                bool waiting = true;
                std::size_t point = 0;
                if (key < index.min_key_) {
                    index.min_key_ = key;
                }
                // 由于被分入了这个块，易见必然会出现小于->大于的突变
                for (std::size_t i = 0; i < index.data_count_; ++i) {
                    if (waiting && TempR.data_[i].key_ > key) {
                        waiting = false;
                        TempW.data_[point++] = Unit{key, value};
                    }
                    TempW.data_[point++] = TempR.data_[i];
                }
                ++index.data_count_;
                if (index.data_count_ < BlockCapacity) {
                    FileIO.Write<BlockFile>(index.block_index_, TempW); // 原index写回
                    it->second = index; // 索引未发生大变化
                    return true; // 插入成功
                } // 不触发分裂
                // 加入以后，恰好满BlockCapacity，触发分裂
                max_key_to_index.erase(it);
                Split(index, TempW);
                return true;
            }
            ++it;
        }
        // 这说明，新的值对的key是最大值
        it = max_key_to_index.end(); --it; // 找到尾块
        // 摘下尾块
        Index index = it->second;
        FileIO.Read<BlockFile>(index.block_index_, TempR);
        max_key_to_index.erase(it);
        TempR.data_[index.data_count_++] = Unit{key, value};
        index.max_key_ = key;

        if (index.data_count_ < BlockCapacity) {
            FileIO.Write<BlockFile>(index.block_index_, TempR); // 原index写回
            max_key_to_index.emplace(index.max_key_, index); // 写回索引
            return true; // 插入成功
        } // 不触发分裂
        Split(index, TempR);
        return true;
    }
    bool Erase(const Key &key, Value &value) { // 自行选择是否回收value

    }
    bool Erase(const Key &key);
    bool Find(const Key &key, Value &value); // 自行选择是否接收value
    bool Find(const Key &key); // 单键查询必须命中
    void Find(const Key &left_key, const Key &right_key, std::vector<Unit> &result);
};

} // namespace Data
