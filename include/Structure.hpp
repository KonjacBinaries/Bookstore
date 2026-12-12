#pragma once

// #define DEBUG // 调试开关，记得关掉

#include "File.hpp"

#include <map>
#include <variant>
#include <vector>
#include <stack>
#include <utility>
#include <cstddef>
#include <algorithm>

#ifdef DEBUG
#include <iostream>
using std::cout;
#endif

namespace Structure {

constexpr std::size_t DefaultBlockCapacity = 128;
constexpr std::size_t DefaultCacheCapacity = 32;

// 缓存池
template <typename Block, File::FileConfig::FileID BlockFile, std::size_t CacheCapacity = DefaultCacheCapacity>
class Cache final {
private:

#ifdef DEBUG
public:
#endif

    [[no_unique_address]] File::FileIO FileIO_;
    Block cache_slot_[CacheCapacity]{}; // 缓存池
    std::size_t least_free_priority_ = 0;
    std::stack<std::size_t> free_slot_index_; // 缓存池中空闲槽位的下标

    bool write_mark_[CacheCapacity]{}; // 写标记，只读访问不打标记
    std::map<std::size_t, std::size_t> block_index_TO_slot_index; // 根据block index查找在缓存池中的下标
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
    Block &InsertToCache(std::size_t block_index, bool read_disk, bool write_disk) {
        if (free_slot_index_.empty()) {
            auto priority_it = block_index_TO_priority_.right_TO_left_.begin(); // priority最小的
            if (priority_it->first + 1 == least_free_priority_) {
                --least_free_priority_;
            }
            std::size_t block_index = priority_it->second;
            block_index_TO_priority_.left_TO_right_.erase(block_index);
            block_index_TO_priority_.right_TO_left_.erase(priority_it);
            
            auto slot_it = block_index_TO_slot_index.find(block_index);
            std::size_t slot_index = slot_it->second;
            block_index_TO_slot_index.erase(slot_it);
            
            // 释放缓存
            if (write_mark_[slot_index]) {
                FileIO_.Write<BlockFile>(block_index, cache_slot_[slot_index]);
            }
            free_slot_index_.push(slot_index);
            write_mark_[slot_index] = false;
        } // 清理缓存
        std::size_t slot_index = free_slot_index_.top();
        free_slot_index_.pop();
        block_index_TO_slot_index.emplace(block_index, slot_index);
        std::size_t priority = least_free_priority_++;
        block_index_TO_priority_.Insert(block_index, priority);

        // 加载缓存
        if (read_disk) {
            FileIO_.Read<BlockFile>(block_index, cache_slot_[slot_index]);
        }

        write_mark_[slot_index] = write_disk;
        return cache_slot_[slot_index];
    }
    void FlushPriority(std::size_t block_index) {
        // 删除旧priority
        auto block_it = block_index_TO_priority_.left_TO_right_.find(block_index);
        if (block_it->second + 1 == least_free_priority_) {
            return; // 当前block本来就是优先级最高的block，不需要再刷新优先级
        }
        block_index_TO_priority_.right_TO_left_.erase(block_it->second);
        block_index_TO_priority_.left_TO_right_.erase(block_it);
        // 加入新priority
        block_index_TO_priority_.Insert(block_index, least_free_priority_++);
    }
public:
    Cache() : FileIO_(),
              least_free_priority_(0),
              free_slot_index_(),
              block_index_TO_slot_index(),
              block_index_TO_priority_() {
        for (std::size_t slot_index = 0; slot_index < CacheCapacity; ++slot_index) {
            free_slot_index_.push(slot_index);
            write_mark_[slot_index] = false;
        } // 加载缓存槽位
    }
    ~Cache() {
        // 释放缓存
        for (auto &[block_index, slot_index] : block_index_TO_slot_index) {
            if (write_mark_[slot_index]) {
                FileIO_.Write<BlockFile>(block_index, cache_slot_[slot_index]);
            }
        }
    }

    // 获取Block的引用（危险！可能悬垂引用！仅适用于极少数情况！）
    Block &GetBlock(std::size_t block_index, bool read_disk, bool write_disk) {
        auto slot_it = block_index_TO_slot_index.find(block_index);
        if (slot_it == block_index_TO_slot_index.end()) {
            return InsertToCache(block_index, read_disk, write_disk); // 加入缓存
        }
        FlushPriority(block_index);
        write_mark_[slot_it->second] |= write_disk; // 如果多次引用，只要有一次申请了写入权限，就要标记为 “写”
        return cache_slot_[slot_it->second];
    }

    // 获取Block的常值引用（谨防引用悬空）
    const Block &ReadBlock(std::size_t block_index) {
        return GetBlock(block_index, true, false);
    }

    // 写入Block
    void WriteBlock(std::size_t block_index, const Block &block) {
        auto slot_it = block_index_TO_slot_index.find(block_index);
        if (slot_it == block_index_TO_slot_index.end()) {
            InsertToCache(block_index, false, true) = block;
            return;
        }
        FlushPriority(block_index);
        cache_slot_[slot_it->second] = block;
        write_mark_[slot_it->second] = true;
        return;
    }

    // 申请一个Block，并以block作为初值
    std::size_t ApplyBlock(const Block &block) {
        std::size_t block_index = FileIO_.Apply<BlockFile>();
        InsertToCache(block_index, false, true) = block; // 新Block必然不在cache里，直接insert
        return block_index;
    }
    std::size_t ApplyBlock() {
        std::size_t block_index = FileIO_.Apply<BlockFile>();
        InsertToCache(block_index, false, true) = Block{}; // 新Block必然不在cache里，直接insert
        return block_index;
    }

    // 释放文件中的Block，需要确保block_index存在
    void ReleaseBlock(std::size_t block_index) {
        auto block_it = block_index_TO_slot_index.find(block_index);
        if (block_it == block_index_TO_slot_index.end()) {
            FileIO_.Release<BlockFile>(block_index);
            return; // 不在cache中。不需要额外处理
        }
        std::size_t slot_index = block_it->second;
        block_index_TO_slot_index.erase(block_it);
        free_slot_index_.push(slot_index);
        write_mark_[slot_index] = false;
        auto index_it = block_index_TO_priority_.left_TO_right_.find(block_index);
        std::size_t priority = index_it->second;
        if (priority + 1 == least_free_priority_) {
            --least_free_priority_;
        }
        block_index_TO_priority_.left_TO_right_.erase(index_it);
        block_index_TO_priority_.right_TO_left_.erase(priority);
        FileIO_.Release<BlockFile>(block_index);
    }
};

template <typename Value,
          File::FileConfig::FileID BlockFile, // 存储信息块的文件
          File::FileConfig::FileID IndexFile, // 存储块索引的文件
          std::size_t BlockCapacity = DefaultBlockCapacity,
          std::size_t CacheCapacity = DefaultCacheCapacity> // 缓存块数不得低于4
class Array final { // 块状数组
private:

#ifdef DEBUG
public:
#endif

    File::FileIO FileIO_;

    std::size_t total_data_count_ = 0; // 需要在运行时维护，最后析构时也会进行一次维护

    struct Block {
        Value data_[BlockCapacity];
        Value &operator[](std::size_t offset) {
            return data_[offset];
        }
        const Value &operator[](std::size_t offset) const {
            return data_[offset];
        }
    };
    std::size_t block_count_ = 0; // 临时数据，不在运行时维护
    struct Index {
        std::size_t cache_slot_;
        std::size_t data_count_;
    };
    std::vector<Index> block_index_;

    Cache<Block, BlockFile, CacheCapacity> cache_;

public:
    Array() : FileIO_(), block_index_(), cache_() {
        if (FileIO_.isFirstRun()) { // 清空
            FileIO_.Write<IndexFile>(0, Index{0, 0});
        }
        // 利用FileIO的性质，复用Index(0)的空间
        FileIO_.Read<IndexFile>(0, total_data_count_);
        FileIO_.Read<IndexFile>(1, block_count_);
        block_index_.resize(block_count_);
        for (std::size_t i = 0; i < block_count_; ++i) {
            FileIO_.Read<IndexFile>(i + 1, block_index_[i]);
        }
    }
    ~Array() {
        FileIO_.Reset<IndexFile>();
        total_data_count_ = 0;
        block_count_ = block_index_.size();
        for (std::size_t i = 0; i < block_count_; ++i) {
            FileIO_.Write<IndexFile>(FileIO_.Apply<IndexFile>(), block_index_[i]);
            total_data_count_ += block_index_[i].data_count_;
        }
        FileIO_.Write<IndexFile>(1, block_count_);
        FileIO_.Write<IndexFile>(0, total_data_count_);
    }

    // 总数据量
    std::size_t Size() const {
        return total_data_count_;
    }

    // 是否为空
    bool Empty() const {
        return total_data_count_ == 0;
    }

    // 向Array中插入新数据
    void Insert(const Value &value) {
        if (block_index_.empty() || block_index_.back().data_count_ == BlockCapacity) {
            block_index_.push_back({cache_.ApplyBlock(), 0});
        }
        ++total_data_count_;
        cache_.GetBlock(block_index_.back().cache_slot_, true, true)[block_index_.back().data_count_++] = value;
        return;
    }

    // 弹出Array末尾的数据（不负责检查是否为空）
    void Pop() {
        --total_data_count_;
        --block_index_.back().data_count_;
        if (block_index_.back().data_count_ == 0) {
            cache_.ReleaseBlock(block_index_.back().cache_slot_);
            block_index_.pop_back();
        }
    }

    // 从指定Array获取只读引用（谨防悬空引用）（不负责检查下标）
    const Value &Read(const std::size_t index) {
        return cache_.ReadBlock(block_index_[index / BlockCapacity].cache_slot_)[index % BlockCapacity];
    }

    // 向index写入数据
    void Write(const std::size_t index, const Value &value) {
        cache_.GetBlock(block_index_[index / BlockCapacity].cache_slot_, true, true)[index % BlockCapacity] = value;
    }

    // 获得Array中指定index的读写引用（不负责检查下标）
    Value &Get(const std::size_t index) {
        return cache_.GetBlock(block_index_[index / BlockCapacity].cache_slot_, true, true)[index % BlockCapacity];
    }

    // 处理闭区间数据（不负责检查下标）
    void Process(const std::size_t &left, const std::size_t &right,
                 void (*method)(const Value &value, void *arglist), void *arglist = nullptr) {
        for (std::size_t block = (left / BlockCapacity); block <= (right / BlockCapacity); ++block) {
            std::size_t block_l = block * BlockCapacity;
            std::size_t block_r = block_l + block_index_[block].data_count_ - 1;
            const Block &this_block = cache_.GetBlock(block_index_[block].cache_slot_, true, false);
            for (std::size_t i = std::max(block_l, left) - block_l; i <= std::min(block_r, right) - block_l; ++i) {
                method(this_block[i], arglist);
            }
        }
    }
};

template <typename Key, typename Value, // 键类型和值类型（Key需要重载小于号）
          File::FileConfig::FileID BlockFile, // 存储信息块的文件
          File::FileConfig::FileID IndexFile, // 存储块索引的文件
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
        Unit &operator[](std::size_t offset) {
            return data_[offset];
        }
        const Unit &operator[](std::size_t offset) const {
            return data_[offset];
        }
    };
    struct Index {
        std::size_t data_count_ = 0; // 表头的data_count_存的是Index的数量
        std::size_t block_index_ = 0; // 注意，这里的index是Index对应的Block在BlockFile中的下标
    };
    std::size_t index_count_ = 0; // 可以利用index_count_比Key + Index小的特性，安全地把index_count_和Key + Index存入同一文件
    [[no_unique_address]] File::FileIO FileIO_;
    std::map<Key, Index> max_key_to_index_; // 用max_key反查索引
    Cache<Block, BlockFile, CacheCapacity> cache_;
    
    // 控制并块阈值
    const double scale_factor_ = 0.85; // 防止分块、并块震荡
private:

#ifdef DEBUG
public:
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
                Block &right_block = cache_.GetBlock(right_index.block_index_, true, false);
                Block &left_block = cache_.GetBlock(index.block_index_, true, true);
                // 上面必须先刷右，再刷左。因为最终数据会写入左块，要确保左块有最高优先级。
                max_key_to_index_.erase(max_key_to_index_.erase(this_it)); // 删除这两块
                Merge(index, left_block, right_index, right_block);
                this_it = max_key_to_index_.find(left_block[index.data_count_ - 1].key_);
            }
        }

        // 向左并块
        if (this_it != max_key_to_index_.begin()) {
            auto prev_it = std::prev(this_it);
            Index left_index = prev_it->second;
            if (left_index.data_count_ + index.data_count_ < BlockCapacity * scale_factor_) {
                Block &right_block = cache_.GetBlock(index.block_index_, true, false);
                Block &left_block = cache_.GetBlock(left_index.block_index_, true, true);
                // 顺序理由同上
                max_key_to_index_.erase(max_key_to_index_.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, right_block);
            }
        }

        // 由于Map本身已处于稳定状态，这里不需要额外处理
    };
    struct Pair {
        Key key_;
        Index index_;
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
            cout << "[Data Count: " << index.data_count_ << ", Block Index: " << index.block_index_ << "] : ";
            const Block &dede = cache_.ReadBlock(index.block_index_);
            for (std::size_t i = 0; i < index.data_count_; ++i) {
                cout << "(" << dede[i].key_ << ", " << dede[i].value_ << ")";
                if (i + 1 < index.data_count_) {
                    cout << " -> ";
                }
            }
            if (cncn != max_key_to_index_.size()) cout << "\n     |||\n";
            else cout << "\n";
        }
    }
    #endif

    Map() : FileIO_(), max_key_to_index_(), cache_() {
        if (FileIO_.isFirstRun()) {
            FileIO_.Write<IndexFile>(0, Index{0, 0});
        }
        FileIO_.Read<IndexFile>(0, index_count_); // 表头
        for (std::size_t index = 1; index <= index_count_; ++index) {
            Pair temp;
            FileIO_.Read<IndexFile>(index, temp);
            max_key_to_index_.emplace(temp.key_, temp.index_);
        }
    }
    virtual ~Map() {
        FileIO_.Reset<IndexFile>(); // 重置空闲指针状态
        std::size_t count = 0;
        for (auto &[max_key, index] : max_key_to_index_) {
            ++count;
            FileIO_.Write<IndexFile>(FileIO_.Apply<IndexFile>(), Pair{max_key, index}); // 按照代码写法，这样恰好是按序插入
        }
        index_count_ = count;
        FileIO_.Write<IndexFile>(0, index_count_);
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
    bool Find(const Key &key); // 不要返回值
    // 单键获取只读引用（必须存在，否则错误）
    const Value &Get(const Key &key);
    // 处理闭区间数据（不得在method里操作Map）
    void Process(const Key &left_key, const Key &right_key,
                 void (*method)(const Key &key, const Value &value, void *arglist), void *arglist = nullptr);
    void Process(void (*method)(const Key &key, const Value &value, void *arglist), void *arglist = nullptr);
    // 单键修改
    bool Modify(const Key &key, const Value &value);
};

// 可以选择不填值类型，相当于没有值类型，这就变成了set
template <typename Key, // 键类型（Key需要重载小于号）
          File::FileConfig::FileID BlockFile, // 存储信息块的文件
          File::FileConfig::FileID IndexFile, // 存储块索引的文件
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
        return MonoMap::Find(key);
    }

    // 区间处理数据（不得在method里操作Set）
    void Process(const Key &left_key, const Key &right_key,
                 void (*method)(const Key &key, void *arglist), void *arglist = nullptr);
};

template <std::size_t MaxLength>
class String {
    static_assert(MaxLength < 255);
public:
    String() : length_(0) {}
    // 调用方要保证不超额
    String(const std::string &string) noexcept {
        length_ = string.size();
        for (std::size_t i = 0; i < length_; ++i) {
            data_[i] = string[i];
        }
    }

    String(const String &other) = default;
    String &operator=(const String &other) = default;

    operator std::string() {
        std::string temp = "";
        for (std::size_t i = 0; i < length_; ++i) {
            temp.push_back(data_[i]);
        }
        return temp;
    }

    operator std::string() const {
        std::string temp = "";
        for (std::size_t i = 0; i < length_; ++i) {
            temp.push_back(data_[i]);
        }
        return temp;
    }

    std::size_t Size() const {
        return length_;
    }
    
    char &operator[](const std::size_t index) {
        return data_[index];
    }
    const char &operator[](const std::size_t index) const {
        return data_[index];
    }

    std::strong_ordering operator<=>(const String &other) const {
        std::size_t len = std::min(length_, other.length_);
        for (std::size_t i = 0; i < len; ++i) {
            if (data_[i] != other.data_[i]) {
                return data_[i] <=> other.data_[i];
            }
        }
        return length_ <=> other.length_;
    }
    // 写了==以后，编译器就会自动生成!=
    bool operator==(const String &other) const {
        if (length_ != other.length_) {
            return false;
        }
        for (std::size_t i = 0; i < length_; ++i) {
            if (data_[i] != other.data_[i]) {
                return false;
            }
        }
        return true;
    }

    friend std::ostream &operator<<(std::ostream &ostr, const String &string) {
        for (std::size_t i = 0; i < string.length_; ++i) {
            ostr << string.data_[i];
        }
        return ostr;
    }
    friend std::istream &operator>>(std::istream &istr, String &string) {
        std::string temp;
        istr >> temp;
        string.length_ = temp.size();
        for (std::size_t i = 0; i < string.length_; ++i) {
            string.data_[i] = temp[i];
        }
        return istr;
    }
private:

#ifdef DEBUG
public:
#endif

    unsigned char length_;
    char data_[MaxLength]{};
};

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Split(Index &index, Block &block) {
    Index new_index;
    index.data_count_ = BlockCapacity >> 1;
    new_index.data_count_ = BlockCapacity - index.data_count_;

    Block new_block{};
    for (std::size_t i = 0; i < new_index.data_count_; ++i) {
        new_block[i] = block[index.data_count_ + i];
    }
    new_index.block_index_ = cache_.ApplyBlock(new_block); // 申请一个block存储


    max_key_to_index_.emplace(block[index.data_count_ - 1].key_, index);
    max_key_to_index_.emplace(block[BlockCapacity - 1].key_, new_index);
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Merge(Index &index, Block &block, Index &right_index, Block &right_block) {
    // block_index_以index的数据为准，不变
    for (std::size_t i = 0; i < right_index.data_count_; ++i) {
        block[index.data_count_ + i] = right_block[i];
    }
    index.data_count_ += right_index.data_count_;

    cache_.ReleaseBlock(right_index.block_index_);

    max_key_to_index_.emplace(block[index.data_count_ - 1].key_, index);
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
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
            Block &block = cache_.GetBlock(index.block_index_, true, false); // 利用split的特性实现block的只读不写
            max_key_to_index_.erase(it);
            Split(index, block);
            it = std::next(max_key_to_index_.find(block[index.data_count_ - 1].key_));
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
            Block &right_block = cache_.GetBlock(right_index.block_index_, true, false);
            Block &left_block = cache_.GetBlock(index.block_index_, true, true);
            max_key_to_index_.erase(max_key_to_index_.erase(it)); // 删除这两块
            Merge(index, left_block, right_index, right_block);
            it = max_key_to_index_.find(left_block[index.data_count_ - 1].key_); // 试图连续合成
        } else {
            ++it;
        }
    }
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Insert(const Key &key, const Value &value) {
    if (max_key_to_index_.empty()) { // 不存在原始块，首次插入
        Block temp_block{Unit{key, value}}; // 在0处插入值对
        Index temp_index{1, cache_.ApplyBlock(temp_block)};
        max_key_to_index_.emplace(temp_block[temp_index.data_count_ - 1].key_, temp_index);
        return true;
    } 
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        if ((!(key < it->first)) && (!(it->first < key))) {
            return false;
        } // 重复插入
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);

        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });
        if ((pos != last) && (!(key < pos->key_))) {
            return false;
        } // 重复插入

        Block &this_block = cache_.GetBlock(index.block_index_, true, true);
        // 搬运数据
        for (const Unit *cur = last; cur != pos; --cur) {
            this_block[cur - first] = this_block[(cur - 1) - first];
        }
        this_block[pos - first] = Unit{key, value};
        ++index.data_count_;

        if (index.data_count_ < BlockCapacity) {
            it->second = index; // 索引未发生大变化
            return true; // 插入成功
        } // 不触发分裂

        // 加入以后，恰好满BlockCapacity，触发分裂
        max_key_to_index_.erase(it);
        Key pre_max_key = this_block[index.data_count_ - 1].key_;
        Split(index, this_block);
        it = max_key_to_index_.find(this_block[index.data_count_ - 1].key_);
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
    Block &this_block = cache_.GetBlock(index.block_index_, true, true);
    max_key_to_index_.erase(it);
    this_block[index.data_count_++] = Unit{key, value};

    if (index.data_count_ < BlockCapacity) {
        max_key_to_index_.emplace(key, index); // 写回索引
        return true; // 插入成功
    } // 不触发分裂
    
    Split(index, this_block);
    it = max_key_to_index_.find(this_block[index.data_count_ - 1].key_);
    IteratorMerge(it);
    it = max_key_to_index_.find(key);
    IteratorMerge(it);
    return true;
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Erase(const Key &key) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        if (key < block[0].key_) {
            return false;
        } // 不在这个块里

        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });

        if ((pos == last) || (key < pos->key_)) {
            return false;
        }
        
        Block &this_block = cache_.GetBlock(index.block_index_, true, true);
        for (std::size_t j = (pos - first) + 1; j < index.data_count_; ++j) {
            this_block[j - 1] = this_block[j]; // 数据前移
        }
        --index.data_count_; // 执行抹除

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
                Block &right_block = cache_.GetBlock(right_index.block_index_, true, false);
                Block &left_block = cache_.GetBlock(index.block_index_, true, true); // 按道理来说，需要先刷一次优先级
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
                Block &right_block = cache_.GetBlock(index.block_index_, true, false); // 按道理来说，需要先刷一次优先级
                Block &left_block = cache_.GetBlock(left_index.block_index_, true, true);
                max_key_to_index_.erase(max_key_to_index_.erase(prev_it)); // 删除这两块
                Merge(left_index, left_block, index, right_block);
                return true;
            }
        }

        // 不并块
        max_key_to_index_.erase(it);
        max_key_to_index_.emplace(this_block[index.data_count_ - 1].key_, index);
        return true;
    }
    return false; // 过大了
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Truncate(const Key &left_key, const Key &right_key) {
    // 处理删除
    for (auto it = max_key_to_index_.lower_bound(left_key); it != max_key_to_index_.end();) {
        Index index = it->second;
        const Block &old_block = cache_.ReadBlock(index.block_index_);
        // 完全不交，此时必然已经在右侧
        if (right_key < old_block[0].key_) {
            break;
        }
        // 完全被包含
        if ((!(old_block[0].key_ < left_key)) && (!(right_key < it->first))) {
            it->second.data_count_ = 0;
            cache_.ReleaseBlock(it->second.block_index_);
            it = max_key_to_index_.erase(it);
            continue;
        }
        // 部分相交
        max_key_to_index_.erase(it);
        Block new_block{};
        std::size_t count = 0;
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if (old_block[i].key_ < left_key || right_key < old_block[i].key_) {
                new_block[count++] = old_block[i];
            }
        }
        index.data_count_ = count;
        cache_.WriteBlock(index.block_index_, new_block);
        max_key_to_index_.emplace(new_block[index.data_count_ - 1].key_, index);
        it = std::next(max_key_to_index_.find(new_block[index.data_count_ - 1].key_));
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
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Find(const Key &key, Value &value) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        if (key < block[0].key_) {
            return false;
        } // 不在这个块里
        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });

        if ((pos != last) && (!(key < pos->key_))) {
            value = pos->value_;
            return true;
        }
    }
    return false;
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Find(const Key &key) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        if (key < block[0].key_) {
            return false;
        } // 不在这个块里
        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });

        if ((pos != last) && (!(key < pos->key_))) {
            return true;
        }
    }
    return false;
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
const Value &Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Get(const Key &key) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        if (key < block[0].key_) {
            throw std::runtime_error("No such book.");
        } // 不在这个块里
        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });

        if ((pos != last) && (!(key < pos->key_))) {
            return pos->value_;
        }
    }
    throw std::runtime_error("No such book.");
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Process(const Key &left_key, const Key &right_key,
                                                              void (*method)(const Key &key, const Value &value, void *arglist), void *arglist) {
    for (auto it = max_key_to_index_.lower_bound(left_key); it != max_key_to_index_.end();) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        // 完全不交，此时必然已经在右侧
        if (right_key < block[0].key_) {
            break;
        }
        // 有交
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(block[i].key_ < left_key)) && (!(right_key < block[i].key_)) ) {
                method(block[i].key_, block[i].value_, arglist);
            }
        }
        if (!(it->first < right_key)) {
            break;
        }
        ++it;
    }
    return;
}

template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Process(void (*method)(const Key &key, const Value &value, void *arglist), void *arglist) {
    for (auto it = max_key_to_index_.begin(); it != max_key_to_index_.end(); ++it) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            method(block[i].key_, block[i].value_, arglist);
        }
    }
    return;
}


template <typename Key, typename Value,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
bool Map<Key, Value, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Modify(const Key &key, const Value &value) {
    auto it = max_key_to_index_.lower_bound(key);
    if (it != max_key_to_index_.end()) {
        Index index = it->second;
        const Block &block = cache_.ReadBlock(index.block_index_);
        if (key < block[0].key_) {
            return false;
        } // 不在这个块里
        const Unit *first = block.data_;
        const Unit *last = block.data_ + index.data_count_;
        const Unit *pos = std::lower_bound(first, last, key, [](const Unit &a, const Key &b) {
            return a.key_ < b;
        });
        if ((pos != last) && (!(key < pos->key_))) {
            cache_.GetBlock(index.block_index_, true, true)[pos - first].value_ = value;
            return true;
        }
    }
    return false;
}

template <typename Key,
          File::FileConfig::FileID BlockFile,
          File::FileConfig::FileID IndexFile,
          std::size_t BlockCapacity,
          std::size_t CacheCapacity>
void Set<Key, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::Process(const Key &left_key, const Key &right_key,
                                                            void (*method)(const Key &key, void *arglist), void *arglist) {
    using SMonoMap = Set<Key, BlockFile, IndexFile, BlockCapacity, CacheCapacity>::MonoMap;
    for (auto it = SMonoMap::max_key_to_index_.lower_bound(left_key); it != SMonoMap::max_key_to_index_.end();) {
        typename SMonoMap::Index index = it->second;
        const typename SMonoMap::Block &block = SMonoMap::cache_.ReadBlock(index.block_index_);
        // 完全不交，此时必然已经在右侧
        if (right_key < block[0].key_) {
            break;
        }
        // 有交

        for (std::size_t i = 0; i  < index.data_count_; ++i) {
            if ((!(block[i].key_ < left_key)) && (!(right_key < block[i].key_)) ) {
                method(block[i].key_, arglist);
            }
        }
        if (!(it->first < right_key)) {
            break;
        }
        ++it;
    }
}

} // namespace Storage
