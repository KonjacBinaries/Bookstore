#include "Log.hpp"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#define THROW_ERROR(x) throw std::size_t(x)

// 系统总体日志
namespace Log {

namespace Utils {

Time CurrentTime() {
    return std::time(nullptr);
}

std::string Format(Time now) {
    const std::tm *local = std::localtime(&now);
    std::ostringstream temp{};
    temp << std::put_time(local, "%Y/%m/%d %H:%M:%S");
    return temp.str();
}

}  // namespace Utils

namespace {

EventType ReadEventType(const std::string &text) {
    std::size_t type = 0;
    std::istringstream istr(text);
    istr >> type;
    if (type <= static_cast<std::size_t>(EventType::None) ||
        type >= static_cast<std::size_t>(EventType::END)) {
        return EventType::None;  // 有效事件范围之外的无效事件
    }
    return static_cast<EventType>(type);
}

// 事件信息。other_里的信息槽位按需分配
struct Event {
    std::string time_{}, userid_{}, username_{};
    EventType type_ = EventType::None;
    EventType problem_ = EventType::None;
    User::Privilege privilege_ = User::Privilege::Guest;
    std::string other_[6]{};
};

// 读入事件
bool ReadEvent(std::istream &input, Event &event) {
    std::string line{};
    while (std::getline(input, line)) {
        std::istringstream istr(line);
        std::string type, privilege;
        // \t是先前约定的信息分隔符
        // 时间字符串中间是有一个空格的，所以不能用空格分词。必须用\t才行
        if ((!std::getline(istr, event.time_, '\t')) || (!std::getline(istr, type, '\t')) ||
            (!std::getline(istr, event.userid_, '\t')) ||
            (!std::getline(istr, event.username_, '\t')) ||
            (!std::getline(istr, privilege, '\t'))) {
            continue;
        }
        event.type_ = ReadEventType(type);
        if (event.type_ <= EventType::None || event.type_ >= EventType::Unexpected) {
            // 不是事件类型
            continue;
        }
        std::size_t priv = 0;  // 权限
        std::istringstream pstr(privilege);
        pstr >> priv;
        event.privilege_ = static_cast<User::Privilege>(priv);
        for (auto &detail : event.other_) {
            detail.clear();  // 清空上次的数据
            std::getline(istr, detail,
                         '\t');  // 截取出的这一行可能没有这么多数据，但是不会导致任何问题
        }
        event.problem_ = EventType::None;
        if (event.type_ == EventType::Warn || event.type_ == EventType::Error) {
            event.problem_ = ReadEventType(event.other_[1]);
        }
        return true;
    }
    return false;
}

// 拼接用户信息（UID + Username）
std::string GetUserInfo(const std::string &userid, const User::Username &username) {
    return "\"" + userid + "\"" +
           (username.Empty() ? ""
                             : "(Username: " + std::string(username) + ")");  // 空username不输出
}

// 拼接操作员信息（包括权限）
std::string GetOperatorInfo(const Event &event) {
    std::string operator_type{};
    switch (event.privilege_) {
        case User::Privilege::Manager:
            operator_type = "Manager";
            break;
        case User::Privilege::Staff:
            operator_type = "Staff";
            break;
        case User::Privilege::Customer:
            operator_type = "Customer";
            break;
        default:
            return "Guest";
    }
    return operator_type + " " + GetUserInfo(event.userid_, event.username_);
}

// 拼接问题信息
std::string GetProblemInfo(const Event &event) {
    const auto &data = event.other_;
    switch (event.problem_) {
        case EventType::UserNotFound:
            return "User " + GetUserInfo(data[2], data[3]) + " does not exist.";
        case EventType::CannotSuWithoutPassword:
            return "Your privilege must be higher than that of " + GetUserInfo(data[2], data[3]) +
                   ".";
        case EventType::WrongPassword:
            return "Incorrect password for " + GetUserInfo(data[2], data[3]) + ".";
        case EventType::UserAlreadyExist:
            return "User " + GetUserInfo(data[2], data[3]) + " already exists.";
        case EventType::UserNotLoggedOut:
            return "User " + GetUserInfo(data[2], data[3]) + " has not logged out.";
        case EventType::UserStackIsEmpty:
            return "The login stack is empty.";
        case EventType::NotAvailableForGuest:
            return "Please log in first.";
        case EventType::CannotPasswdWithoutPassword:
            return "Only the manager can change a password without the old one.";
        case EventType::CannotAddGuestUser:
            return "The new user cannot be a guest.";
        case EventType::PrivilegeNotEnough:
            return data[2].empty()
                       ? "Insufficient privilege."
                       : "Insufficient privilege to select the book (ISBN: " + data[2] + ").";
        case EventType::TooManyFilters:
            return "Only one search condition is allowed.";
        case EventType::BookQuantityCannotBeZero:
            return "The quantity must be positive.";
        case EventType::BookNotFound:
            return "Book \"" + data[2] + "\" does not exist.";
        case EventType::StockIsNotEnough:
            return "Insufficient stock for book \"" + data[2] + "\".";
        case EventType::NotSelectedAnyBook:
            return "No book is selected.";
        case EventType::IsbnAlreadyExist:
            return "The ISBN \"" + data[2] + "\" already exists.";
        case EventType::CostCannotBeZero:
            return "The import cost must be positive.";
        case EventType::OnlyAvailableForManager:
            return "Only the shop manager can access this information.";
        case EventType::TooManyTrades:
            return "The requested count (" + data[2] + ") exceeds the number of transactions.";
        default:
            return "An unexpected error occurred.";
    }
}

// 单位转换（分 → 元）
std::string GetMoneyAmount(const std::string &cents) {
    Money value = 0;
    for (char ch : cents) {
        value = (value << 3) + (value << 1) + (ch ^ 48);
    }
    return Book::Utils::reserve_two_decimal(value);
}

// 拼接信息更改
std::string GetChangeInfo(const std::string &value) {
    return value.empty()
               ? "Unchanged"
               : ("\"" + value + "\"");  // 约定新信息必须在引号里面，所以不带引号的一定是Unchanged
}

// 拼接日志信息
std::string GenerateLog(const Event &event) {
    const auto &data = event.other_;
    std::string _operator = GetOperatorInfo(event);
    switch (event.type_) {
        case EventType::Launch:
            return "Kernel launched successfully.";
        case EventType::Close:
            return "Kernel closed successfully.";
        case EventType::Error:
            return _operator + " failed to execute \"" + data[0] +
                   "\". Fatal error: " + GetProblemInfo(event);
        case EventType::Warn:
            return _operator + " failed to execute \"" + data[0] + "\". " + GetProblemInfo(event);
        case EventType::Su:
            return _operator + " logged in.";
        case EventType::Logout:
            return _operator + " logged out.";
        case EventType::Register:
            return _operator + " registered the account " + GetUserInfo(data[0], data[1]) + ".";
        case EventType::UserAdd:
            return _operator + " created the account " + GetUserInfo(data[0], data[1]) +
                   " (privilege: " + data[2] + ").";
        case EventType::Passwd:
            return _operator + " changed " + GetUserInfo(data[0], data[1]) +
                   "'s password.";  // 日志里面不记录密码
        case EventType::Delete:
            return _operator + " deleted the account " + GetUserInfo(data[0], data[1]) + ".";
        case EventType::Show:
            return data[0].empty()
                       ? _operator + " showed all books."
                       : _operator + " showed books whose " + data[0] + " is \"" + data[1] + "\".";
        case EventType::Select:
            return _operator + " selected (or created) the book \"" + data[0] + "\".";
        case EventType::Modify: {
            std::string price =
                data[5].empty()
                    ? "Unchanged"
                    : (GetMoneyAmount(data[5]) +
                       " CNY");  // 因为price本来就不可能有引号，所以没必要给新的price套引号
            return _operator + " changed the information of the book \"" + data[0] +
                   "\". Changes: {ISBN = " + GetChangeInfo(data[1]) +
                   ", Bookname = " + GetChangeInfo(data[2]) +
                   ", Author = " + GetChangeInfo(data[3]) +
                   ", Keyword = " + GetChangeInfo(data[4]) + ", Price = " + price + "}.";
        }
        case EventType::Import:
            return _operator + " imported " + data[1] + " books(ISBN: " + data[0] + "), costing " +
                   GetMoneyAmount(data[2]) + " CNY.";
        case EventType::Buy:
            return _operator + " bought " + data[1] + " books(ISBN: " + data[0] + "), paying " +
                   GetMoneyAmount(data[2]) + " CNY.";
        case EventType::ShowFinance:
            return _operator + (data[0].empty() ? " viewed all transactions."
                                                : " viewed the last " + data[0] + " transactions.");
        case EventType::ReportFinance:
            return _operator + " requested the finance report.";
        case EventType::ReportEmployee:
            return _operator + " requested the staff report.";
        case EventType::Log:
            return _operator + " requested the system log.";
        default:
            return "Unknown event.";
    }
}

}  // namespace

void SystemLog::Report(EventType type, const std::string &userid, const std::string &username,
                       User::Privilege privilege, const std::string &data, bool staff_change) {
    // 时间里可能带空格，约定\t作为分词符
    std::string line = Utils::Format(Utils::CurrentTime()) + "\t" +
                       std::to_string(static_cast<std::size_t>(type)) + "\t" + userid + "\t" +
                       username + "\t" + std::to_string(std::size_t(privilege)) + "\t" +
                       data;      // 拼接信息要素
    system_log_ << line << '\n';  // 写盘
    bool staff_operation = false;
    // staff_operation说的是信息是不是员工的操作
    // staff_change说的是是不是涉及员工的变动（注册、销号）
    switch (type) {
        case EventType::Buy:
            [[fallthrough]];  // 这两项的汇报目标一致，都是财报
        case EventType::Import:
            finance_log_.Report(line);
            staff_operation = true;
            break;
        case EventType::UserAdd:
            [[fallthrough]];  // 这四项都只是标记一下员工操作即可
        case EventType::Passwd:
            [[fallthrough]];
        case EventType::Select:
            [[fallthrough]];
        case EventType::Modify:
            staff_operation = true;
            break;
        default:
            staff_operation = false;
            break;
    }
    // 员工操作和员工变动都要计入员工日志
    if (staff_change || ((privilege == User::Privilege::Staff) && staff_operation)) {
        staff_log_.Report(line);
    }
}

void SystemLog::FinanceLog::_buy_(const Utils::Time &time, const Book::ISBN &isbn,
                                  std::size_t quantity, Money money) {
    finance_.Insert(FinanceEvent(time, EventType::Buy, isbn, quantity, money));
}
void SystemLog::FinanceLog::_import_(const Utils::Time &time, const Book::ISBN &isbn,
                                     std::size_t quantity, Money money) {
    finance_.Insert(FinanceEvent(time, EventType::Import, isbn, quantity, money));
}
void SystemLog::FinanceLog::_show_finance_(std::size_t count, std::ostream &ostr) {
    if (count == 0) {
        ostr << '\n';
        return;
    }
    if (count > finance_.Size()) {
        THROW_ERROR(0);
    }
    std::tuple<Money, Money> arglist{0, 0};
    finance_.Process(
        finance_.Size() - count, finance_.Size() - 1,
        [](const FinanceEvent &trade, void *arglist) -> void {
            std::tuple<Money, Money> &temp = *reinterpret_cast<std::tuple<Money, Money> *>(arglist);
            switch (trade.event_) {
                case EventType::Buy:
                    std::get<0>(temp) += trade.money_;
                    break;
                case EventType::Import:
                    std::get<1>(temp) += trade.money_;
                    break;
                default:
                    break;
            }
        },
        &arglist);
    ostr << "+ " << Book::Utils::reserve_two_decimal(std::get<0>(arglist)) << " - "
         << Book::Utils::reserve_two_decimal(std::get<1>(arglist)) << '\n';
}
void SystemLog::FinanceLog::_show_finance_(std::ostream &ostr) {
    std::tuple<Money, Money> arglist{0, 0};
    if (finance_.Size() > 0) {
        finance_.Process(
            0, finance_.Size() - 1,
            [](const FinanceEvent &trade, void *arglist) -> void {
                std::tuple<Money, Money> &temp =
                    *reinterpret_cast<std::tuple<Money, Money> *>(arglist);
                switch (trade.event_) {
                    case EventType::Buy:
                        std::get<0>(temp) += trade.money_;
                        break;
                    case EventType::Import:
                        std::get<1>(temp) += trade.money_;
                        break;
                    default:
                        break;
                }
            },
            &arglist);
    }
    ostr << "+ " << Book::Utils::reserve_two_decimal(std::get<0>(arglist)) << " - "
         << Book::Utils::reserve_two_decimal(std::get<1>(arglist)) << '\n';
    return;
}

void SystemLog::FinanceLog::_report_finance_(std::ostream &ostr) {
    finance_log_.flush();                            // 落盘
    std::ifstream input(file_finance_log_);          // 读入流
    std::ofstream output(output_finance_log_path_);  // 输出流

    // 先统计收支
    Money income = 0, expense = 0;
    std::size_t sale_count = 0, import_count = 0;
    for (std::size_t i = 0; i < finance_.Size(); ++i) {
        const FinanceEvent &trade = finance_.Read(i);
        switch (trade.event_) {
            case EventType::Buy:
                ++sale_count;
                income += trade.money_;
                break;
            case EventType::Import:
                ++import_count;
                expense += trade.money_;
                break;
            default:
                break;
        }
    }

    std::string money_change;
    if (income >= expense) {
        money_change = Book::Utils::reserve_two_decimal(income - expense);
    } else {
        money_change = "-" + Book::Utils::reserve_two_decimal(expense - income);
    }

    // 报表中金额的单位是元
    const std::string line(144, '-');
    output << "< Finance Reports >\n" << line << '\n';
    output << "Generated at: " << Utils::Format(Utils::CurrentTime()) << "    Currency: CNY\n";
    output << "Transactions: " << finance_.Size() << "    Sales: " << sale_count
           << "    Imports: " << import_count << '\n';
    output << "Total income  " << std::setw(32) << Book::Utils::reserve_two_decimal(income) << '\n';
    output << "Total expense " << std::setw(32) << Book::Utils::reserve_two_decimal(expense)
           << '\n';
    output << "Net cash flow " << std::setw(32) << money_change << '\n' << line << '\n';

    // 按交易顺序输出明细
    output << std::left << std::setw(8) << "No." << std::setw(21) << "Time" << std::setw(9)
           << "Type" << std::setw(22) << "ISBN" << std::right << std::setw(12) << "Quantity"
           << std::setw(32) << "Amount (CNY)" << "  Operator" << '\n'
           << line << '\n';
    Event event;
    for (std::size_t i = 0; i < finance_.Size(); ++i) {
        // finance_和finance.log中的记录一一对应，同步读取即可获得全部信息
        // 读入finance_中的记录
        const FinanceEvent &trade = finance_.Read(i);
        // 读入finance.log中的记录
        std::string record;
        std::getline(input, record);
        std::istringstream information(record);
        bool found = ReadEvent(information, event);
        std::string operator_info = found ? GetOperatorInfo(event) : "-";
        std::string time = found ? event.time_ : Utils::Format(trade.time_);
        bool is_sale = (trade.event_ == EventType::Buy);
        std::string amount = (is_sale ? "+" : "-") + Book::Utils::reserve_two_decimal(trade.money_);
        output << std::left << std::setw(8) << i + 1 << std::setw(21) << time << std::setw(9)
               << (is_sale ? "[Sell]" : "[Import]") << std::setw(22) << std::string(trade.book_)
               << std::right << std::setw(12) << trade.quantity_ << std::setw(32) << amount << "  "
               << operator_info << '\n';
    }
    output << line << '\n';
    ostr << "Finance report has been written to <" << output_finance_log_path_ << ">.\n";
}
void SystemLog::StaffLog::_report_employee_(std::ostream &ostr,
                                            const std::multiset<User::UserID> &user_set) {
    staff_log_.flush();                            // 落盘
    std::ifstream input(file_staff_log_);          // 读入流
    std::ofstream output(output_staff_log_path_);  // 输出流

    struct StaffInfo {
        std::string userid_, username_, join_, left_;  // 后两个是入职时间和离职时间
        std::size_t count_ = 0;                        // 统计员工操作数量
    };
    std::vector<StaffInfo> staff;
    std::map<std::string, std::size_t> current;  // 在任员工的下标
    Event event;
    while (ReadEvent(input, event)) {
        if (event.privilege_ == User::Privilege::Manager) {  // 员工日志出现店长操作则是员工变动
            const std::string &userid = event.other_[0];
            if (event.type_ == EventType::UserAdd) {
                current[userid] = staff.size();
                staff.push_back({userid, event.other_[1], event.time_, ""});  // 新员工入职
            } else if (event.type_ == EventType::Delete) {
                staff[current[userid]].left_ = event.time_;
                current.erase(userid);  // 老员工离职
            }
        } else {
            ++staff[current[event.userid_]].count_;  // 员工操作计数
        }
    }

    const std::string line(144, '-');
    output << "< Staff Reports >\n" << line << '\n';
    output << std::left << std::setw(8) << "No." << std::setw(32) << "User ID" << std::setw(32)
           << "Username" << std::setw(21) << "Joined" << std::setw(21) << "Left" << std::setw(10)
           << "Employed" << std::setw(10) << "Working" << "Operations\n"
           << line << '\n';
    for (std::size_t i = 0; i < staff.size(); ++i) {
        const StaffInfo &info = staff[i];
        bool is_employed = info.left_.empty();  // 是否仍然在职
        bool is_working =
            (is_employed && (user_set.count(User::UserID(info.userid_)) > 0));  // 是否正在工作
        output << std::setw(8) << i + 1 << std::setw(32) << info.userid_ << std::setw(32)
               << info.username_ << std::setw(21) << info.join_ << std::setw(21)
               << (is_employed ? "-" : info.left_) << std::setw(10) << (is_employed ? "Yes" : "No")
               << std::setw(10) << (is_working ? "Yes" : "No") << info.count_ << '\n';
    }
    output << line << "\nOperation details\n";

    // 输出详细日志
    input.clear();
    input.seekg(0);  // 重新读入
    current.clear();
    std::size_t number = 0;
    while (ReadEvent(input, event)) {
        if (event.privilege_ == User::Privilege::Manager) {  // 店长操作
            if (event.type_ == EventType::UserAdd) {
                current[event.other_[0]] =
                    ++number;  // 由于读入顺序一致，这里分配的序号和上面列表中的行号一致
            } else if (event.type_ == EventType::Delete) {
                current.erase(event.other_[0]);
            }
        } else {
            output << event.time_ << " #" << current[event.userid_] << ' ' << GenerateLog(event)
                   << '\n';
        }
    }
    ostr << "Staff report has been written to <" << output_staff_log_path_ << ">.\n";
}

void SystemLog::_log_(std::ostream &ostr) {
    system_log_.flush();
    std::ifstream input(file_system_log_);
    std::ofstream output(output_system_log_path_);
    output << "< System Logs >\n";
    Event event;
    while (ReadEvent(input, event)) {
        std::string type = "[Info]";  // 日志类型
        switch (event.type_) {
            case EventType::Warn:
                type = "[Warn]";
                break;
            case EventType::Error:
                type = "[Error]";
                break;
            default:
                break;
        }
        output << event.time_ << ' ' << type << ' ' << GenerateLog(event) << '\n';
    }
    ostr << "System log has been written to <" << output_system_log_path_ << ">.\n";
}

}  // namespace Log
