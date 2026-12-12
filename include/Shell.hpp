#pragma once

#include "Kernel.hpp"

namespace Kernel { class Kernel; }

namespace Shell {

class Shell {
private:
    friend class Kernel::Kernel;
    Kernel::Kernel *kernel_;
    std::istream &istr_;
    std::ostream &ostr_;

public:
    Shell(std::istream &istr, std::ostream &ostr) :
        kernel_(nullptr),
        istr_(istr),
        ostr_(ostr) {

    }
    ~Shell() = default;

    // 调用者需要保证Shell已经与Kernel链接
    void Connect(Kernel::Kernel &kernel) {
        kernel_ = &kernel;
    }
    
};

} // namespace Shell