#include "Shell.hpp"
#include "Book.hpp"
#include "User.hpp"

#include <cctype>
#include <optional>
#include <set>
#include <stdexcept>
#include <sstream>

#define Invalid throw std::runtime_error("Invalid")
namespace Shell {

std::optional<std::pair<Token, TokenStream> > Shell::Lexer(std::string command) {
    for (auto ch : command) {
        // 0x20 ~ 0x7e 是所有的、可打印的ASCLL字符
        // 0x20 ~ 0x7e 以外的字符都不是可打印的ASCLL字符
        // 0x20是空格，虽然不可见，但是可打印
        // 0x09是Tab，0x0a是换行，0x0d是回车。它们属于控制字符，不是可打印字符
        // 0x7f是Del，也是控制字符
        if (ch < '\x20' || ch > '\x7e') { // 不可打印字符
            Invalid;
        }
    }
    std::istringstream istr(command);
    Token cname{}, token{};
    TokenStream ctks{};
    if (!(istr >> cname)) {
        return std::nullopt;
    }
    while (istr >> token) {
        ctks.push_back(token);
    }
    return std::make_pair(cname, ctks);
}
void RemoveFirst(TokenStream &tokenstream) {
    TokenStream temp = tokenstream;
    tokenstream.pop_back();
    for (std::size_t i = 0; i < tokenstream.size(); ++i) {
        tokenstream[i] = temp[i + 1];
    }
}
void Shell::Execute(std::pair<Token, TokenStream> command) {
    Token cname = command.first;
    TokenStream &ctks = command.second;
    if (cname == "quit" || cname == "exit") {
        if (ctks.size()) {
            Invalid; // 多余参数
        }
        run_ = false; // 终止运行
        return;
    }
    if (cname == "su") {
        _su_(ctks);
        return;
    }
    if (cname == "logout") {
        _logout_(ctks);
        return;
    }
    if (cname == "register") {
        _register_(ctks);
        return;
    }
    if (cname == "passwd") {
        _passwd_(ctks);
        return;
    }
    if (cname == "useradd") {
        _useradd_(ctks);
        return;
    }
    if (cname == "delete") {
        _delete_(ctks);
        return;
    }
    
    if (cname == "show") { // show finance 也会进入这一分支
        if (ctks.size() && ctks[0] == "finance") {
            RemoveFirst(ctks);
            _show_finance_(ctks);
            return;
        }
        _show_(ctks);
        return;
    }
    if (cname == "buy") {
        _buy_(ctks);
        return;
    }
    if (cname == "select") {
        _select_(ctks);
        return;
    }
    if (cname == "modify") {
        _modify_(ctks);
        return;
    }
    if (cname == "import") {
        _import_(ctks);
        return;
    }

    if (cname == "log") {
        _log_(ctks);
        return;
    }
    if (cname == "report") { // report 的两个指令都会归入report
        if (ctks.size() && ctks[0] == "finance") {
            RemoveFirst(ctks);
            _report_finance_(ctks);
            return;
        }
        if (ctks.size() && ctks[0] == "employee") {
            RemoveFirst(ctks);
            _report_employee_(ctks);
            return;
        }
        Invalid; // 未知命令
    }
    Invalid; // 未知命令
}

User::UserID UserID(const std::string &str) {
    if (str.size() > User::UserID_MaxLength) {
        Invalid; // 长度过长
    }
    for (auto ch : str) {
        if (std::isdigit(ch)) {
            continue; // 数字合法
        }
        if (ch == '_') {
            continue; // 下划线合法
        }
        if ('a' <= ch && ch <= 'z') {
            continue; // 小写字母合法
        }
        if ('A' <= ch && ch <= 'Z') {
            continue; // 大写字母合法
        }
        Invalid; // 不合法
    }
    return User::UserID(str);
}
User::Password Password(const std::string &str) {
    if (str.size() > User::Password_MaxLength) {
        Invalid; // 长度过长
    }
    for (auto ch : str) {
        if (std::isdigit(ch)) {
            continue; // 数字合法
        }
        if (ch == '_') {
            continue; // 下划线合法
        }
        if ('a' <= ch && ch <= 'z') {
            continue; // 小写字母合法
        }
        if ('A' <= ch && ch <= 'Z') {
            continue; // 大写字母合法
        }
        Invalid; // 不合法
    }
    return User::Password(str);
}
User::Username Username(const std::string &str) {
    if (str.size() > User::Username_MaxLength) {
        Invalid; // 长度过长
    }
    // 不可见字符都会被getline视为分隔符而切割
    return User::Username(str);
}
User::Privilege Privilege(const std::string &str) {
    if (str.size() != 1) {
        Invalid;
    }
    switch (str[0]) {
        case '0' :
            return User::Privilege::Guest;
        case '1' :
            return User::Privilege::Customer;
        case '3' :
            return User::Privilege::Staff;
        case '7' :
            return User::Privilege::Manager;
        default:
            Invalid;
    }
}

Book::ISBN ISBN(const std::string &str) {
    if (str.size() > Book::ISBN_MaxLength) {
        Invalid; // 长度过长
    }
    // 不可见字符都会被getline视为分隔符而切割
    return Book::ISBN(str);
}
Book::Bookname Bookname(const std::string &str) {
    if (str.size() > Book::Bookname_MaxLength) {
        Invalid; // 长度过长
    }
    for (auto ch : str) {
        if (ch == '\"') {
            Invalid;
        }
    }
    return Book::Bookname(str);
}
Book::Author Author(const std::string &str) {
    if (str.size() > Book::Author_MaxLength) {
        Invalid; // 长度过长
    }
    for (auto ch : str) {
        if (ch == '\"') {
            Invalid;
        }
    }
    return Book::Author(str);
}
Book::Keyword Keyword(const std::string &str) {
    if (str.size() > Book::Keyword_MaxLength) {
        Invalid; // 长度过长
    }
    for (auto ch : str) {
        if (ch == '\"') {
            Invalid;
        }
    }
    std::set<std::string> is_appeared{};
    std::string cpy{}, tempstr{};
    cpy = str + '|';
    for (auto ch : cpy) {
        if (ch == '|') {
            if (tempstr.empty()) {
                Invalid; // 内容为空
            }
            if (is_appeared.find(tempstr) != is_appeared.end()) {
                Invalid; // 重复内容
            }
            is_appeared.insert(tempstr);
            tempstr.clear();
        } else {
            tempstr.push_back(ch);
        }
    }
    return Book::Keyword(str);
}

std::size_t Integer(const std::string &str) {
    if (str.size() > 10) {
        Invalid;
    }
    std::size_t res = 0;
    for (auto ch : str) {
        if (!isdigit(ch)) {
            Invalid;
        }
        res = res * 10 + (ch ^ 48);
    }
    if (res > 2147483647) {
        Invalid;
    }
    return res;
}
std::size_t Decimal(std::string str) {
    if (str.size() > 13) {
        Invalid;
    }
    bool is_decimal = false;
    for (std::size_t i = 0; i < str.size(); ++i) {
        if (str[i] == '.') {
            if (is_decimal) {
                Invalid; // 重复输入小数点
            }
            is_decimal = true; // 小数点出现
            if ((i == 0) || (i + 1 == str.size())) {
                Invalid; // 不允许.01或者10.这样的数据
            }
            switch (str.size() - i) {
                case 2 : // 一位小数
                    str.push_back('0'); // 补齐
                    break;
                case 3 : // 两位小数
                    break;
                default:
                    Invalid; // 其他位数的小数
            }
            continue;
        }
        if (!std::isdigit(str[i])) {
            Invalid; // 小数点以外的非数字字符
        }
    }
    if (!is_decimal) { // 0位小数
        str += "00";
    }
    std::size_t res = 0;
    for (auto ch : str) {
        if (!isdigit(ch)) {
            continue; // 这是唯一的小数点
        }
        res = res * 10 + (ch ^ 48);
    }
    return res;
}

void Shell::_su_(const TokenStream &command) {
    switch (command.size()) {
        case 1:
            kernel_->_su_(UserID(command[0]));
            break;
        case 2:
            kernel_->_su_(UserID(command[0]), Password(command[1]));
            break;
        default:
            Invalid;
    }
}
void Shell::_logout_(const TokenStream &command) {
    if (command.size()) {
        Invalid; // 多余参数
    }
    kernel_->_logout_();
}
void Shell::_register_(const TokenStream &command) {
    if (command.size() != 3) {
        Invalid;
    }
    kernel_->_register_(UserID(command[0]), Password(command[1]), Username(command[2]));
}
void Shell::_passwd_(const TokenStream &command) {
    switch (command.size()) {
        case 2:
            kernel_->_passwd_(UserID(command[0]), Password(command[1]));
            break;
        case 3:
            kernel_->_passwd_(UserID(command[0]), Password(command[1]), Password(command[2]));
            break;
        default:
            Invalid;
    }
}
void Shell::_useradd_(const TokenStream &command) {
    if (command.size() != 4) {
        Invalid;
    }
    kernel_->_useradd_(UserID(command[0]), Password(command[1]), Privilege(command[2]), Username(command[3]));
}
void Shell::_delete_(const TokenStream &command) {
    if (command.size() != 1) {
        Invalid;
    }
    kernel_->_delete_(UserID(command[0]));
}

std::pair<std::string, std::string> Split(std::string parameter) {
    if (parameter[0] != '-') {
        Invalid;
    }
    bool is_eq = false;
    std::string first_str{};
    std::size_t i = 1;
    for (; i < parameter.size(); ++i) {
        if (parameter[i] == '=') {
            is_eq = true;
            break;
        }
        first_str.push_back(parameter[i]);
    }
    if (!is_eq) {
        Invalid;
    }
    if (first_str.empty()) {
        Invalid;
    }
    // 现在，i指向等号
    std::string second_str{};
    if (first_str == "ISBN" || first_str == "price") {
        for (++i; i < parameter.size(); ++i) {
            second_str.push_back(parameter[i]);
        }
    } else if (first_str == "name" || first_str == "author" || first_str == "keyword") {
        ++i;
        if (i >= parameter.size()) {
            Invalid;
        }
        if (parameter[i] != '\"') {
            Invalid;
        }
        for (++i; i < parameter.size(); ++i) {
            if (i + 1 != parameter.size()) {
                second_str.push_back(parameter[i]);
            } else {
                if (parameter[i] != '\"') {
                    Invalid;
                }
            }
        }
    } else {
        Invalid;
    }
    if (second_str.empty()) {
        Invalid;
    }
    return std::make_pair(first_str, second_str);
}
void Shell::_show_(const TokenStream &command) {
    std::pair<std::string, std::string> parameter;
    switch (command.size()) {
        case 0:
            kernel_->_show_(std::nullopt, std::nullopt, std::nullopt, std::nullopt);
            break;
        case 1:
            parameter = Split(command[0]);
            if (parameter.first == "ISBN") {
                kernel_->_show_(ISBN(parameter.second),
                                std::nullopt, 
                                std::nullopt, 
                                std::nullopt);
            } else if (parameter.first == "name") {
                kernel_->_show_(std::nullopt,
                                Bookname(parameter.second), 
                                std::nullopt, 
                                std::nullopt);
            } else if (parameter.first == "author") {
                kernel_->_show_(std::nullopt, 
                                std::nullopt, 
                                Author(parameter.second), 
                                std::nullopt);
            } else if (parameter.first == "keyword") {
                Book::Keyword temp = Keyword(parameter.second);
                if (Book::Utils::KeywordLexer(temp).size() != 1) {
                    Invalid;
                }
                kernel_->_show_(std::nullopt, 
                                std::nullopt, 
                                std::nullopt, 
                                temp);
            } else {
                Invalid;
            }
            break;
        default:
            Invalid;
    }
}
void Shell::_buy_(const TokenStream &command) {
    if (command.size() != 2) {
        Invalid;
    }
    kernel_->_buy_(ISBN(command[0]), Integer(command[1]));
}
void Shell::_select_(const TokenStream &command) {
    if (command.size() != 1) {
        Invalid;
    }
    kernel_->_select_(ISBN(command[0]));
}
void Shell::_modify_(const TokenStream &command) {
    if (command.empty()) {
        Invalid;
    }
    std::optional<Book::ISBN> isbn = std::nullopt;
    std::optional<Book::Bookname> bookname = std::nullopt;
    std::optional<Book::Author> author = std::nullopt;
    std::optional<Book::Keyword> keyword = std::nullopt;
    std::optional<std::size_t> price = std::nullopt;
    for (auto str : command) {
        auto parameter = Split(str);
        if (parameter.first == "ISBN") {
            if (isbn.has_value()) {
                Invalid;
            }
            isbn = ISBN(parameter.second);
        } else if (parameter.first == "name") {
            if (bookname.has_value()) {
                Invalid;
            }
            bookname = Bookname(parameter.second);
        } else if (parameter.first == "author") {
            if (author.has_value()) {
                Invalid;
            }
            author = Author(parameter.second);
        } else if (parameter.first == "keyword") {
            if (keyword.has_value()) {
                Invalid;
            }
            keyword = Keyword(parameter.second);
        } else if (parameter.first == "price") {
            if (price.has_value()) {
                Invalid;
            }
            price = Decimal(parameter.second);
        } else {
            Invalid;
        }
    }
    kernel_->_modify_(isbn, bookname, author, keyword, price);
}
void Shell::_import_(const TokenStream &command) {
    if (command.size() != 2) {
        Invalid;
    }
    kernel_->_import_(Integer(command[0]), Decimal(command[1]));
}

void Shell::_show_finance_(const TokenStream &command) {
    switch (command.size()) {
        case 0:
            kernel_->_show_finance_();
            break;
        case 1:
            kernel_->_show_finance_(Integer(command[0]));
            break;
        default:
            Invalid;
    }
}
void Shell::_log_(const TokenStream &command) {
    if (command.size()) {
        Invalid;
    }
    kernel_->_log_();
}
void Shell::_report_finance_(const TokenStream &command) {
    if (command.size()) {
        Invalid;
    }
    kernel_->_report_finance_();
}
void Shell::_report_employee_(const TokenStream &command) {
    if (command.size()) {
        Invalid;
    }
    kernel_->_report_employee_();
}

} // namespace Shell