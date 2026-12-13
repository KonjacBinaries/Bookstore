#pragma once

#include "Structure.hpp"

#include <cstddef>
#include <optional>
#include <vector>
#include <iomanip>
#include <iostream>

namespace Kernel { class Kernel; }
namespace Log { class SystemLog; }

using Money = unsigned __int128;
std::istream &operator>>(std::istream &istr, Money &value);
std::ostream &operator<<(std::ostream &ostr, Money &value);
namespace Book {

constexpr std::size_t ISBN_MaxLength = 20;
using ISBN = Structure::String<ISBN_MaxLength>;

constexpr std::size_t Trait_Maxlength = 60;
using Trait = Structure::String<Trait_Maxlength>;
constexpr std::size_t Trait_None = 0;
constexpr std::size_t Trait_Bookname = 1;
constexpr std::size_t Trait_Author = 2;
constexpr std::size_t Trait_Keyword = 3;

constexpr std::size_t Bookname_MaxLength = Trait_Maxlength;
using Bookname = Structure::String<Bookname_MaxLength>;
static_assert(Bookname_MaxLength == Trait_Maxlength);

constexpr std::size_t Author_MaxLength = Trait_Maxlength;
using Author = Structure::String<Author_MaxLength>;
static_assert(Author_MaxLength == Trait_Maxlength);

constexpr std::size_t Keyword_MaxLength = Trait_Maxlength;
using Keyword = Structure::String<Keyword_MaxLength>;
static_assert(Keyword_MaxLength == Trait_Maxlength);

namespace Utils {

std::vector<Keyword> KeywordLexer(const Keyword &keyword);
std::string to_string(Money money);
std::string reserve_two_decimal(Money money);

} // namespace Utils

class Book {
    friend Kernel::Kernel;
    friend Log::SystemLog;

private:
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

        std::string reserve_two_decimal(std::size_t value) const {
            std::string pre = std::to_string(value / (std::size_t(100)));
            value %= (std::size_t(100));
            std::string suf = std::to_string(value);
            return pre + "." + (value < 10 ? "0" : "") + suf;
        }
        void Print(std::ostream &ostr) const {
            ostr << isbn_ << '\t'
                 << bookname_ << '\t'
                 << author_ << '\t'
                 << keyword_ << '\t'
                 << reserve_two_decimal(price_) << '\t'
                 << stock_ << '\n';
        }
    }; 

    struct Key {
        std::size_t trait_type_ = Trait_None;
        Trait trait_{};
        ISBN isbn_{}; 

        // 哨兵值，用于忽略isbn
        bool isbn_pos_inf_ = false;
        bool isbn_neg_inf_ = false;

        Key() = default;
        Key(std::size_t trait_type,
            const Trait &trait,
            const ISBN &isbn) :
            trait_type_(trait_type),
            trait_(trait),
            isbn_(isbn),
            isbn_pos_inf_(false),
            isbn_neg_inf_(false) {}
        Key(std::size_t trait_type,
            const Trait &trait,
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

    Structure::Map<ISBN, BookInfo,
                File::FileConfig::FileID::book_block,
                File::FileConfig::FileID::book_index,
                Structure::DefaultBlockCapacity,
                Structure::DefaultCacheCapacity> book_;

    Structure::Set<Key,
                File::FileConfig::FileID::book_trait_block,
                File::FileConfig::FileID::book_trait_index,
                Structure::DefaultBlockCapacity,
                Structure::DefaultCacheCapacity> book_trait_;

    void Create(const ISBN &isbn);

public:
    Book() : book_(), book_trait_() {};
    ~Book() = default;

    // 检索图书
    void _show_(std::ostream &ostr);
    void _show_(const ISBN &isbn, std::ostream &ostr);
    void _show_(std::size_t trait_type, const Trait &trait, std::ostream &ostr);

    // 购买图书（返回金钱与成功状态，单位：分）
    [[nodiscard]] Money _buy_(const ISBN &isbn, std::size_t quantity);

    // 选择图书
    void _select_(const ISBN &isbn);

    // 修改图书信息（返回成功与否，isbn由Kernel拉取，再传给Book层）
    void _modify_(const ISBN &aim_isbn,
                const std::optional<ISBN> &isbn,
                const std::optional<Bookname> &bookname,
                const std::optional<Author> &author,
                const std::optional<Keyword> &keyword,
                const std::optional<std::size_t> &price);

    // 图书进货（total cost不需要向Book层汇报，isbn由Kernel拉取）
    void _import_(const ISBN &isbn, std::size_t quantity);

};

} // namespace Book