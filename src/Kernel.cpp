#include "Kernel.hpp"

#include <cstddef>
#include <format>
#include <stdexcept>
#include "User.hpp"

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
                    log("[Error] User \"", userid, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Error] Current user's privilege isn't greater than \"", userid, "\"'s privilege.")
                );
                break;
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
    user_stack_.push(std::make_pair(userid, 0)); // 刚登陆的时候，不选择书籍
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", NAME, "\"(UID: ", UID, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, true>(
                log("[Info] Staff \"", NAME, "\"(UID: ", UID, ") logged in.")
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
                    log("[Error] User \"", userid, "\" does not exist.")
                );
                break;
            case 1 :
                system_log_.Report<true, false, false>(
                    log("[Error] Current user entered a wrong password.")
                );
                break;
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
    user_stack_.push(std::make_pair(userid, 0)); // 刚登陆的时候，不选择书籍
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", NAME, "\"(UID: ", UID, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, true>(
                log("[Info] Staff \"", NAME, "\"(UID: ", UID, ") logged in.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager logged in.")
            );
            break;
    }
}
void Kernel::_logout_() {
    if (user_stack_.empty()) {
        system_log_.Report<true, false, false>(
            log("[Error] Try to pop a empty user stack.")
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
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Customer):
            system_log_.Report<true, false, false>(
                log("[Info] Customer \"", NAME, "\"(UID: ", UID, ") logged out.")
            );
            break;
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, true>(
                log("[Info] Staff \"", NAME, "\"(UID: ", UID, ") logged out.")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager logged out.")
            );
            break;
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
                    log("[Error] Invalid insertion: the UID already exists.")
                );
                break;
        }
        Invalid;
    } catch(...) {
        system_log_.Report<true, false, false>(
            log("[Error] Unexpected error occurs.")
        );
        Invalid;
    }
}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_passwd_(const User::UserID &userid, const User::Password &new_password) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_passwd_(const User::UserID &userid, const User::Password &current_password, const User::Password &new_password) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_useradd_(const User::UserID &userid, const User::Password &password, const std::size_t &privilege, const User::Username &username) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_delete_(const User::UserID &userid) {

}

/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_show_(const std::optional<Book::ISBN> &isbn,
                    const std::optional<Book::Bookname> &bookname,
                    const std::optional<Book::Author> &author,
                    const std::optional<Book::Keyword> &keyword) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_buy_(const Book::ISBN &isbn, const std::size_t &quantity) {

}
void Kernel::_select_(const Book::ISBN &isbn) {
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        system_log_.Report<true, false, false>(
            log("[Error] Current user does not have enough privilege.")
        );
        Invalid;
    } 
    
    book_._select_(isbn);
    auto &[UID, PWD, NAME, PVG] = current_user_;
    switch (std::size_t(current_user_.privilege_)) {
        case std::size_t(User::Privilege::Staff):
            system_log_.Report<true, false, true>(
                log("[Info] Staff \"", NAME, "\"(UID: ", UID, ") selected (or created) the book ", isbn, ".")
            );
            break;
        case std::size_t(User::Privilege::Manager):
            system_log_.Report<true, false, false>(
                log("[Info] The shop manager selected (or created) the book ", isbn, ".")
            );
            break;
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
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_modify_(const std::optional<Book::ISBN> &isbn,
                  const std::optional<Book::Bookname> &bookname,
                  const std::optional<Book::Author> &author,
                  const std::optional<Book::Keyword> &keyword,
                  const std::optional<std::size_t> &price) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_import_(const std::size_t &quantity, const std::size_t &total_cost) {

}

/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_show_finance_() {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_show_finance_(const std::size_t &count) {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_log_() {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_report_finance_() {

}
/**
system_log_,
book_,
user_,
current_user_,
user_stack_,
book_stack_,
find_book_stack_index_
*/
void Kernel::_report_employee_() {

}

} // namespace Kernel