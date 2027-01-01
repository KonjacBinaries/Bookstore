#pragma once
/**
 * 系统日志：包含全部信息
 * 员工日志：仅包含关键员工操作
 * 财务日志：仅包含关键财务信息
 */

#include <filesystem>
#include <fstream>
#include <string>

#include "Book.hpp"
#include "Structure.hpp"
#include "User.hpp"

namespace Kernel {

class Kernel;

}  // namespace Kernel

// 系统总体日志
namespace Log {

namespace Utils {

using Time = std::time_t;
Time CurrentTime();
std::string Format(Time now);

}  // namespace Utils

const std::filesystem::path directory_system_ = "system";
const std::filesystem::path file_system_log_ = "system.log";

const std::filesystem::path directory_report_ = "reports";
const std::filesystem::path file_finance_log_ = "finance.log";
const std::filesystem::path file_staff_log_ = "staff.log";

class SystemLog {
    friend Kernel::Kernel;

private:
    // 财务日志
    class FinanceLog {
    private:
        enum class EventType : std::size_t { None, BuyBook, ImportBook };
        struct FinanceEvent {
            Utils::Time time_;  // 时间
            EventType event_;   // 事件
            Book::ISBN book_;
            std::size_t quantity_;  // 数量
            Money money_;           // 资金量（分）
            FinanceEvent() : time_(0), event_(EventType::None), book_(), quantity_(0), money_(0) {}
            FinanceEvent(const Utils::Time &time, EventType event, const Book::ISBN &isbn,
                         std::size_t quantity, Money money)
                : time_(time), event_(event), book_(isbn), quantity_(quantity), money_(money) {}
        };
        Structure::Array<FinanceEvent, File::FileConfig::FileID::finance_block,
                         File::FileConfig::FileID::finance_index, Structure::DefaultBlockCapacity,
                         Structure::DefaultCacheCapacity>
            finance_;
        std::ofstream finance_log_;

        const std::filesystem::path output_finance_log_path_ =
            directory_report_ / file_finance_log_;

    public:
        FinanceLog() : finance_() {
            finance_log_.open(file_finance_log_, std::ios::app);
        }
        ~FinanceLog() {
            finance_log_.close();
        }

        void _buy_(const Utils::Time &time, const Book::ISBN &isbn, std::size_t quantity,
                   Money money);
        void _import_(const Utils::Time &time, const Book::ISBN &isbn, std::size_t quantity,
                      Money money);
        void _show_finance_(std::size_t count, std::ostream &ostr);
        void _show_finance_(std::ostream &ostr);
        void _report_finance_(std::ostream &ostr);

        void Report(std::string log) {
            finance_log_ << Utils::Format(Utils::CurrentTime()) << log << '\n';
        }

    } finance_log_;

    // 员工工作日志
    class StaffLog {
        std::ofstream staff_log_;

        const std::filesystem::path output_staff_log_path_ = directory_report_ / file_staff_log_;

    public:
        StaffLog() {
            staff_log_.open(file_staff_log_, std::ios::app);
        }
        ~StaffLog() {
            staff_log_.close();
        }

        void _report_employee_(std::ostream &ostr);

        void Report(std::string log) {
            staff_log_ << Utils::Format(Utils::CurrentTime()) << ' ' << log << '\n';
        }

    } staff_log_;

    std::ofstream system_log_;

    const std::filesystem::path output_system_log_path_ = directory_system_ / file_system_log_;

public:
    SystemLog() : finance_log_(), staff_log_() {
        std::filesystem::create_directories(directory_system_);
        std::filesystem::create_directories(directory_report_);
        system_log_.open(file_system_log_, std::ios::app);
    }
    ~SystemLog() {
        system_log_.close();
    }
    template <bool System, bool Finance, bool Staff>
    void Report(std::string log) {
        if constexpr (System) {
            system_log_ << Utils::Format(Utils::CurrentTime()) << ' ' << log << '\n';
        }
        if constexpr (Finance) {
            finance_log_.Report(log);
        }
        if constexpr (Staff) {
            staff_log_.Report(log);
        }
    }

    void _buy_(const Book::ISBN &isbn, std::size_t quantity, Money money) {
        finance_log_._buy_(Utils::CurrentTime(), isbn, quantity, money);
    }
    void _import_(const Book::ISBN &isbn, std::size_t quantity, Money money) {
        finance_log_._import_(Utils::CurrentTime(), isbn, quantity, money);
    }
    void _show_finance_(std::size_t count, std::ostream &ostr) {
        finance_log_._show_finance_(count, ostr);
    }
    void _show_finance_(std::ostream &ostr) {
        finance_log_._show_finance_(ostr);
    }
    void _report_finance_(std::ostream &ostr) {
        finance_log_._report_finance_(ostr);
    }
    void _report_employee_(std::ostream &ostr) {
        staff_log_._report_employee_(ostr);
    }
    void _log_(std::ostream &ostr);
};

}  // namespace Log