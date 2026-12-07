#pragma once
/**
 * Data.hpp
 * 负责管理用户和图书数据
 * User:
 *  职责在于管理一切用户数据，包括查找、增删，也要维护登录栈
 */

#include <cstddef>
#define DEBUG // 调试开关，记得关掉

#include "File.hpp"

#include <map>
#include <variant>
#include <stack>
#include <utility>
#include <algorithm>

#ifdef DEBUG
#include <iostream>
using std::cout;
#endif

namespace Data {

extern bool first_run;
extern File::FileIO FileIO;

namespace Storage {

constexpr std::size_t DefaultBlockCapacity = 128;
constexpr std::size_t DefaultCacheCapacity = 32;

template <typename Block, File::FileID BlockFile, std::size_t CacheCapacity = DefaultCacheCapacity>
class Cache {
private:
    Block cache_slot_[CacheCapacity]{}; // 缓存池
    std::stack<std::size_t> free_slot_index_; // 缓存池中空闲槽位的下标
    std::map<std::size_t, std::size_t> find_slot_index_; // 根据block index查找在缓存池中的下标
    std::size_t least_free_priority_ = 0;
    struct Bijection {
        std::map<std::size_t, std::size_t> left_TO_right_;
        std::map<std::size_t, std::size_t> right_TO_left_;
        Bijection() : left_TO_right_{}, right_TO_left_{} {}
        void Insert(std::size_t left, std::size_t right) {
            left_TO_right_.emplace(left, right);
            right_TO_left_.emplace(right, left);
        }
    }block_index_TO_priority_; // block index 和 priority 互查
    // 不负责判定是否重复加入缓存，只负责强行插入一个slot，所以务必保证block_index不在cache里
    Block &InsertToCache(std::size_t block_index, bool block_is_initialized = true) {
        if (free_slot_index_.empty()) {
            /**
             * Maintain :
             * cache_slot_ OK
             * free_slot_index_ OK
             * find_slot_index_ OK
             * least_free_priority_ OK
             * block_index_TO_priority_ OK
             */
            auto priority_it = block_index_TO_priority_.right_TO_left_.begin(); // priority最小的
            std::size_t block_index = priority_it->second;
            block_index_TO_priority_.left_TO_right_.erase(block_index);
            block_index_TO_priority_.right_TO_left_.erase(priority_it);
            
            auto slot_it = find_slot_index_.find(block_index);
            std::size_t slot_index = slot_it->second;
            find_slot_index_.erase(slot_it);
            
            // 释放缓存
            FileIO.Write<BlockFile>(block_index, cache_slot_[slot_index]);
            free_slot_index_.push(slot_index);
        } // 清理缓存
        /**
         * Maintain :
         * cache_slot_ OK
         * free_slot_index_ OK
         * find_slot_index_ OK
         * least_free_priority_ OK
         * block_index_TO_priority_ OK
         */
        std::size_t slot_index = free_slot_index_.top();
        free_slot_index_.pop();
        find_slot_index_.emplace(block_index, slot_index);
        std::size_t priority = least_free_priority_++;
        block_index_TO_priority_.Insert(block_index, priority);

        // 加载缓存
        if (block_is_initialized) {
            FileIO.Read<BlockFile>(block_index, cache_slot_[slot_index]);
        }
        return cache_slot_[slot_index];
    }
    void FlushPriority(std::size_t block_index) {
        // 更新priority
        /**
         * Maintain :
         * cache_slot_ OK
         * free_slot_index_ OK
         * find_slot_index_ OK
         * least_free_priority_ OK
         * block_index_TO_priority_ OK
         */
        // 删除旧priority
        auto block_it = block_index_TO_priority_.left_TO_right_.find(block_index);
        block_index_TO_priority_.right_TO_left_.erase(block_it->second);
        block_index_TO_priority_.left_TO_right_.erase(block_it);
        // 加入新priority
        block_index_TO_priority_.Insert(block_index, least_free_priority_++);
    }
public:
    Cache() : free_slot_index_(),
              find_slot_index_(),
              least_free_priority_(0),
              block_index_TO_priority_() {
        for (std::size_t slot_index = 0; slot_index < CacheCapacity; ++slot_index) {
            free_slot_index_.push(slot_index);
        } // 加载缓存槽位
    }
    ~Cache() {
        // 释放缓存
        for (auto &[block_index, slot_index] : find_slot_index_) {
            FileIO.Write<BlockFile>(block_index, cache_slot_[slot_index]);
        }
    }

    // 获取Block的引用（危险！可能悬垂引用！仅适用于极少数情况！）
    Block &GetBlock(std::size_t block_index) {
        auto slot_it = find_slot_index_.find(block_index);
        if (slot_it == find_slot_index_.end()) {
            return InsertToCache(block_index); // 加入缓存
        }
        FlushPriority(block_index);
        return cache_slot_[slot_it->second];
    }

    // 读取Block
    Block ReadBlock(std::size_t block_index) {
        return GetBlock(block_index);
    }

    // 写入Block
    void WriteBlock(std::size_t block_index, const Block &block) {
        auto slot_it = find_slot_index_.find(block_index);
        if (slot_it == find_slot_index_.end()) {
            InsertToCache(block_index); // 加入缓存
            slot_it = find_slot_index_.find(block_index);
        }
        FlushPriority(block_index);
        cache_slot_[slot_it->second] = block;
        return;
    }

    // 申请一个Block
    std::size_t ApplyBlock() {
        std::size_t block_index = FileIO.Apply<BlockFile>();
        InsertToCache(block_index, false); // 新Block必然不在cache里，直接insert
        return block_index;
    }

    // 释放文件中的Block，需要确保block_index存在
    void ReleaseBlock(std::size_t block_index) {
        auto block_it = find_slot_index_.find(block_index);
        if (block_it == find_slot_index_.end()) {
            FileIO.Release<BlockFile>(block_index);
            return; // 不在cache中。不需要额外处理
        }
        /**
         * Maintain :
         * cache_slot_ OK
         * free_slot_index_ OK
         * find_slot_index_ OK
         * least_free_priority_ OK
         * block_index_TO_priority_ OK
         */
        std::size_t slot_index = block_it->second;
        find_slot_index_.erase(block_it);
        free_slot_index_.push(slot_index);
        auto index_it = block_index_TO_priority_.left_TO_right_.find(block_index);
        std::size_t priority = index_it->second;
        block_index_TO_priority_.left_TO_right_.erase(index_it);
        block_index_TO_priority_.right_TO_left_.erase(priority);
        FileIO.Release<BlockFile>(block_index);
    }
};
template <typename Key, typename Value, // 键类型和值类型（Key需要重载小于号）
          File::FileID BlockFile, // 存储信息块的文件
          File::FileID IndexFile, // 存储块索引的文件
          std::size_t BlockCapacity = DefaultBlockCapacity, // 单块数据量（实际上是触发分裂的数据量），不得低于2
          std::size_t CacheCapacity = DefaultCacheCapacity> // 缓存块数，不得低于4
class Map { // 块状映射
    static_assert(BlockCapacity >= 2);
    static_assert(CacheCapacity >= 4);
protected:
    struct Unit {
        Key key_;

        // Set模式下，Value是空类型std::monostate
        // 为了防止这个空value_被强制对齐到 sizeof(Key)，写一个属性说明符
        // 这样，编译器就可以把空value_叠到key_上，不再额外产生空间开销
        [[no_unique_address]] Value value_;
    };
    struct Block {
        Unit data_[BlockCapacity];
    };
    struct Index {
        Key min_key_, max_key_;
        std::size_t data_count_ = 0; // 表头的data_count_存的是Index的数量
        std::size_t block_index_ = 0; // 注意，这里的index是Index对应的Block在BlockFile中的下标
    }Head_;
    std::map<Key, Index> max_key_to_index_; // 用max_key反查索引
    Cache<Block, BlockFile, CacheCapacity> cache_;
    
    // 控制并块阈值
    const double scale_factor_ = 0.85; // 防止分块、并块震荡
private:

    #ifdef DEBUG
    friend int main();
    #endif
    // 把恰好填满的一组index和block分开，传入的参数存储先前的数据。要求index已经被移出map。
    // 额外要求，block必须是对文件里的块的引用！！！
    // Split不会改动block，但是会申请一个新的Block
    // 由于约定cache的槽位数至少是4，所以只要调用Split之前使用GetBlock来刷新一下Block的优先级，就能确保不出现悬垂引用。
    void Split(Index &index, Block &block);
    // 合并。要求两组数据已经从map移除，合并总大小不得达到或超过BlockCapacity。顺序是this->right
    // 额外要求，block和right_block必须是对文件里的块的引用！！！
    // Merge只会向block里写入数据，然后释放right_block，不涉及优先级变动与缓存更新，相对安全。
    void Merge(Index &index, Block &block, Index &right_index, Block &right_block);
    // 标准化 
    void Normalize();
    // 单迭代器合并（调用时，Map必须已经处于稳定状态（不存在待写回的数据））
    void IteratorMerge(typename std::map<Key, Index>::iterator this_it) {
        Index index = this_it->second;
        // 向右并块
        auto next_it = std::next(this_it);
        if (next_it != max_key_to_index_.end()) {
            Index right_index = next_it->second;
            if (index.data_count_ + right_index.data_count_ < BlockCapacity * scale_factor_) {
                Block &right_block = cache_.GetBlock(right_index.block_index_);
                Block &left_block = cache_.GetBlock(index.block_index_);
                // 上面必须先刷右，再刷左。因为最终数据会写入左块，要确保左块有最高优先级。
                max_key_to_index_.erase(max_key_to_index_.erase(this_it)); // 删除这两块
                Merge(index, left_block, right_index, right_block);
                this_it = max_key_to_index_.find(index.max_key_);
            }
        }

        // 向左并块
        if (this_it != max_key_to_index_.begin()) {
            auto prev_it = std::prev(this_it);
            Index left_index = prev_it->second;
            if (left_index.data_count_ + index.data_count_ < BlockCapacity * scale_factor_) {
                Block &right_block = cache_.GetBlock(index.block_index_);
                Block &left_block = cache_.GetBlock(left_index.block_index_);
                // 顺序理由同上
                max_key_to_index_.erase(max_key_to_index_.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, right_block);
            }
        }

        // 由于Map本身已处于稳定状态，这里不需要额外处理
    };
public:

    #ifdef DEBUG
    void Output() {
        if (max_key_to_index_.empty()) {
            cout << "滚木\n";
            return;
        }
        std::size_t cncn = 0;
        for (auto [max_key, index] : max_key_to_index_) {
            ++cncn;
            cout << "[Key Range: " << index.min_key_ << " ~ " << index.max_key_ << ", Data Count: " << index.data_count_ << ", Block Index: " << index.block_index_ << "] : ";
            Block dede = cache_.ReadBlock(index.block_index_);
            for (std::size_t i = 0; i < index.data_count_; ++i) {
                cout << "(" << dede.data_[i].key_ << ", " << dede.data_[i].value_ << ")";
                if (i + 1 < index.data_count_) {
                    cout << " -> ";
                }
            }
            if (cncn != max_key_to_index_.size()) cout << "\n     |||\n";
            else cout << "\n";
        }
    }
    #endif

    Map() : max_key_to_index_(), cache_() {
        if (first_run) {
            FileIO.Write<IndexFile>(0, Index{Key{}, Key{}, 0, 0});
        }
        FileIO.Read<IndexFile>(0, Head_); // 表头
        for (std::size_t index = 1; index <= Head_.data_count_; ++index) {
            Index temp;
            FileIO.Read<IndexFile>(index, temp);
            max_key_to_index_.emplace(temp.max_key_, temp);
        }
    }
    virtual ~Map() {
        FileIO.Reset<IndexFile>(); // 重置空闲指针状态
        std::size_t count = 0;
        for (auto &[max_key, index] : max_key_to_index_) {
            ++count;
            FileIO.Write<IndexFile>(FileIO.Apply<IndexFile>(), index); // 按照代码写法，这样恰好是按序插入
        }
        Head_.data_count_ = count;
        FileIO.Write<IndexFile>(0, Head_);
        // cache_ 会自动析构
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
          std::size_t BlockCapacity = DefaultBlockCapacity, // 单块数据量（实际上是触发分裂的数据量），不得低于2
          std::size_t CacheCapacity = DefaultCacheCapacity> // 缓存块数，不得低于4
class Set final : private Map<Key, std::monostate, BlockFile, IndexFile, BlockCapacity, CacheCapacity> {
    using MonoMap = Map<Key, std::monostate, BlockFile, IndexFile, BlockCapacity, CacheCapacity>;
public:
    Set() = default; // 自动构造Map
    virtual ~Set() override = default; // 这样会自动清理Map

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
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Split(Index &index, Block &block) {
    Index new_index;
    index.data_count_ = BlockCapacity >> 1;
    new_index.data_count_ = BlockCapacity - index.data_count_;

    new_index.max_key_ = index.max_key_;
    new_index.min_key_ = block.data_[index.data_count_].key_;
    index.max_key_ = block.data_[index.data_count_ - 1].key_;

    new_index.block_index_ = cache_.ApplyBlock(); // 申请一个block存储
    Block &new_block = cache_.GetBlock(new_index.block_index_);
    for (std::size_t i = 0; i < new_index.data_count_; ++i) {
        new_block.data_[i] = block.data_[index.data_count_ + i];
    }
    // 这里有一个小巧思，虽然没有用WriteBlock来刷new_block的优先级，
    // 但是new_block本来就是最后一个刷的，四舍五入就是调用了WriteBlock

    max_key_to_index_.emplace(index.max_key_, index);
    max_key_to_index_.emplace(new_index.max_key_, new_index);
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Merge(Index &index, Block &block, Index &right_index, Block &right_block) {
    // min_key_不变
    index.max_key_ = right_index.max_key_; // 更新max_key_
    // block_index_以index的数据为准，不变
    for (std::size_t i = 0; i < right_index.data_count_; ++i) {
        block.data_[index.data_count_ + i] = right_block.data_[i];
    }
    index.data_count_ += right_index.data_count_;

    cache_.ReleaseBlock(right_index.block_index_);

    max_key_to_index_.emplace(index.max_key_, index);
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Normalize() {
    if (max_key_to_index_.empty()) {
        return;
    }
    for (auto it = max_key_to_index_.begin(); it != max_key_to_index_.end();) {
        if (it->second.data_count_ == 0) {
            cache_.ReleaseBlock(it->second.block_index_);
            it = max_key_to_index_.erase(it);
            continue;
        }
        if (it->second.data_count_ >= BlockCapacity) {
            Index index = it->second;
            Block &block = cache_.GetBlock(index.block_index_);
            max_key_to_index_.erase(it);
            Split(index, block);
            it = std::next(max_key_to_index_.find(index.max_key_));
        } else {
            ++it;
        }
    }
    for (auto it = max_key_to_index_.begin(); it != max_key_to_index_.end();) {
        Index index = it->second;
        auto next_it = std::next(it);
        if (next_it == max_key_to_index_.end()) {
            break;
        }
        Index right_index = next_it->second;
        if (index.data_count_ + right_index.data_count_ < BlockCapacity * scale_factor_) {
            Block &right_block = cache_.GetBlock(right_index.block_index_);
            Block &left_block = cache_.GetBlock(index.block_index_);
            max_key_to_index_.erase(max_key_to_index_.erase(it)); // 删除这两块
            Merge(index, left_block, right_index, right_block);
            it = max_key_to_index_.find(index.max_key_); // 试图连续合成
        } else {
            ++it;
        }
    }
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Insert(const Key &key, const Value &value) {
    if (max_key_to_index_.empty()) { // 不存在原始块，首次插入
        Index temp_index{key, key, 1, cache_.ApplyBlock()};
        Block &temp_block = cache_.GetBlock(temp_index.block_index_);
        temp_block.data_[0] = Unit{key, value};
        max_key_to_index_.emplace(temp_index.max_key_, temp_index);
        return true;
    } 
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        if ((!(key < it->first)) && (!(it->first < key))) {
            return false;
        } // 重复插入
        Index index = it->second;
        Block &this_block = cache_.GetBlock(index.block_index_);
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < this_block.data_[i].key_)) && (!(this_block.data_[i].key_ < key))) {
                return false;
            } // 重复插入
        }
        if (key < index.min_key_) {
            index.min_key_ = key;
        }
        // 最开始的状态必然是key < 数据的key
        for (std::size_t i = index.data_count_; ; --i) {
            // 如果剩下的都比key大，或者找到了第一个比key小的，就插入
            if ((i == 0) || (this_block.data_[i - 1].key_ < key)) {
                this_block.data_[i] = Unit{key, value};
                break;
            } 
            this_block.data_[i] = this_block.data_[i - 1];
        }
        ++index.data_count_;
        if (index.data_count_ < BlockCapacity) {
            it->second = index; // 索引未发生大变化
            return true; // 插入成功
        } // 不触发分裂

        // 加入以后，恰好满BlockCapacity，触发分裂
        max_key_to_index_.erase(it);
        Key pre_max_key = index.max_key_;
        Split(index, this_block);
        it = max_key_to_index_.find(index.max_key_);
        IteratorMerge(it);
        it = max_key_to_index_.find(pre_max_key);
        IteratorMerge(it);
        return true;
    }
    // 这说明，新的值对的key是最大值

    // 找到尾块
    it = std::prev(max_key_to_index_.end());

    // 摘下尾块
    Index index = it->second;
    Block &this_block = cache_.GetBlock(index.block_index_);
    max_key_to_index_.erase(it);
    this_block.data_[index.data_count_++] = Unit{key, value};
    index.max_key_ = key;

    if (index.data_count_ < BlockCapacity) {
        max_key_to_index_.emplace(index.max_key_, index); // 写回索引
        return true; // 插入成功
    } // 不触发分裂
    
    Key pre_max_key = index.max_key_;
    Split(index, this_block);
    it = max_key_to_index_.find(index.max_key_);
    IteratorMerge(it);
    it = max_key_to_index_.find(pre_max_key);
    IteratorMerge(it);
    return true;
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Erase(const Key &key) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        Block &this_block = cache_.GetBlock(index.block_index_);
        bool find_this = false;
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < this_block.data_[i].key_)) && (!(this_block.data_[i].key_ < key))) { // 找到了
                if (i == 0 && i + 1 < index.data_count_) { // 删最小值，更新最小值
                    index.min_key_ = this_block.data_[i + 1].key_;
                }
                if (i + 1 ==  index.data_count_ && i >= 1) { // 删最大值，更新最大值
                    index.max_key_ = this_block.data_[i - 1].key_;
                }
                find_this = true;
                for (std::size_t j = i + 1; j < index.data_count_; ++j) {
                    this_block.data_[j - 1] = this_block.data_[j]; // 数据前移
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
            max_key_to_index_.erase(it);
            cache_.ReleaseBlock(index.block_index_);
            return true;
        } // 空块直接抹除

        // 向右并块
        auto next_it = std::next(it);
        if (next_it != max_key_to_index_.end()) {
            Index right_index = next_it->second;
            if (index.data_count_ + right_index.data_count_ < BlockCapacity * scale_factor_) {
                Block &right_block = cache_.GetBlock(right_index.block_index_);
                Block &left_block = cache_.GetBlock(index.block_index_); // 按道理来说，需要先刷一次优先级
                max_key_to_index_.erase(max_key_to_index_.erase(it)); // 删除这两块
                Merge(index, left_block, right_index, right_block);
                return true;
            }
        }

        // 向左并块
        if (it != max_key_to_index_.begin()) {
            auto prev_it = std::prev(it);
            Index left_index = prev_it->second;
            if (left_index.data_count_ + index.data_count_ < BlockCapacity * scale_factor_) {
                Block &right_block = cache_.GetBlock(index.block_index_); // 按道理来说，需要先刷一次优先级
                Block &left_block = cache_.GetBlock(left_index.block_index_);
                max_key_to_index_.erase(max_key_to_index_.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, right_block);
                return true;
            }
        }

        // 不并块
        max_key_to_index_.erase(it);
        max_key_to_index_.emplace(index.max_key_, index);
        return true;
    }
    return false; // 过大了
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Truncate(const Key &left_key, const Key &right_key) {
    // 处理删除
    for (auto it = max_key_to_index_.lower_bound(left_key); it != max_key_to_index_.end();) {
        // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 完全被包含
        if ((!(it->second.min_key_ < left_key)) && (!(right_key < it->second.max_key_))) {
            it->second.data_count_ = 0;
            cache_.ReleaseBlock(it->second.block_index_);
            it = max_key_to_index_.erase(it);
            continue;
        }
        // 部分相交
        Index index = it->second;
        max_key_to_index_.erase(it);
        Block old_block = cache_.ReadBlock(index.block_index_);
        Block new_block{};
        std::size_t count = 0;
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if (old_block.data_[i].key_ < left_key || right_key < old_block.data_[i].key_) {
                new_block.data_[count++] = old_block.data_[i];
            }
        }
        index.data_count_ = count;
        index.min_key_ = new_block.data_[0].key_;
        index.max_key_ = new_block.data_[count - 1].key_;
        cache_.WriteBlock(index.block_index_, new_block);
        max_key_to_index_.emplace(index.max_key_, index);
        it = std::next(max_key_to_index_.find(index.max_key_));
    }

    // 处理右边界块
    auto it = max_key_to_index_.lower_bound(right_key);
    if (it != max_key_to_index_.end()) {
        IteratorMerge(it);
    }
    // 处理左边界块
    it = max_key_to_index_.lower_bound(right_key); // 可能是end，这个时候只有左边界块
    if (it != max_key_to_index_.begin()) {
        IteratorMerge(--it);
    }
}

template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Find(const Key &key, Value &value) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        const Block &block = cache_.GetBlock(index.block_index_);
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
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Process(const Key &left_key, const Key &right_key,
                                                              void (*method)(const Key &key, const Value &value)) {
    for (auto it = max_key_to_index_.lower_bound(left_key); it != max_key_to_index_.end();) {
        // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 有交
        Index index = it->second;
        const Block &block = cache_.GetBlock(index.block_index_);
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(block.data_[i].key_ < left_key)) && (!(right_key < block.data_[i].key_)) ) {
                method(block.data_[i].key_, block.data_[i].value_);
            }
        }
        ++it;
    }
    return;
}


template <typename Key, typename Value,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Modify(const Key &key, const Value &value) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        if (key < index.min_key_) {
            return false;
        } // 不在这个块里
        Block &block = cache_.GetBlock(index.block_index_);
        for (std::size_t i = 0; i < index.data_count_; ++i) {
            if ((!(key < block.data_[i].key_)) && (!(block.data_[i].key_ < key))) {
                block.data_[i].value_ = value;
                return true;
            }
        }
    }
    return false;
}

template <typename Key,
          File::FileID BlockFile,
          File::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Set<Key, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Process(const Key &left_key, const Key &right_key,
                                                            void (*method)(const Key &key)) {
    using SMonoMap = Set<Key, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::MonoMap;
    for (auto it = SMonoMap::max_key_to_index_.lower_bound(left_key); it != SMonoMap::max_key_to_index_.end();) {
    // 完全不交，此时必然已经在右侧
        if (right_key < it->second.min_key_) {
            break;
        }
        // 有交
        typename SMonoMap::Index index = it->second;
        const typename SMonoMap::Block &block = SMonoMap::cache_.GetBlock(index.block_index_);
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(block.data_[i].key_ < left_key)) && (!(right_key < block.data_[i].key_)) ) {
                method(block.data_[i].key_);
            }
        }
        ++it;
    }
}

} // namespace Storage



} // namespace Data
