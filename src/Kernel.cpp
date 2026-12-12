#include "Kernel.hpp"

#include <stdexcept>

#define Invalid throw std::runtime_error("Invalid")

namespace Kernel {

void _su_(const User::UserID &userid);
void _su_(const User::UserID &userid, const User::Password &password);
void _logout_();
void _register_(const User::UserID &userid, const User::Password &password, const User::Username &username);
void _passwd_(const User::UserID &userid, const User::Password &new_password);
void _passwd_(const User::UserID &userid, const User::Password &current_password, const User::Password &new_password);
void _useradd_(const User::UserID &userid, const User::Password &password, const std::size_t &privilege, const User::Username &username);
void _delete_(const User::UserID &userid);

void _show_(const std::optional<Book::ISBN> &isbn,
            const std::optional<Book::Bookname> &bookname,
            const std::optional<Book::Author> &author,
            const std::optional<Book::Keyword> &keyword);
void _buy_(const Book::ISBN &isbn, const std::size_t &quantity);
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

} // namespace Kernel