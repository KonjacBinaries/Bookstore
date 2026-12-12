#include "User.hpp"
namespace Kernel {
    class Kernel;
} // namespace Kernel

namespace User {

bool User::_su_(const UserID &userid, const Privilege &operator_privilege) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        return false;
    } // 没有该用户
    return static_cast<std::size_t>(operator_privilege) > static_cast<std::size_t>(temp.privilege_);
}
bool User::_su_(const UserID &userid, const Password &password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        return false;
    } // 没有该用户
    return temp.password_ == password;
}

bool User::_register_(const UserID &userid, const Password &password, const Username &username) {
    return user_.Insert(userid, UserInfo(userid, password, username, Privilege::Customer));
}

bool User::_passwd_(const UserID &userid, const Privilege &operator_privilege, const Password &new_password) {
    if (operator_privilege != Privilege::Manager) {
        return false;
    }
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        return false;
    }
    temp.password_ = new_password;
    return user_.Modify(userid, temp);
}
bool User::_passwd_(const UserID &userid, const Password &current_password, const Password &new_password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        return false;
    }
    if (temp.password_ != current_password) {
        return false;
    }
    temp.password_ = new_password;
    return user_.Modify(userid, temp);
}

bool User::_useradd_(const UserID &userid, const Password &password, const Privilege &privilege, const Username &username, const Privilege &operator_privilege) {
    if (static_cast<std::size_t>(privilege) >= static_cast<std::size_t>(operator_privilege)) {
        return false;
    }
    return user_.Insert(userid, UserInfo(userid, password, username, privilege));
}

bool User::_delete_(const UserID &userid, const Privilege &operator_privilege) {
    if (operator_privilege != Privilege::Manager) {
        return false;
    }
    return user_.Erase(userid);
}
} // namespace User