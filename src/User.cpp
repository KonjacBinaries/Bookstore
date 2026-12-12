#include "User.hpp"
namespace Kernel {
    class Kernel;
} // namespace Kernel

namespace User {

void ERR(const std::size_t &ERROR_CODE) {
    throw ERROR_CODE;
}

void User::_su_(const UserID &userid, const Privilege &operator_privilege) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        ERR(0);
    } // 没有该用户
    if (static_cast<std::size_t>(operator_privilege) <= static_cast<std::size_t>(temp.privilege_)) {
        ERR(1);
    }
}
void User::_su_(const UserID &userid, const Password &password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        ERR(0);
    } // 没有该用户
    if (temp.password_ != password) {
        ERR(1);
    }
}

void User::_register_(const UserID &userid, const Password &password, const Username &username) {
    if (!user_.Insert(userid, UserInfo(userid, password, username, Privilege::Customer))) {
        ERR(0);
    }
}

void User::_passwd_(const UserID &userid, const Privilege &operator_privilege, const Password &new_password) {
    if (operator_privilege != Privilege::Manager) {
        ERR(0);
    }
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        ERR(1);
    }
    temp.password_ = new_password;
    if (!user_.Modify(userid, temp)) {
        ERR(2);
    }
}
void User::_passwd_(const UserID &userid, const Password &current_password, const Password &new_password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        ERR(0);
    }
    if (temp.password_ != current_password) {
        ERR(1);
    }
    temp.password_ = new_password;
    if (!user_.Modify(userid, temp)) {
        ERR(2);
    }
}

void User::_useradd_(const UserID &userid, const Password &password, const Privilege &privilege, const Username &username, const Privilege &operator_privilege) {
    if (static_cast<std::size_t>(privilege) >= static_cast<std::size_t>(operator_privilege)) {
        ERR(0);
    }
    if (!user_.Insert(userid, UserInfo(userid, password, username, privilege))) {
        ERR(1);
    }
}

void User::_delete_(const UserID &userid, const Privilege &operator_privilege) {
    if (operator_privilege != Privilege::Manager) {
        ERR(0);
    }
    if (user_.Erase(userid)) {
        ERR(1);
    }
}
} // namespace User