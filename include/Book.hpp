#pragma once

#include "Structure.hpp"

#include <iomanip>

namespace Kernel {
    class Kernel;
} // namespace Kernel

namespace Book {

constexpr std::size_t ISBN_MaxLength = 20;
using ISBN = Structure::String<ISBN_MaxLength>;

constexpr std::size_t Trait_Maxlength = 60;
constexpr std::size_t Trait_None = 0;
constexpr std::size_t Trait_Bookname = 1;
constexpr std::size_t Trait_Author = 2;
constexpr std::size_t Trait_Keyword = 3;

constexpr std::size_t Bookname_MaxLength = Trait_Maxlength;
using Bookname = Structure::String<Bookname_MaxLength>;

constexpr std::size_t Author_MaxLength = Trait_Maxlength;
using Author = Structure::String<Author_MaxLength>;

constexpr std::size_t Keyword_MaxLength = Trait_Maxlength;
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

    struct Key {
        std::size_t trait_type_ = Trait_None;
        Structure::String<Trait_Maxlength> trait_{};
        ISBN isbn_{}; 

        // 哨兵值，用于忽略isbn
        bool isbn_pos_inf_ = false;
        bool isbn_neg_inf_ = false;

        Key() = default;
        Key(std::size_t trait_type,
            const Structure::String<Trait_Maxlength> &trait,
            const ISBN &isbn) :
            trait_type_(trait_type),
            trait_(trait),
            isbn_(isbn),
            isbn_pos_inf_(false),
            isbn_neg_inf_(false) {}
        Key(std::size_t trait_type,
            const Structure::String<Trait_Maxlength> &trait,
            bool isbn_pos_inf, bool isbn_neg_inf) : 
            trait_type_(trait_type), 
            trait_(trait),
            isbn_pos_inf_(isbn_pos_inf),
            isbn_neg_inf_(isbn_neg_inf) {};

        bool operator<(const Key &other) const {
            if (trait_type_ != other.trait_type_) {
                return trait_type_ < other.trait_type_;
            }
            
            if (trait_ != other.trait_) {
                return trait_ < other.trait_;
            }

            if (isbn_pos_inf_ | other.isbn_pos_inf_) [[unlikely]] {
                return (!isbn_pos_inf_) & other.isbn_pos_inf_;
            }
            if (isbn_neg_inf_ | other.isbn_neg_inf_) [[unlikely]] {
                return isbn_neg_inf_ & (!other.isbn_neg_inf_);
            }
            return isbn_ < other.isbn_;
        }
    };

    Structure::Set<Key,
                 File::FileConfig::FileID::book_trait_block,
                 File::FileConfig::FileID::book_trait_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> book_trait_;
    
    void Create(const ISBN &isbn) {
        book_.Insert(ISBN(isbn), BookInfo(isbn, Bookname(), Author(), Keyword(), 0, 0));
    }

public:
    Book() : book_(), book_trait_() {}
    ~Book() = default;
    
};

}