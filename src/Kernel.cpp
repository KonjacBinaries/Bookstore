#include "Kernel.hpp"
#include "Book.hpp"
#include "User.hpp"
#include "Structure.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>

#define Invalid throw std::runtime_error("Invalid")

namespace Kernel {

std::string log() {
    return std::string("");
}
template <typename T>
std::string log(T str) {
    return std::string(str);
}
template <typename T, typename... _T>
std::string log(T str, _T... _str) {
    return std::string(str) + log(_str...);
}

void Kernel::_su_(const User::UserID &userid) {
    try {
        user_._su_(userid, GetPrivilege());
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Current user's privilege isn't greater than \"", userid, "\"'s privilege.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    current_user_ = user_.user_.Get(userid);
    auto &[UID, PWD, NAME, PVG] = current_user_;
    user_set_.insert(UID);
    user_stack_.push(std::make_pair(userid, 0)); // 刚登陆的时候，不选择书籍
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", UID, "\"(Username: ", NAME, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager logged in.")
            );
            break;
    }
}
void Kernel::_su_(const User::UserID &userid, const User::Password &password) {
    try {
        user_._su_(userid, password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Current user entered a wrong password.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    current_user_ = user_.user_.Get(userid);
    auto &[UID, PWD, NAME, PVG] = current_user_;
    user_set_.insert(UID);
    user_stack_.push(std::make_pair(userid, 0)); // 刚登陆的时候，不选择书籍
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", UID, "\"(Username: ", NAME, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager logged in.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }
}
void Kernel::_logout_() {
    if (user_stack_.empty()) {
        system_log_.Report<true, false, false>(
            log("[Warn] Try to pop a empty user stack.")
        );
        Invalid;
    }

    if (user_stack_.top().second != 0) {
        book_stack_[user_stack_.top().second].second--;

        // 最后一个取消选中，清除选取痕迹
        if (book_stack_[user_stack_.top().second].second == 0) {
            find_book_stack_index_.erase(book_stack_[user_stack_.top().second].first);
            book_stack_.pop_back();
        }
    } // 当前用户选中了书籍 
    user_stack_.pop();

    auto &[UID, PWD, NAME, PVG] = current_user_;
    user_set_.erase(user_set_.find(UID));
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", UID, "\"(Username: ", NAME, ") logged out.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") logged out.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager logged out.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }
    
    if (user_stack_.size()) {
        current_user_ = user_.user_.Get(user_stack_.top().first);
    }
}
void Kernel::_register_(const User::UserID &userid, const User::Password &password, const User::Username &username) {
    try {
        user_._register_(userid, password, username);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Invalid insertion: the UID \"", userid, "\" already exists.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
                Invalid;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }
    system_log_.Report<true, false, false>(
        log("[Info] The account \"", userid, "\"(Username: ", username, ") is registered successfully.")
    );
}
void Kernel::_passwd_(const User::UserID &userid, const User::Password &new_password) {
    if (GetPrivilege() == User::Privilege::Guest) {
        system_log_.Report<true, false, false>(
            log("[Warn] Guest cannot change password.")
        );
        Invalid;
    }

    try {
        user_._passwd_(userid, GetPrivilege(), new_password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Current user's privilege isn't enough to change password without the privious one.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" does not exist.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
                Invalid;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    const auto &[UID, PWD, NAME, PVG] = user_.user_.Get(userid);
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager changed \"", UID, "\"(Username: ", NAME, ")'s password.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    if (current_user_.user_id_ == userid) {
        current_user_.password_ = new_password; // 特别注意改当前用户密码的情况
    }
}
void Kernel::_passwd_(const User::UserID &userid, const User::Password &current_password, const User::Password &new_password) {
    if (GetPrivilege() == User::Privilege::Guest) {
        system_log_.Report<true, false, false>(
            log("[Warn] Guest cannot change password.")
        );
        Invalid;
    }

    try {
        user_._passwd_(userid, current_password, new_password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] A incorrect old password is given.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
                Invalid;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    const auto &[UID, PWD, NAME, PVG] = user_.user_.Get(userid);
    const auto &[cUID, cPWD, cNAME, cPVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", cUID, "\"(Username: ", cNAME, ") changed \"", UID, "\"(Username: ", NAME, ")'s password.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", cUID, "\"(Username: ", cNAME, ") changed \"", UID, "\"(Username: ", NAME, ")'s password.")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", cUID, "\"(Username: ", cNAME, ") changed \"", UID, "\"(Username: ", NAME, ")'s password.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager changed \"", UID, "\"(Username: ", NAME, ")'s password.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    if (current_user_.user_id_ == userid) {
        current_user_.password_ = new_password; // 特别注意改当前用户密码的情况
    }
}
void Kernel::_useradd_(const User::UserID &userid, const User::Password &password, const User::Privilege &privilege, const User::Username &username) {
    if (privilege == User::Privilege::Guest) {
        system_log_.Report<true, false, false>(
            log("[Warn] The new user's privilege is invalid.")
        );
        Invalid;
    }
    if (std::size_t(GetPrivilege()) <= std::size_t(privilege)) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user does not have enough privilege.")
        );
        Invalid;
    } 

    try {
        user_._useradd_(userid, password, static_cast<User::Privilege>(privilege), username);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" already exists.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
                Invalid;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    const auto &[cUID, cPWD, cNAME, cPVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", cUID, "\"(Username: ", cNAME, ") created the account \"", userid, "\"(Username: ", username, ").")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", cUID, "\"(Username: ", cNAME, ") created the account \"", userid, "\"(Username: ", username, ").")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager created the account \"", userid, "\"(Username: ", username, ").")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }
}
void Kernel::_delete_(const User::UserID &userid) {
    if (user_set_.find(userid) != user_set_.end()) {
        system_log_.Report<true, false, false>(
            log("[Warn] User \"", userid, "\" has not logged out.")
        );
        Invalid;
    }

    try {
        user_._delete_(userid, GetPrivilege());
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Current user does not have enough privilege.")
                );
                break;
            case 1:
                system_log_.Report<true, false, false>(
                    log("[Warn] User \"", userid, "\" does not exist.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
                Invalid;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager deleted the account \"", userid, "\".")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }
}

void Kernel::_show_(const std::optional<Book::ISBN> &isbn,
                    const std::optional<Book::Bookname> &bookname,
                    const std::optional<Book::Author> &author,
                    const std::optional<Book::Keyword> &keyword) { // keyword只有一个关键词由Shell检查
    if (GetPrivilege() == User::Privilege::Guest) {
        system_log_.Report<true, false, false>(
            log("[Warn] Guest cannot show books.")
        );
        Invalid;
    }
    std::size_t count = bool(isbn.has_value()) 
                        + bool(bookname.has_value()) 
                        + bool(author.has_value()) 
                        + bool(keyword.has_value());
    if (count > 1) {
        system_log_.Report<true, false, false>(
            log("[Warn] More than one query criteria are given.")
        );
        Invalid;
    }
    if (count == 0) {
        book_._show_(shell_->ostr_);
        system_log_.Report<true, false, false>(
            log("[Info] The user \"",current_user_.user_id_, "\"(Username: ", current_user_.username_, ") showed all books.")
        );
        return;
    } // 全量查询
    if (isbn.has_value()) {
        book_._show_(isbn.value(), shell_->ostr_);
        system_log_.Report<true, false, false>(
            log("[Info] The user \"",current_user_.user_id_, "\"(Username: ", current_user_.username_, ") showed books whose ISBN is \"", isbn.value(), "\".")
        );
        return;
    } // ISBN查询

    if (bookname.has_value()) {
        book_._show_(Book::Trait_Bookname, bookname.value(), shell_->ostr_);
        system_log_.Report<true, false, false>(
            log("[Info] The user \"",current_user_.user_id_, "\"(Username: ", current_user_.username_, ") showed books whose bookname is \"", bookname.value(), "\".")
        );
        return;
    } // bookname查询
    if (author.has_value()) {
        book_._show_(Book::Trait_Author, author.value(), shell_->ostr_);
        system_log_.Report<true, false, false>(
            log("[Info] The user \"",current_user_.user_id_, "\"(Username: ", current_user_.username_, ") showed books whose author is \"", author.value(), "\".")
        );
        return;
    } // author查询
    if (keyword.has_value()) {
        book_._show_(Book::Trait_Keyword, keyword.value(), shell_->ostr_);
        system_log_.Report<true, false, false>(
            log("[Info] The user \"",current_user_.user_id_, "\"(Username: ", current_user_.username_, ") showed books whose keyword is \"", keyword.value(), "\".")
        );
        return;
    } // keyword查询
}
std::string reserve_two_decimal(std::size_t value) {
    std::string pre = std::to_string(value / (std::size_t(100)));
    value %= (std::size_t(100));
    std::string suf = std::to_string(value);
    return pre + "." + (value < 10 ? "0" : "") + suf;
}
void Kernel::_buy_(const Book::ISBN &isbn, const std::size_t &quantity) {
    if (GetPrivilege() == User::Privilege::Guest) {
        system_log_.Report<true, false, false>(
            log("[Warn] Guest cannot buy books.")
        );
        Invalid;
    }
    if (quantity == 0) {
        system_log_.Report<true, false, false>(
            log("[Warn] Cannot buy 0 book.")
        );
        Invalid;
    }
    Money money = 0;
    try {
        money = book_._buy_(isbn, quantity);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Book \"", isbn, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] The amount of book \"", isbn, "\" isn't enough.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    auto &[UID, PWD, NAME, PVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", UID, "\"(Username: ", NAME, ") bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            system_log_.Report<false, true, false>(
                log("[Sell] Customer \"", UID, "\"(Username: ", NAME, ") bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            system_log_.Report<false, true, false>(
                log("[Sell] Staff \"", UID, "\"(Username: ", NAME, ") bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", UID, "\"(Username: ", NAME, ") bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            system_log_.Report<false, true, false>(
                log("[Sell] The shop manager bought ", std::to_string(quantity), " books(ISBN: ", isbn, "), paying ", Book::Utils::to_string(money), " cents.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    system_log_._buy_(isbn, quantity, money);
    shell_->ostr_ << Book::Utils::reserve_two_decimal(money) << '\n';
}
void Kernel::_select_(const Book::ISBN &isbn) {
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user does not have enough privilege.")
        );
        Invalid;
    } 
    
    book_._select_(isbn);
    auto &[UID, PWD, NAME, PVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") selected (or created) the book \"", isbn, "\".")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", UID, "\"(Username: ", NAME, ") selected (or created) the book \"", isbn, "\".")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager selected (or created) the book \"", isbn, "\".")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    if (user_stack_.top().second != 0) {
        book_stack_[user_stack_.top().second].second--;

        // 最后一个取消选中，清除选取痕迹
        if (book_stack_[user_stack_.top().second].second == 0) {
            find_book_stack_index_.erase(book_stack_[user_stack_.top().second].first);
            book_stack_.pop_back();
        }
    } // 取消选中

    auto it = find_book_stack_index_.find(isbn);
    if (it != find_book_stack_index_.end()) {
        user_stack_.top().second = it->second;
        book_stack_[it->second].second++;
    } else {
        // 首次选中
        book_stack_.push_back(std::make_pair(isbn, 1));
        find_book_stack_index_.emplace(isbn, book_stack_.size() - 1);
        user_stack_.top().second = book_stack_.size() - 1;
    }
}
void Kernel::_modify_(const std::optional<Book::ISBN> &isbn,
                  const std::optional<Book::Bookname> &bookname,
                  const std::optional<Book::Author> &author,
                  const std::optional<Book::Keyword> &keyword,
                  const std::optional<std::size_t> &price) {
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user does not have enough privilege.")
        );
        Invalid;
    } 
    if (user_stack_.top().second == 0) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user has not select any book.")
        );
        Invalid;
    } 
    const Book::ISBN &selected = book_stack_[user_stack_.top().second].first;
    try {
        book_._modify_(selected, isbn, bookname, author, keyword, price);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Warn] The ISBN \"", isbn.value(), "\" already exists.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }

    std::string cISBN = isbn.has_value() ? log("\"", isbn.value(), "\"") : log("Unchanged");
    std::string cBookname= bookname.has_value() ? log("\"", bookname.value(), "\"") : log("Unchanged");
    std::string cAuthor= author.has_value() ? log("\"", author.value(), "\"") : log("Unchanged");
    std::string cKeyword = keyword.has_value() ? log("\"", keyword.value(), "\"") : log("Unchanged");
    std::string cPrice = price.has_value() ? std::to_string(price.value()) : log("Unchanged");
    auto &[UID, PWD, NAME, PVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") changed the information of the book \"", selected, "\". Changes: {ISBN = ", cISBN, ", Bookname = ", cBookname, ", Author = ", cAuthor, ", Keyword = ", cKeyword, ", Price = ", cPrice, "}.")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", UID, "\"(Username: ", NAME, ") changed the information of the book \"", selected, "\". Changes: {ISBN = ", cISBN, ", Bookname = ", cBookname, ", Author = ", cAuthor, ", Keyword = ", cKeyword, ", Price = ", cPrice, "}.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager changed the information of the book \"", selected, "\". Changes: {ISBN = ", cISBN, ", Bookname = ", cBookname, ", Author = ", cAuthor, ", Keyword = ", cKeyword, ", Price = ", cPrice, "}.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    if (isbn.has_value()) {
        auto it = find_book_stack_index_.find(selected);
        std::size_t slot = it->second;
        book_stack_[slot].first = isbn.value(); // 换ISBN
        find_book_stack_index_.erase(it);
        find_book_stack_index_.emplace(isbn.value(), slot);
    }
}
void Kernel::_import_(const std::size_t &quantity, const std::size_t &total_cost) { // 特别注意，钱的单位都是分
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user does not have enough privilege.")
        );
        Invalid;
    } 
    if (user_stack_.top().second == 0) {
        system_log_.Report<true, false, false>(
            log("[Warn] Current user has not select any book.")
        );
        Invalid;
    } 
    const Book::ISBN &selected = book_stack_[user_stack_.top().second].first;
    if (quantity == 0) {
        system_log_.Report<true, false, false>(
            log("[Warn] Cannot import 0 book.")
        );
        Invalid;
    }
    if (total_cost == 0) {
        system_log_.Report<true, false, false>(
            log("[Warn] Cannot import books for free.")
        );
        Invalid;
    }

    try {
        book_._import_(selected, quantity);
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        ); // 正常情况下，任何错误码都不应出现
        Invalid;
    }

    auto &[UID, PWD, NAME, PVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, false>(
                log("[Info] Staff \"", UID, "\"(Username: ", NAME, ") imported ", std::to_string(quantity), " books(ISBN: ", selected, "), costing ", std::to_string(total_cost), " cents.")
            );
            system_log_.Report<false, true, false>(
                log("[Import] Staff \"", UID, "\"(Username: ", NAME, ") imported ", std::to_string(quantity), " books(ISBN: ", selected, "), costing ", std::to_string(total_cost), " cents.")
            );
            system_log_.Report<false, false, true>(
                log("Staff \"", UID, "\"(Username: ", NAME, ") imported ", std::to_string(quantity), " books(ISBN: ", selected, "), costing ", std::to_string(total_cost), " cents.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager imported ", std::to_string(quantity), " books(ISBN: ", selected, "), costing ", std::to_string(total_cost), " cents.")
            );
            system_log_.Report<false, true, false>(
                log("[Import] The shop manager imported ", std::to_string(quantity), " books(ISBN: ", selected, "), costing ", std::to_string(total_cost), " cents.")
            );
            break;
        default:
            system_log_.Report<true, false, false>(
                log("[Error] Unexpected error occurs.")
            );
            Invalid;
    }

    system_log_._import_(selected, quantity, total_cost);
}

void Kernel::_show_finance_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        system_log_.Report<true, false, false>(
            log("[Warn] Only manager can query logs.")
        );
        Invalid;
    }

    system_log_._show_finance_(shell_->ostr_);
    system_log_.Report<true, false, false>(
        log("[Info] All financial logs are shown.")
    );
}
void Kernel::_show_finance_(const std::size_t &count) {
    if (GetPrivilege() != User::Privilege::Manager) {
        system_log_.Report<true, false, false>(
            log("[Warn] Only manager can query logs.")
        );
        Invalid;
    }

    try {
        system_log_._show_finance_(count, shell_->ostr_);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0 :
                system_log_.Report<true, false, false>(
                    log("[Warn] Too many logs are required.")
                );
                break;
            default:
                system_log_.Report<true, false, false>(
                    log("[Error] Unexpected error occurs.")
                );
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }
    
    system_log_.Report<true, false, false>(
        log("[Info] The last ", std::to_string(count), " financial logs are shown.")
    );
}
void Kernel::_log_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        system_log_.Report<true, false, false>(
            log("[Warn] Only manager can query logs.")
        );
        Invalid;
    }

    system_log_._log_(shell_->ostr_);
}
void Kernel::_report_finance_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        system_log_.Report<true, false, false>(
            log("[Warn] Only manager can query logs.")
        );
        Invalid;
    }

    system_log_._report_finance_(shell_->ostr_);
}
void Kernel::_report_employee_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        system_log_.Report<true, false, false>(
            log("[Warn] Only manager can query logs.")
        );
        Invalid;
    }

    system_log_._report_employee_(shell_->ostr_);
}

} // namespace Kernel