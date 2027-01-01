#include "Book.hpp"

#include <cctype>
#include <cstdio>
#include <string>
#include <tuple>

#define THROW_ERROR(x) throw std::size_t(x)

namespace Kernel {
class Kernel;
}  // namespace Kernel

std::istream &operator>>(std::istream &istr, Money &value) {
    value = 0;
    char c = 'c';
    while (!isdigit(c)) {
        istr.get(c);
    }
    while (isdigit(c)) {
        value = (value << 3) + (value << 1) + (c ^ 48);
        istr.get(c);
    }
    return istr;
}
std::ostream &operator<<(std::ostream &ostr, Money &value) {
    if (value >= Money(10)) {
        Money pv = value / Money(10);
        ostr << pv;
        value -= pv * Money(10);
    }
    ostr.put(value | 48);
    return ostr;
}
namespace Book {

namespace Utils {

std::vector<Keyword> KeywordLexer(const Keyword &keyword) {
    std::vector<Keyword> temp{};
    std::string str{}, tempstr{};
    for (std::size_t i = 0; i < keyword.Size(); ++i) {
        str.push_back(keyword[i]);
    }
    str.push_back('|');
    for (auto ch : str) {
        if (ch == '|') {
            temp.push_back(tempstr);
            tempstr.clear();
        } else {
            tempstr.push_back(ch);
        }
    }
    return temp;
}
std::string to_string(Money money) {
    std::string temp = "";
    if (money >= 10) {
        Money pv = money / 10;
        temp += to_string(pv);
        money -= pv * 10;
    }
    temp.push_back(money | 48);
    return temp;
}
std::string reserve_two_decimal(Money money) {
    std::string pre = Utils::to_string(money / Money(100));
    money %= Money(100);
    std::string suf = Utils::to_string(money);
    return pre + "." + (money < 10 ? "0" : "") + suf;
}

}  // namespace Utils

void Book::Create(const ISBN &isbn) {
    book_.Insert(ISBN(isbn), BookInfo(isbn, Bookname(), Author(), Keyword(), 0, 0));
}

// 全部输出
void Book::_show_(std::ostream &ostr) {
    std::tuple<bool, std::ostream *> temp{false, &ostr};
    book_.Process(
        []([[maybe_unused]] const ISBN &isbn, const BookInfo &bookinfo, void *arglist) -> void {
            std::tuple<bool, std::ostream *> &args =
                *reinterpret_cast<std::tuple<bool, std::ostream *> *>(arglist);
            std::get<0>(args) = true;
            bookinfo.Print(*(std::get<1>(args)));
        },
        &temp);
    if (!std::get<0>(temp)) {
        ostr << '\n';
    }
}

// 按ISBN检索
void Book::_show_(const ISBN &isbn, std::ostream &ostr) {
    if (!book_.Find(isbn)) {
        ostr << '\n';
        return;
    }
    book_.Get(isbn).Print(ostr);
}

// 按其他标准检索
void Book::_show_(std::size_t trait_type, const Trait &trait, std::ostream &ostr) {
    std::tuple<bool, Book *, std::ostream *> temp{false, this, &ostr};
    book_trait_.Process(
        Key(trait_type, trait, false, true), Key(trait_type, trait, true, false),
        [](const Key &key, void *arglist) -> void {
            std::tuple<bool, Book *, std::ostream *> &args =
                *reinterpret_cast<std::tuple<bool, Book *, std::ostream *> *>(arglist);
            std::get<0>(args) = true;
            std::get<1>(args)->book_.Get(key.isbn_).Print(*(std::get<2>(args)));
        },
        &temp);
    if (!std::get<0>(temp)) {
        ostr << '\n';
    }
}

Money Book::_buy_(const ISBN &isbn, std::size_t quantity) {
    BookInfo temp;
    // 没有这本书
    if (!book_.Find(isbn, temp)) {
        THROW_ERROR(0);
    }

    // 无货（如果一本图书只有ISBN信息，当然也处于无货状态）
    if (temp.stock_ < quantity) {
        THROW_ERROR(1);
    }

    temp.stock_ -= quantity;
    book_.Modify(isbn, temp);
    return Money(quantity) * Money(temp.price_);
}

// Book层面只需要作出这一点操作即可
void Book::_select_(const ISBN &isbn) {
    if (!book_.Find(isbn)) {
        Create(isbn);
    }
}

void Book::_modify_(const ISBN &old_isbn, const std::optional<ISBN> &isbn,
                    const std::optional<Bookname> &bookname, const std::optional<Author> &author,
                    const std::optional<Keyword> &keyword,
                    const std::optional<std::size_t> &price) {
    ISBN new_isbn = old_isbn;
    BookInfo new_info, old_info;
    // 目标图书不存在
    if (!book_.Find(old_isbn, old_info)) {
        THROW_ERROR(0);
    }
    new_info = old_info;

    // 汇总新信息
    if (isbn.has_value()) {
        // 不允许将 ISBN 改为原有的 ISBN
        if (book_.Find(isbn.value())) {
            THROW_ERROR(1);
        }
        new_isbn = isbn.value();
        new_info.isbn_ = new_isbn;
    }
    if (bookname.has_value()) {
        new_info.bookname_ = bookname.value();
    }
    if (author.has_value()) {
        new_info.author_ = author.value();
    }
    if (keyword.has_value()) {
        new_info.keyword_ = keyword.value();
    }
    if (price.has_value()) {
        new_info.price_ = price.value();
    }

    // 载入新信息
    if (isbn.has_value() || bookname.has_value() || author.has_value() || keyword.has_value() ||
        price.has_value()) {     // 只要有信息变动，大表格就要更新
        if (isbn.has_value()) {  // ISBN变动
            book_.Erase(old_isbn);
            book_.Insert(new_isbn, new_info);
        } else {  // 信息变动
            book_.Modify(new_isbn, new_info);
        }
    }
    if (bookname.has_value() || isbn.has_value()) {
        if (old_info.bookname_.Size()) {
            book_trait_.Erase(Key(Trait_Bookname, old_info.bookname_, old_isbn));
        }
        if (new_info.bookname_.Size()) {
            book_trait_.Insert(Key(Trait_Bookname, new_info.bookname_, new_isbn));
        }
    }
    if (author.has_value() || isbn.has_value()) {
        if (old_info.author_.Size()) {
            book_trait_.Erase(Key(Trait_Author, old_info.author_, old_isbn));
        }
        if (new_info.author_.Size()) {
            book_trait_.Insert(Key(Trait_Author, new_info.author_, new_isbn));
        }
    }
    if (keyword.has_value() || isbn.has_value()) {
        std::vector<Keyword> old_keyword = Utils::KeywordLexer(old_info.keyword_);
        for (auto kw : old_keyword) {
            if (kw.Size()) {
                book_trait_.Erase(Key(Trait_Keyword, kw, old_isbn));
            }
        }

        std::vector<Keyword> new_keyword = Utils::KeywordLexer(new_info.keyword_);
        for (auto kw : new_keyword) {
            if (kw.Size()) {
                book_trait_.Insert(Key(Trait_Keyword, kw, new_isbn));
            }
        }
    }
    // price不需要单独维护
    // 只要目标图书存在，修改总是会成功
}

void Book::_import_(const ISBN &isbn, std::size_t quantity) {
    BookInfo temp;
    if (!book_.Find(isbn, temp)) {
        THROW_ERROR(0);
    }
    temp.stock_ += quantity;
    if (!book_.Modify(isbn, temp)) {
        THROW_ERROR(1);
    }
}

}  // namespace Book