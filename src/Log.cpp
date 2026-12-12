#include "Log.hpp"

#include <tuple>
#include <iomanip>
#include <ctime>
#include <sstream>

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

} // namespace Utils

void SystemLog::FinanceLog::_buy_(const Utils::Time &time, const Book::ISBN &isbn, std::size_t quantity, std::size_t money) {
    finance_.Insert(FinanceEvent(time, EventType::BuyBook, isbn, quantity, money));
}
void SystemLog::FinanceLog::_import_(const Utils::Time &time, const Book::ISBN &isbn, std::size_t quantity, std::size_t money) {
    finance_.Insert(FinanceEvent(time, EventType::ImportBook, isbn, quantity, money));
}
void ERR(const std::size_t &ERROR_CODE) {
    throw ERROR_CODE;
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
        ERR(0);
    }
    std::tuple<std::size_t, std::size_t> arglist{0, 0};
    finance_.Process(finance_.Size() - count, finance_.Size() - 1, [](const FinanceEvent &trade, void *arglist)->void {
        std::tuple<std::size_t, std::size_t> &temp = *reinterpret_cast<std::tuple<std::size_t, std::size_t> *>(arglist);
        if (trade.event_ == EventType::BuyBook) {
            std::get<0>(temp) += trade.money_;
        } else if (trade.event_ == EventType::ImportBook) {
            std::get<1>(temp) += trade.money_;
        }
    }, &arglist);
    ostr << std::fixed << std::setprecision(2)
         << "+ " << reserve_two_decimal(std::get<0>(arglist))
         << " - " << reserve_two_decimal(std::get<1>(arglist))
         << '\n';
}
void SystemLog::FinanceLog::_show_finance_(std::ostream &ostr) {
    std::tuple<std::size_t, std::size_t> arglist{0, 0};
    if (finance_.Size() > 0) {
        finance_.Process(0, finance_.Size() - 1, [](const FinanceEvent &trade, void *arglist)->void {
            std::tuple<std::size_t, std::size_t> &temp = *reinterpret_cast<std::tuple<std::size_t, std::size_t> *>(arglist);
            if (trade.event_ == EventType::BuyBook) {
                std::get<0>(temp) += trade.money_;
            } else if (trade.event_ == EventType::ImportBook) {
                std::get<1>(temp) += trade.money_;
            }
        }, &arglist);
    }
    ostr << std::fixed << std::setprecision(2)
         << "+ " << reserve_two_decimal(std::get<0>(arglist))
         << " - " << reserve_two_decimal(std::get<1>(arglist))
         << '\n';
    return;
}

void SystemLog::FinanceLog::_report_finance_(std::ostream &ostr) {
    ostr << "功能开发中...\n";
}
void SystemLog::StaffLog::_report_employee_(std::ostream &ostr) {
    ostr << "功能开发中...\n";
}
void SystemLog::_log_(std::ostream &ostr) {
    ostr << "功能开发中...\n";
}

}