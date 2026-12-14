#include "Shell.hpp"

#include <iterator>
#include <stdexcept>
#include <sstream>

#define Invalid throw std::runtime_error("Invalid")
namespace Shell {

std::optional<std::pair<Token, TokenStream> > Shell::Lexer(const std::string &command) {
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

void Shell::_su_(const TokenStream &command) {

}
void Shell::_logout_(const TokenStream &command) {

}
void Shell::_register_(const TokenStream &command) {

}
void Shell::_passwd_(const TokenStream &command) {

}
void Shell::_useradd_(const TokenStream &command) {

}
void Shell::_delete_(const TokenStream &command) {

}

void Shell::_show_(const TokenStream &command) {

}
void Shell::_buy_(const TokenStream &command) {

}
void Shell::_select_(const TokenStream &command) {

}
void Shell::_modify_(const TokenStream &command) {

}
void Shell::_import_(const TokenStream &command) {

}

void Shell::_show_finance_(const TokenStream &command) {

}
void Shell::_log_(const TokenStream &command) {

}
void Shell::_report_finance_(const TokenStream &command) {

}
void Shell::_report_employee_(const TokenStream &command) {
    
}
} // namespace Shell