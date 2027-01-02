#pragma once
/**
 * 系统日志：包含全部信息
 * 员工日志：仅包含关键员工操作
 * 财务日志：仅包含关键财务信息
 */

#include <cstddef>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <set>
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

enum class EventType : std::size_t {
    // 空
    None,

    // 事件类型
    Buy,             // [buy] 购买书籍（销售）
    Import,          // [import] 进货
    Launch,          // 系统启动
    Close,           // 系统关闭
    Warn,            // 执行遇到已知阻碍
    Error,           // 执行遇到未知错误
    Su,              // [su] 登入
    Logout,          // [logout] 登出
    Register,        // [register] 注册用户
    UserAdd,         // [useradd] 添加账户
    Passwd,          // [passwd] 修改密码
    Delete,          // [delete] 删除账户
    Show,            // [show] 查询图书
    Select,          // [select] 选中图书
    Modify,          // [modify] 更改图书信息
    ShowFinance,     // [show finance] 请求财务信息
    ReportFinance,   // [report finance] 请求财务报表
    ReportEmployee,  // [report employee] 请求员工工作日志
    Log,             // [log] 请求系统日志

    // 异常类型
    Unexpected,                   // 相当于空异常类型，属于未能识别的错误
    UserNotFound,                 // 用户不存在
    CannotSuWithoutPassword,      // [su] 需要给出密码（因为权限不够）
    WrongPassword,                // 密码错误
    UserAlreadyExist,             // 用户已存在
    UserNotLoggedOut,             // [delete] 用户尚未登出
    UserStackIsEmpty,             // [logout] 登录栈已经为空
    NotAvailableForGuest,         // 游客无权限进行此操作
    CannotPasswdWithoutPassword,  // [passwd] 需要给出密码（因为不是店长权限）
    CannotAddGuestUser,           // [useradd] 新账户的权限不能是Guest
    PrivilegeNotEnough,           // 权限不足
    TooManyFilters,               // [show] 传入了多于一个筛选条件
    BookQuantityCannotBeZero,     // 0本书籍
    BookNotFound,                 // [buy] 图书不存在
    StockIsNotEnough,             // [buy] 存货不足
    NotSelectedAnyBook,           // 尚未选中图书
    IsbnAlreadyExist,             // [modify] ISBN已存在
    CostCannotBeZero,             // [import] 0分钱
    OnlyAvailableForManager,      // 只有店长拥有该权限
    TooManyTrades,                // [show finance] 查询的交易数量超过总数

    // 兜底
    END
};

class SystemLog {
    friend Kernel::Kernel;

private:
    // 财务日志
    class FinanceLog {
    private:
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

        void Report(const std::string &line) {
            finance_log_ << line << '\n';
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

        void _report_employee_(std::ostream &ostr, const std::multiset<User::UserID> &user_set);

        void Report(const std::string &line) {
            staff_log_ << line << '\n';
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
    void Report(EventType type, const std::string &userid, const std::string &username,
                User::Privilege privilege, const std::string &data, bool staff_change);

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
    void _report_employee_(std::ostream &ostr, const std::multiset<User::UserID> &user_set) {
        staff_log_._report_employee_(ostr, user_set);
    }
    void _log_(std::ostream &ostr);
};

}  // namespace Log