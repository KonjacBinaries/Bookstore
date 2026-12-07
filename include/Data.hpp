#pragma once
/**
 * Data.hpp
 * 负责管理用户和图书数据
 * User:
 *  职责在于管理一切用户数据，包括查找、增删，也要维护登录栈
 */

#define DEBUG // 调试开关

#include "File.hpp"

#include <map>
#include <variant>

#ifdef DEBUG
#include <iostream>
using std::cout;
#endif

namespace Data {

extern bool first_run;
extern File::FileIO FileIO;

namespace Storage {

template <typename Key, typename Value, // 键类型和值类型（Key需要重载小于号）
          File::FileID BlockFile, // 存储信息块的文件
          File::FileID IndexFile, // 存储块索引的文件
          std::size_t BlockCapacity = 32> // 单块数据量（实际上是触发分裂的数据量），不得低于2
class Map { // 块状映射
protected:
    struct Unit {
        Key key_{};

        // Set模式下，Value是空类型std::monostate
        // 为了防止这个空value_被强制对齐到 sizeof(Key)，写一个属性说明符
        // 这样，编译器就可以把空value_叠到key_上，不再额外产生空间开销
        [[no_unique_address]] Value value_{};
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
private:

    #ifdef DEBUG
    friend int main();
    #endif
    // 把恰好填满的一组index和block分开，传入的参数存储先前的数据。要求index已经被移出map。
    void Split(Index &index, Block &block);
    // 合并。要求两组数据已经从map移除，合并总大小不得达到或超过BlockCapacity。顺序是this->right
    void Merge(Index &index, Block &block, Index &right_index, Block &right_block);
    // 标准化 
    void Normalize();
    // 单迭代器合并（调用时，Map必须已经处于稳定状态（不存在待写回的数据））
    void IteratorMerge(typename std::map<Key, Index>::iterator this_it) {
        Index index = this_it->second;
        // 向右并块
        auto next_it = std::next(this_it);
        if (next_it != max_key_to_index.end()) {
            Index right_index = next_it->second;
            if (index.data_count_ + right_index.data_count_ < BlockCapacity) {\
                Block Temp;
                Block right_block;
                FileIO.Read<BlockFile>(index.block_index_, Temp);
                FileIO.Read<BlockFile>(right_index.block_index_, right_block);
                max_key_to_index.erase(max_key_to_index.erase(this_it)); // 删除这两块
                Merge(index, Temp, right_index, right_block);
                this_it = max_key_to_index.find(index.max_key_);
            }
        }

        // 向左并块
        if (this_it != max_key_to_index.begin()) {
            auto prev_it = std::prev(this_it);
            Index left_index = prev_it->second;
            if (left_index.data_count_ + index.data_count_ < BlockCapacity) {
                Block Temp;
                Block left_block;
                FileIO.Read<BlockFile>(index.block_index_, Temp);
                FileIO.Read<BlockFile>(left_index.block_index_, left_block);
                max_key_to_index.erase(max_key_to_index.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, Temp);
            }
        }

        // 由于Map本身已处于稳定状态，这里不需要额外处理
    };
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
            if (cncn != max_key_to_index.size()) cout << "\n     |||\n";
            else cout << "\n";
        }
    }
    #endif

    Map() {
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
    virtual ~Map() {
        FileIO.Reset<IndexFile>(); // 重置空闲指针状态
        std::size_t count = 0;
        for (auto &[max_key, index] : max_key_to_index) {
            ++count;
            FileIO.Write<IndexFile>(FileIO.Apply<IndexFile>(), index); // 按照代码写法，这样恰好是按序插入
        }
        Head.data_count_ = count;
        FileIO.Write<IndexFile>(0, Head);
    }
    // 单键插入
    bool Insert(const Key &key, const Value &value);

    // 单键删除
    bool Erase(const Key &key);

    // 闭区间删除
    void Truncate(const Key &left_key, const Key &right_key);

    // 单键查询
    bool Find(const Key &key, Value &value);

    // 处理闭区间数据（不得在method里操作Map）
    void Process(const Key &left_key, const Key &right_key,
                 void (*method)(const Key &key, const Value &value));

    // 单键修改
    bool Modify(const Key &key, const Value &value);
};

// 可以选择不填值类型，相当于没有值类型，这就变成了set
template <typename Key, // 键类型（Key需要重载小于号）
          File::FileID BlockFile, // 存储信息块的文件
          File::FileID IndexFile, // 存储块索引的文件
          std::size_t BlockCapacity = 256> // 单块数据量（实际上是触发分裂的数据量），不得低于2
class Set final : private Map<Key, std::monostate, BlockFile, IndexFile, BlockCapacity> {
    using MonoMap = Map<Key, std::monostate, BlockFile, IndexFile, BlockCapacity>;
public:
    Set() = default; // 自动构造BlockMap
    virtual ~Set() override = default; // 这样会自动清理BlockMap

    bool Insert(const Key &key) {
        return MonoMap::Insert(key, {});
    }

    bool Erase(const Key &key) {
        return MonoMap::Erase(key);
    }

    void Truncate(const Key &left_key, const Key &right_key) {
        MonoMap::Truncate(left_key, right_key);
    }

    // 单键查询
    bool Find(const Key &key) {
        std::monostate ignore{};
        return MonoMap::Find(key, ignore);
    }

    // 区间处理数据（不得在method里操作Set）
    void Process(const Key &left_key, const Key &right_key,
                 void (*method)(const Key &key));
};


template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Split(Index &index, Block &block) {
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

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Merge(Index &index, Block &block, Index &right_index, Block &right_block) {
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

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Normalize() {
    if (max_key_to_index.empty()) {
        return;
    }
    for (auto it = max_key_to_index.begin(); it != max_key_to_index.end();) {
        if (it->second.data_count_ == 0) {
            FileIO.Release<BlockFile>(it->second.block_index_);
            it = max_key_to_index.erase(it);
            continue;
        }
        if (it->second.data_count_ >= BlockCapacity) {
            Index index = it->second; Block block;
            FileIO.Read<BlockFile>(index.block_index_, block);
            max_key_to_index.erase(it);
            Split(index, block);
            it = std::next(max_key_to_index.find(index.max_key_));
        } else {
            ++it;
        }
    }
    for (auto it = max_key_to_index.begin(); it != max_key_to_index.end();) {
        Index index = it->second;
        auto next_it = std::next(it);
        if (next_it == max_key_to_index.end()) {
            break;
        }
        Index right_index = next_it->second;
        if (index.data_count_ + right_index.data_count_ < BlockCapacity) {
            Block block, right_block;
            FileIO.Read<BlockFile>(index.block_index_, block);
            FileIO.Read<BlockFile>(right_index.block_index_, right_block);
            max_key_to_index.erase(max_key_to_index.erase(it)); // 删除这两块
            Merge(index, block, right_index, right_block);
            it = max_key_to_index.find(index.max_key_); // 试图连续合成
        } else {
            ++it;
        }
    }
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Insert(const Key &key, const Value &value) {
    if (max_key_to_index.empty()) { // 不存在原始块，首次插入
        Index Temp{key, key, 1, FileIO.Apply<BlockFile>()};
        TempW.data_[0] = Unit{key, value};
        FileIO.Write<BlockFile>(Temp.block_index_, TempW);
        max_key_to_index.emplace(Temp.max_key_, Temp);
        return true;
    } 
    auto it = max_key_to_index.lower_bound(key);
    if (it != max_key_to_index.end()) {
        if ((!(key < it->first)) && (!(it->first < key))) {
            return false;
        } // 重复插入
        Index index = it->second;
        FileIO.Read<BlockFile>(index.block_index_, TempR);
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < TempR.data_[i].key_)) && (!(TempR.data_[i].key_ < key))) {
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
            if (waiting && key < TempR.data_[i].key_) {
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
        Key pre_max_key = index.max_key_;
        Split(index, TempW);
        it = max_key_to_index.find(index.max_key_);
        IteratorMerge(it);
        it = max_key_to_index.find(pre_max_key);
        IteratorMerge(it);
        return true;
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
    Key pre_max_key = index.max_key_;
    Split(index, TempR);
    it = max_key_to_index.find(index.max_key_);
    IteratorMerge(it);
    it = max_key_to_index.find(pre_max_key);
    IteratorMerge(it);
    return true;
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Erase(const Key &key) {
    auto it = max_key_to_index.lower_bound(key);
    if (it != max_key_to_index.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        FileIO.Read<BlockFile>(index.block_index_, TempR); // 读出块的数据
        bool find_this = false;
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < TempR.data_[i].key_)) && (!(TempR.data_[i].key_ < key))) { // 找到了
                if (i == 0 && i + 1 < index.data_count_) { // 删最小值，更新最小值
                    index.min_key_ = TempR.data_[i + 1].key_;
                }
                if (i + 1 ==  index.data_count_ && i >= 1) { // 删最大值，更新最大值
                    index.max_key_ = TempR.data_[i - 1].key_;
                }
                find_this = true;
                for (std::size_t j = i + 1; j < index.data_count_; ++j) {
                    TempR.data_[j - 1] = TempR.data_[j]; // 数据前移
                }
                --index.data_count_; // 执行抹除
                break;
            }
        }
        if (!find_this) {
            return false; // 没有
        }
        // 已经完成了抹除
        if (index.data_count_ == 0) {
            // 不再加回空块
            max_key_to_index.erase(it);
            FileIO.Release<BlockFile>(index.block_index_); // 释放空块的空间
            return true;
        } // 空块直接抹除

        // 向右并块
        auto next_it = std::next(it);
        if (next_it != max_key_to_index.end()) {
            Index right_index = next_it->second;
            if (index.data_count_ + right_index.data_count_ < BlockCapacity) {
                Block right_block;
                FileIO.Read<BlockFile>(right_index.block_index_, right_block);
                max_key_to_index.erase(max_key_to_index.erase(it)); // 删除这两块
                Merge(index, TempR, right_index, right_block);
                return true;
            }
        }

        // 向左并块
        if (it != max_key_to_index.begin()) {
            auto prev_it = std::prev(it);
            Index left_index = prev_it->second;
            if (left_index.data_count_ + index.data_count_ < BlockCapacity) {
                Block left_block;
                FileIO.Read<BlockFile>(left_index.block_index_, left_block);
                max_key_to_index.erase(max_key_to_index.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, TempR);
                return true;
            }
        }

        // 不并块
        max_key_to_index.erase(it);
        max_key_to_index.emplace(index.max_key_, index);
        FileIO.Write<BlockFile>(index.block_index_, TempR);
        return true;
    }
    return false; // 过大了
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Truncate(const Key &left_key, const Key &right_key) {
    // 处理删除
    for (auto it = max_key_to_index.lower_bound(left_key); it != max_key_to_index.end();) {
        // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 完全被包含
        if ((!(it->second.min_key_ < left_key)) && (!(right_key < it->second.max_key_))) {
            it->second.data_count_ = 0;
            FileIO.Release<BlockFile>(it->second.block_index_); // 释放空间
            it = max_key_to_index.erase(it);
            continue;
        }
        // 部分相交
        Index index = it->second;
        max_key_to_index.erase(it);
        FileIO.Read<BlockFile>(index.block_index_, TempR);
        std::size_t count = 0;
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if (TempR.data_[i].key_ < left_key || right_key < TempR.data_[i].key_) {
                TempW.data_[count++] = TempR.data_[i];
            }
        }
        index.data_count_ = count;
        if (count) {
            index.min_key_ = TempW.data_[0].key_;
            index.max_key_ = TempW.data_[count - 1].key_;
        }
        FileIO.Write<BlockFile>(index.block_index_, TempW);
        max_key_to_index.emplace(index.max_key_, index);
        it = std::next(max_key_to_index.find(index.max_key_));
    }

    // 处理右边界块
    auto it = max_key_to_index.lower_bound(right_key);
    if (it != max_key_to_index.end()) {
        IteratorMerge(it);
    }
    // 处理左边界块
    it = max_key_to_index.lower_bound(right_key); // 可能是end，这个时候只有左边界块
    if (it != max_key_to_index.begin()) {
        IteratorMerge(--it);
    }
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Find(const Key &key, Value &value) {
    auto it = max_key_to_index.lower_bound(key);
    if (it != max_key_to_index.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        Block block;
        FileIO.Read<BlockFile>(index.block_index_, block);
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < block.data_[i].key_)) && (!(block.data_[i].key_ < key))) {
                value = block.data_[i].value_;
                return true;
            }
        }
    }
    return false;
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Process(const Key &left_key, const Key &right_key,
                                                              void (*method)(const Key &key, const Value &value)) {
    for (auto it = max_key_to_index.lower_bound(left_key); it != max_key_to_index.end();) {
        // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 有交
        Index index = it->second;
        FileIO.Read<BlockFile>(index.block_index_, TempR);
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(TempR.data_[i].key_ < left_key)) && (!(right_key < TempR.data_[i].key_)) ) {
                method(TempR.data_[i].key_, TempR.data_[i].value_);
            }
        }
        ++it;
    }
    return;
}


template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity>::Modify(const Key &key, const Value &value) {
    auto it = max_key_to_index.lower_bound(key);
    if (it != max_key_to_index.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        Block block;
        FileIO.Read<BlockFile>(index.block_index_, block);
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < block.data_[i].key_)) && (!(block.data_[i].key_ < key))) {
                block.data_[i].value_ = value;
                FileIO.Write<BlockFile>(index.block_index_, block);
                return true;
            }
        }
    }
    return false;
}

template <typename Key,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity>
void Set<Key, BlockFile, IndexFile, BlockCapacity>::Process(const Key &left_key, const Key &right_key,
                                                            void (*method)(const Key &key)) {
    using MonoMap = Map<Key, std::monostate, BlockFile, IndexFile, BlockCapacity>;
    for (auto it = MonoMap::max_key_to_index.lower_bound(left_key); it != MonoMap::max_key_to_index.end();) {
    // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 有交
        typename MonoMap::Index index = it->second;
        FileIO.Read<BlockFile>(index.block_index_, MonoMap::TempR);
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(MonoMap::TempR.data_[i].key_ < left_key)) && (!(right_key < MonoMap::TempR.data_[i].key_)) ) {
                method(MonoMap::TempR.data_[i].key_);
            }
        }
        ++it;
    }
}

} // namespace Storage



} // namespace Data
