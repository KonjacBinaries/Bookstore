#pragma once

#include "Kernel.hpp"

#include <string>
#include <vector>
#include <utility>
#include <optional>

namespace Kernel { class Kernel; }

namespace Shell {

using Token = std::string;
using TokenStream = std::vector<Token>;

class Shell {
private:
    friend class Kernel::Kernel;
    Kernel::Kernel *kernel_;
    std::istream &istr_;
    std::ostream &ostr_;
    bool run_;

    std::optional<std::pair<Token, TokenStream> > Lexer(const std::string &command);
    void Execute(std::pair<Token, TokenStream> command);

    void _su_(const TokenStream &command);
    void _logout_(const TokenStream &command);
    void _register_(const TokenStream &command);
    void _passwd_(const TokenStream &command);
    void _useradd_(const TokenStream &command);
    void _delete_(const TokenStream &command);

    void _show_(const TokenStream &command);
    void _buy_(const TokenStream &command);
    void _select_(const TokenStream &command);
    void _modify_(const TokenStream &command);
    void _import_(const TokenStream &command);

    void _show_finance_(const TokenStream &command);
    void _log_(const TokenStream &command);
    void _report_finance_(const TokenStream &command);
    void _report_employee_(const TokenStream &command);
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

    void Run() {
        run_ = true;
        std::string str;
        while (run_ && (std::getline(istr_, str))) {
            auto tks = Lexer(str);
            if (tks.has_value()) {
                try {
                    Execute(tks.value());
                } catch (...) {
                    ostr_ << "Invalid\n";
                }
            }
        }
    }
};

} // namespace Shell