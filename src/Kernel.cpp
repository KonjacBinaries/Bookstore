#include "Kernel.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "Book.hpp"
#include "Structure.hpp"
#include "User.hpp"

#define INVALID throw std::runtime_error("Invalid")

namespace Kernel {

namespace {

// 汇总数据要素
std::string Details(std::vector<std::string> data) {
    std::string result;
    for (auto it = data.begin(); it != data.end(); ++it) {
        if (it != data.begin()) {
            result +=
                '\t';  // 这里用\t切分数据。因为输入数据里的\t都会被Shell过滤掉，所以这是安全的
        }
        result += *it;
    }
    return result;
}

}  // namespace

std::string Kernel::GetUserID() const {
    return user_stack_.empty() ? "" : std::string(current_user_.user_id_);
}

// 获取UserID和Username
std::string Kernel::GetUserInfo(const User::UserID &userid) {
    User::User::UserInfo info;
    user_.user_.Find(userid, info);
    return Details({userid, info.username_});
}

// 向system_log_注入信息要素。第一项是类型，后面三项固定是当前用户信息。后面可以补自己想要的内容
// staff_change描述是否有员工发生变动，便于维护员工是不是在职
void Kernel::ReportDetail(Log::EventType type, const std::string &data, bool staff_change) {
    std::string username = user_stack_.empty() ? "" : std::string(current_user_.username_);
    system_log_.Report(type, GetUserID(), username, GetPrivilege(), data, staff_change);
}

// 为汇报错误而做的进一步封装
template <bool is_normal_problem>
void Kernel::ReportProblem(const std::string &operation, Log::EventType problem,
                           const std::string &data) {
    std::string detail =
        Details({operation, std::to_string(static_cast<std::size_t>(problem)), data});
    if constexpr (is_normal_problem) {
        ReportDetail(Log::EventType::Warn, detail);
    } else {
        ReportDetail(Log::EventType::Error, detail);
    }
}

void Kernel::_su_(const User::UserID &userid) {
    try {
        user_._su_(userid, GetPrivilege());
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("su", Log::EventType::UserNotFound, GetUserInfo(userid));
                break;
            case 1:
                ReportProblem<true>("su", Log::EventType::CannotSuWithoutPassword,
                                    GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("su", Log::EventType::Unexpected);
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("su", Log::EventType::Unexpected);
        INVALID;
    }

    current_user_ = user_.user_.Get(userid);
    user_set_.insert(userid);
    user_stack_.push(std::make_pair(userid, 0));  // 刚登录时没有选书
    ReportDetail(Log::EventType::Su);
}
void Kernel::_su_(const User::UserID &userid, const User::Password &password) {
    try {
        user_._su_(userid, password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("su", Log::EventType::UserNotFound, GetUserInfo(userid));
                break;
            case 1:
                ReportProblem<true>("su", Log::EventType::WrongPassword, GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("su", Log::EventType::Unexpected);
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("su", Log::EventType::Unexpected);
        INVALID;
    }

    current_user_ = user_.user_.Get(userid);
    user_set_.insert(userid);
    user_stack_.push(std::make_pair(userid, 0));  // 刚登录时没有选书
    ReportDetail(Log::EventType::Su);
}
void Kernel::_logout_() {
    if (user_stack_.empty()) {
        ReportProblem<true>("logout", Log::EventType::UserStackIsEmpty);
        INVALID;
    }

    if (user_stack_.top().second != 0) {
        book_stack_[user_stack_.top().second].second--;

        // 最后一个取消选中，清除选取痕迹
        if (book_stack_[user_stack_.top().second].second == 0) {
            find_book_stack_index_.erase(book_stack_[user_stack_.top().second].first);
            book_stack_.pop_back();
        }
    }  // 当前用户选中了书籍
    ReportDetail(Log::EventType::Logout);  // 先记录信息，不然弹栈以后就记录不了了
    user_set_.erase(user_set_.find(current_user_.user_id_));
    user_stack_.pop();

    if (user_stack_.size()) {
        current_user_ = user_.user_.Get(user_stack_.top().first);
    }
}
void Kernel::_register_(const User::UserID &userid, const User::Password &password,
                        const User::Username &username) {
    try {
        user_._register_(userid, password, username);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("register", Log::EventType::UserAlreadyExist,
                                    GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("register", Log::EventType::Unexpected);
                INVALID;
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("register", Log::EventType::Unexpected);
        INVALID;
    }
    ReportDetail(Log::EventType::Register, Details({userid, username}));
}
void Kernel::_passwd_(const User::UserID &userid, const User::Password &new_password) {
    if (GetPrivilege() == User::Privilege::Guest) {
        ReportProblem<true>("passwd", Log::EventType::NotAvailableForGuest);
        INVALID;
    }

    try {
        user_._passwd_(userid, GetPrivilege(), new_password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("passwd", Log::EventType::CannotPasswdWithoutPassword);
                break;
            case 1:
                ReportProblem<true>("passwd", Log::EventType::UserNotFound, GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("passwd", Log::EventType::Unexpected);
                INVALID;
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("passwd", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::Passwd, GetUserInfo(userid));

    if (current_user_.user_id_ == userid) {
        current_user_.password_ = new_password;  // 特别注意改当前用户密码的情况
    }
}
void Kernel::_passwd_(const User::UserID &userid, const User::Password &current_password,
                      const User::Password &new_password) {
    if (GetPrivilege() == User::Privilege::Guest) {
        ReportProblem<true>("passwd", Log::EventType::NotAvailableForGuest);
        INVALID;
    }

    try {
        user_._passwd_(userid, current_password, new_password);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("passwd", Log::EventType::UserNotFound, GetUserInfo(userid));
                break;
            case 1:
                ReportProblem<true>("passwd", Log::EventType::WrongPassword, GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("passwd", Log::EventType::Unexpected);
                INVALID;
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("passwd", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::Passwd, GetUserInfo(userid));

    if (current_user_.user_id_ == userid) {
        current_user_.password_ = new_password;  // 特别注意改当前用户密码的情况
    }
}
void Kernel::_useradd_(const User::UserID &userid, const User::Password &password,
                       const User::Privilege &privilege, const User::Username &username) {
    if (privilege == User::Privilege::Guest) {
        ReportProblem<true>("useradd", Log::EventType::CannotAddGuestUser);
        INVALID;
    }
    if (std::size_t(GetPrivilege()) <= std::size_t(privilege)) {
        ReportProblem<true>("useradd", Log::EventType::PrivilegeNotEnough);
        INVALID;
    }

    try {
        user_._useradd_(userid, password, static_cast<User::Privilege>(privilege), username);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("useradd", Log::EventType::UserAlreadyExist,
                                    GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("useradd", Log::EventType::Unexpected);
                INVALID;
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("useradd", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::UserAdd,
                 Details({userid, username, std::to_string(std::size_t(privilege))}),
                 privilege == User::Privilege::Staff);
}
void Kernel::_delete_(const User::UserID &userid) {
    if (user_set_.find(userid) != user_set_.end()) {
        ReportProblem<true>("delete", Log::EventType::UserNotLoggedOut, GetUserInfo(userid));
        INVALID;
    }

    // 存一份副本，方便做日志
    User::User::UserInfo target;
    user_.user_.Find(userid, target);
    try {
        user_._delete_(userid, GetPrivilege());
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("delete", Log::EventType::PrivilegeNotEnough);
                break;
            case 1:
                ReportProblem<true>("delete", Log::EventType::UserNotFound, GetUserInfo(userid));
                break;
            default:
                ReportProblem<false>("delete", Log::EventType::Unexpected);
                INVALID;
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("delete", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::Delete, Details({userid, target.username_}),
                 target.privilege_ == User::Privilege::Staff);
}

void Kernel::_show_(
    const std::optional<Book::ISBN> &isbn, const std::optional<Book::Bookname> &bookname,
    const std::optional<Book::Author> &author,
    const std::optional<Book::Keyword> &keyword) {  // keyword只有一个关键词由Shell检查
    if (GetPrivilege() == User::Privilege::Guest) {
        ReportProblem<true>("show", Log::EventType::NotAvailableForGuest);
        INVALID;
    }
    std::size_t count = bool(isbn.has_value()) + bool(bookname.has_value()) +
                        bool(author.has_value()) + bool(keyword.has_value());
    if (count > 1) {
        ReportProblem<true>("show", Log::EventType::TooManyFilters);
        INVALID;
    }
    if (count == 0) {
        book_._show_(shell_->ostr_);
        ReportDetail(Log::EventType::Show);
        return;
    }  // 全量查询
    if (isbn.has_value()) {
        book_._show_(isbn.value(), shell_->ostr_);
        ReportDetail(Log::EventType::Show, Details({"ISBN", isbn.value()}));
        return;
    }  // ISBN查询

    if (bookname.has_value()) {
        book_._show_(Book::Trait_Bookname, bookname.value(), shell_->ostr_);
        ReportDetail(Log::EventType::Show, Details({"bookname", bookname.value()}));
        return;
    }  // bookname查询
    if (author.has_value()) {
        book_._show_(Book::Trait_Author, author.value(), shell_->ostr_);
        ReportDetail(Log::EventType::Show, Details({"author", author.value()}));
        return;
    }  // author查询
    if (keyword.has_value()) {
        book_._show_(Book::Trait_Keyword, keyword.value(), shell_->ostr_);
        ReportDetail(Log::EventType::Show, Details({"keyword", keyword.value()}));
        return;
    }  // keyword查询
}
void Kernel::_buy_(const Book::ISBN &isbn, const std::size_t &quantity) {
    if (GetPrivilege() == User::Privilege::Guest) {
        ReportProblem<true>("buy", Log::EventType::NotAvailableForGuest);
        INVALID;
    }
    if (quantity == 0) {
        ReportProblem<true>("buy", Log::EventType::BookQuantityCannotBeZero);
        INVALID;
    }
    Money money = 0;
    try {
        money = book_._buy_(isbn, quantity);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("buy", Log::EventType::BookNotFound, isbn);
                break;
            case 1:
                ReportProblem<true>("buy", Log::EventType::StockIsNotEnough, isbn);
                break;
            default:
                ReportProblem<false>("buy", Log::EventType::Unexpected);
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("buy", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::Buy,
                 Details({isbn, std::to_string(quantity), Book::Utils::to_string(money)}));
    system_log_._buy_(isbn, quantity, money);
    shell_->ostr_ << Book::Utils::reserve_two_decimal(money) << '\n';
}
void Kernel::_select_(const Book::ISBN &isbn) {
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        ReportProblem<true>("select", Log::EventType::PrivilegeNotEnough, isbn);
        INVALID;
    }

    book_._select_(isbn);
    ReportDetail(Log::EventType::Select, isbn);

    if (user_stack_.top().second != 0) {
        book_stack_[user_stack_.top().second].second--;

        // 最后一个取消选中，清除选取痕迹
        if (book_stack_[user_stack_.top().second].second == 0) {
            find_book_stack_index_.erase(book_stack_[user_stack_.top().second].first);
            book_stack_.pop_back();
        }
    }  // 取消选中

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
        ReportProblem<true>("modify", Log::EventType::PrivilegeNotEnough);
        INVALID;
    }
    if (user_stack_.top().second == 0) {
        ReportProblem<true>("modify", Log::EventType::NotSelectedAnyBook);
        INVALID;
    }
    const Book::ISBN &selected = book_stack_[user_stack_.top().second].first;
    try {
        book_._modify_(selected, isbn, bookname, author, keyword, price);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 1:
                ReportProblem<true>("modify", Log::EventType::IsbnAlreadyExist, isbn.value());
                break;
            default:
                ReportProblem<false>("modify", Log::EventType::Unexpected);
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("modify", Log::EventType::Unexpected);
        INVALID;
    }

    // 记录信息
    ReportDetail(
        Log::EventType::Modify,
        Details({selected, isbn.value_or(Book::ISBN()), bookname.value_or(Book::Bookname()),
                 author.value_or(Book::Author()), keyword.value_or(Book::Keyword()),
                 price.has_value() ? std::to_string(price.value()) : ""}));

    if (isbn.has_value()) {
        auto it = find_book_stack_index_.find(selected);
        std::size_t slot = it->second;
        book_stack_[slot].first = isbn.value();  // 换ISBN
        find_book_stack_index_.erase(it);
        find_book_stack_index_.emplace(isbn.value(), slot);
    }
}
void Kernel::_import_(const std::size_t &quantity,
                      const std::size_t &total_cost) {  // 特别注意，钱的单位都是分
    if (std::size_t(GetPrivilege()) < std::size_t(User::Privilege::Staff)) {
        ReportProblem<true>("import", Log::EventType::PrivilegeNotEnough);
        INVALID;
    }
    if (user_stack_.top().second == 0) {
        ReportProblem<true>("import", Log::EventType::NotSelectedAnyBook);
        INVALID;
    }
    const Book::ISBN &selected = book_stack_[user_stack_.top().second].first;
    if (quantity == 0) {
        ReportProblem<true>("import", Log::EventType::BookQuantityCannotBeZero);
        INVALID;
    }
    if (total_cost == 0) {
        ReportProblem<true>("import", Log::EventType::CostCannotBeZero);
        INVALID;
    }

    try {
        book_._import_(selected, quantity);
    } catch (...) {
        ReportProblem<false>("import",
                             Log::EventType::Unexpected);  // 正常情况下，任何错误码都不应出现
        INVALID;
    }

    ReportDetail(Log::EventType::Import,
                 Details({selected, std::to_string(quantity), std::to_string(total_cost)}));
    system_log_._import_(selected, quantity, total_cost);
}

void Kernel::_show_finance_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        ReportProblem<true>("show finance", Log::EventType::OnlyAvailableForManager);
        INVALID;
    }

    system_log_._show_finance_(shell_->ostr_);
    ReportDetail(Log::EventType::ShowFinance);
}
void Kernel::_show_finance_(const std::size_t &count) {
    if (GetPrivilege() != User::Privilege::Manager) {
        ReportProblem<true>("show finance", Log::EventType::OnlyAvailableForManager);
        INVALID;
    }

    try {
        system_log_._show_finance_(count, shell_->ostr_);
    } catch (std::size_t error_code) {
        switch (error_code) {
            case 0:
                ReportProblem<true>("show finance", Log::EventType::TooManyTrades,
                                    std::to_string(count));
                break;
            default:
                ReportProblem<false>("show finance", Log::EventType::Unexpected);
        }
        INVALID;
    } catch (...) {
        ReportProblem<false>("show finance", Log::EventType::Unexpected);
        INVALID;
    }

    ReportDetail(Log::EventType::ShowFinance, std::to_string(count));
}
void Kernel::_log_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        ReportProblem<true>("log", Log::EventType::OnlyAvailableForManager);
        INVALID;
    }

    ReportDetail(Log::EventType::Log);
    system_log_._log_(shell_->ostr_);
}
void Kernel::_report_finance_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        ReportProblem<true>("report finance", Log::EventType::OnlyAvailableForManager);
        INVALID;
    }

    ReportDetail(Log::EventType::ReportFinance);
    system_log_._report_finance_(shell_->ostr_);
}
void Kernel::_report_employee_() {
    if (GetPrivilege() != User::Privilege::Manager) {
        ReportProblem<true>("report employee", Log::EventType::OnlyAvailableForManager);
        INVALID;
    }

    ReportDetail(Log::EventType::ReportEmployee);
    system_log_._report_employee_(shell_->ostr_, user_set_);
}

}  // namespace Kernel