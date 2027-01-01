#pragma once

#include <set>
#include <string>
#include <vector>

#include "Book.hpp"
#include "File.hpp"
#include "Log.hpp"
#include "Shell.hpp"
#include "User.hpp"

namespace Shell {
class Shell;
}
namespace Kernel {
class Kernel {
private:
    friend class Shell::Shell;
    Shell::Shell *shell_;

    File::FileIO FileIO_Lock_;  // 防止其他FileIO析构而意外触发最终析构

    Log::SystemLog system_log_;

    Book::Book book_;
    User::User user_;

    User::User::UserInfo current_user_;
    std::stack<std::pair<User::UserID, std::size_t> >
        user_stack_;                        // 登录栈，后一项表示选中了哪个槽位的书（0表示未选中）
    std::multiset<User::UserID> user_set_;  // 速查登录的用户UID

    std::vector<std::pair<Book::ISBN, std::size_t> >
        book_stack_;  // 被选中的书(1-based) | 每个槽位(1-based)的书被选中了几次
    std::map<Book::ISBN, std::size_t> find_book_stack_index_;  // 通过书找到对应的槽位

    User::Privilege GetPrivilege() {
        if (user_stack_.empty()) {
            return User::Privilege::Guest;
        }
        return current_user_.privilege_;
    }

    std::string GetUserID() const;
    std::string GetUserInfo(const User::UserID &userid);
    void ReportDetail(Log::EventType type, const std::string &data = "", bool staff_change = false);
    template <bool is_normal>
    void ReportProblem(const std::string &operation, Log::EventType problem,
                       const std::string &data = "");

public:
    Kernel()
        : shell_(nullptr),
          FileIO_Lock_(),
          system_log_(),
          book_(),
          user_(),
          current_user_(),
          user_stack_(),
          user_set_(),
          book_stack_(),
          find_book_stack_index_() {
        ReportDetail(Log::EventType::Launch);
        book_stack_.push_back(std::make_pair(Book::ISBN(), 0));
    }
    ~Kernel() {
        ReportDetail(Log::EventType::Close);
    }

    // 调用者需要保证Kernel已经与Shell链接
    void Connect(Shell::Shell &shell) {
        shell_ = &shell;
    }

    // 参数合法性由Shell负责，Kernel只负责接受合法参数以及执行命令
    void _su_(const User::UserID &userid);
    void _su_(const User::UserID &userid, const User::Password &password);
    void _logout_();
    void _register_(const User::UserID &userid, const User::Password &password,
                    const User::Username &username);
    void _passwd_(const User::UserID &userid, const User::Password &new_password);
    void _passwd_(const User::UserID &userid, const User::Password &current_password,
                  const User::Password &new_password);
    void _useradd_(const User::UserID &userid, const User::Password &password,
                   const User::Privilege &privilege, const User::Username &username);
    void _delete_(const User::UserID &userid);

    void _show_(const std::optional<Book::ISBN> &isbn,
                const std::optional<Book::Bookname> &bookname,
                const std::optional<Book::Author> &author,
                const std::optional<Book::Keyword> &keyword);
    void _buy_(const Book::ISBN &isbn, const std::size_t &quantity);
    void _select_(const Book::ISBN &isbn);
    void _modify_(const std::optional<Book::ISBN> &isbn,
                  const std::optional<Book::Bookname> &bookname,
                  const std::optional<Book::Author> &author,
                  const std::optional<Book::Keyword> &keyword,
                  const std::optional<std::size_t> &price);
    void _import_(const std::size_t &quantity, const std::size_t &total_cost);

    void _show_finance_();
    void _show_finance_(const std::size_t &count);
    void _log_();
    void _report_finance_();
    void _report_employee_();
};

}  // namespace Kernel