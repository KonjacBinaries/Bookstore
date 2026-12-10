#pragma once

#include "Structure.hpp"

#include <iomanip>

namespace Kernel {
    class Kernel;
} // namespace Kernel

namespace Book {

constexpr std::size_t ISBN_MaxLength = 20;
using ISBN = Structure::String<ISBN_MaxLength>;

constexpr std::size_t Bookname_MaxLength = 60;
using Bookname = Structure::String<Bookname_MaxLength>;

constexpr std::size_t Author_MaxLength = 60;
using Author = Structure::String<Author_MaxLength>;

constexpr std::size_t Keyword_MaxLength = 60;
using Keyword = Structure::String<Keyword_MaxLength>;

// 全局只允许存在一个Book对象，用于管理图书信息
class Book {
    friend Kernel::Kernel;

private:

#ifdef DEBUG
public:
#endif

    struct BookInfo {
        ISBN isbn_{};
        Bookname bookname_{};
        Author author_{};
        Keyword keyword_{}; // 存储关键字原文
        std::size_t price_ = 0; // 价格（单位为分）
        std::size_t stock_ = 0; // 存货

        BookInfo() = default;
        BookInfo(const ISBN &isbn, const Bookname &bookname, const Author &author,
                 const Keyword &keyword, std::size_t price ,std::size_t stock) :
            isbn_(isbn), bookname_(bookname), author_(author), keyword_(keyword), price_(price), stock_(stock) {}

        BookInfo(const BookInfo &other) = default;
        BookInfo &operator=(const BookInfo &other) = default;

        void Print(std::ostream &ostr) const {
            ostr << isbn_ << '\t'
                 << bookname_ << '\t'
                 << author_ << '\t'
                 << keyword_ << '\t'

                 << std::fixed << std::setprecision(2) // 保留两位小数
                 << (price_ * 1.0 / 100.0)
                 << std::defaultfloat << std::setprecision(6)
                 << '\t'

                 << stock_ << '\n';
        }
    }; 
    Structure::Map<ISBN, BookInfo,
                 File::FileConfig::FileID::book_block,
                 File::FileConfig::FileID::book_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> book_;

    template <typename First, typename Second>
    struct Key {
        First first{};
        Second second{};

        // 哨兵值，用于忽略第二关键字，只查询第一关键字
        bool second_pos_inf = false;
        bool second_neg_inf = false;

        Key() = default;
        Key(const First &first, const Second &second) : first(first), second(second), second_pos_inf(false), second_neg_inf(false) {}
        Key(bool second_pos_inf, bool second_neg_inf) : first(), second(), second_pos_inf(second_pos_inf), second_neg_inf(second_neg_inf) {};

        bool operator<(const Key &other) const {

            if (first != other.first) {
                return first < other.first;
            }

            if (second_pos_inf | other.second_pos_inf) [[unlikely]] {
                return (!second_pos_inf) & other.second_pos_inf;
            }
            if (second_neg_inf | other.second_neg_inf) [[unlikely]] {
                return second_neg_inf & (!other.second_neg_inf);
            }
            return second < other.second;
        }
    };

    Structure::Set<Key<Bookname, ISBN>,
                 File::FileConfig::FileID::book_bookname_block,
                 File::FileConfig::FileID::book_bookname_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> book_bookname_;
    Structure::Set<Key<Author, ISBN>,
                 File::FileConfig::FileID::book_author_block,
                 File::FileConfig::FileID::book_author_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> book_author_;
    Structure::Set<Key<Keyword, ISBN>,
                 File::FileConfig::FileID::book_keyword_block,
                 File::FileConfig::FileID::book_keyword_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> book_keyword_;
    
    void Create(const ISBN &isbn) {
        book_.Insert(ISBN(isbn), BookInfo(isbn, Bookname(), Author(), Keyword(), 0, 0));
    }

public:
    Book() : book_(), book_bookname_(), book_author_(), book_keyword_() {}
    ~Book() = default;
    
};

}