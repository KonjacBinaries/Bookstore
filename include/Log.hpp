#pragma once

#include "Structure.hpp"

namespace Kernel {

class Kernel;

} // namespace Kernel

// 系统总体日志
namespace Log {

class SystemLog {
    friend Kernel::Kernel;
private:

    // 财务日志
    class FinanceLog {
    private:
        struct Trade {

        };
        Structure::Array<Trade,
                        File::FileConfig::FileID::finance_block,
                        File::FileConfig::FileID::finance_index,
                        Structure::DefaultBlockCapacity,
                        Structure::DefaultCacheCapacity> finance_;
    public:
        
    }finance_log_;

    // 员工工作日志
    class StaffLog {

    }staff_log_;

public:

};

} // namespace Log