#include "Log.hpp"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <tuple>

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

void SystemLog::FinanceLog::_buy_(const Utils::Time &time, const Book::ISBN &isbn,
                                  std::size_t quantity, Money money) {
    finance_.Insert(FinanceEvent(time, EventType::BuyBook, isbn, quantity, money));
}
void SystemLog::FinanceLog::_import_(const Utils::Time &time, const Book::ISBN &isbn,
                                     std::size_t quantity, Money money) {
    finance_.Insert(FinanceEvent(time, EventType::ImportBook, isbn, quantity, money));
}
std::string reserve_two_decimal(std::size_t value) {
    std::string pre = std::to_string(value / (std::size_t(100)));
    value %= (std::size_t(100));
    std::string suf = std::to_string(value);
    return pre + "." + (value < 10 ? "0" : "") + suf;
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
            if (trade.event_ == EventType::BuyBook) {
                std::get<0>(temp) += trade.money_;
            } else if (trade.event_ == EventType::ImportBook) {
                std::get<1>(temp) += trade.money_;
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
                if (trade.event_ == EventType::BuyBook) {
                    std::get<0>(temp) += trade.money_;
                } else if (trade.event_ == EventType::ImportBook) {
                    std::get<1>(temp) += trade.money_;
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

    std::string line;
    output << "< Finance Reports >\n";
    while (std::getline(input, line)) {
        output << line << '\n';
    }
    output.close();
    input.close();

    ostr << "Finance report has been written to <" << output_finance_log_path_ << ">.\n";
}
void SystemLog::StaffLog::_report_employee_(std::ostream &ostr) {
    staff_log_.flush();                            // 落盘
    std::ifstream input(file_staff_log_);          // 读入流
    std::ofstream output(output_staff_log_path_);  // 输出流

    std::string line;
    output << "< Staff Reports >\n";
    while (std::getline(input, line)) {
        output << line << '\n';
    }
    output.close();
    input.close();

    ostr << "Staff report has been written to <" << output_staff_log_path_ << ">.\n";
}
void SystemLog::_log_(std::ostream &ostr) {
    system_log_.flush();                            // 落盘
    std::ifstream input(file_system_log_);          // 读入流
    std::ofstream output(output_system_log_path_);  // 输出流

    std::string line;
    output << "< System Logs >\n";
    while (std::getline(input, line)) {
        output << line << '\n';
    }
    output.close();
    input.close();

    ostr << "System log has been written to <" << output_system_log_path_ << ">.\n";
}

}  // namespace Log