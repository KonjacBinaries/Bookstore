#include "User.hpp"

#define THROW_ERROR(x) throw std::size_t(x)
namespace Kernel {
class Kernel;
}  // namespace Kernel

namespace User {

void User::_su_(const UserID &userid, const Privilege &operator_privilege) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        THROW_ERROR(0);
    }  // 没有该用户
    if (static_cast<std::size_t>(operator_privilege) <= static_cast<std::size_t>(temp.privilege_)) {
        THROW_ERROR(1);
    }
}
void User::_su_(const UserID &userid, const Password &password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        THROW_ERROR(0);
    }  // 没有该用户
    if (temp.password_ != password) {
        THROW_ERROR(1);
    }
}

void User::_register_(const UserID &userid, const Password &password, const Username &username) {
    if (!user_.Insert(userid, UserInfo(userid, password, username, Privilege::Customer))) {
        THROW_ERROR(0);
    }
}

void User::_passwd_(const UserID &userid, const Privilege &operator_privilege,
                    const Password &new_password) {
    if (operator_privilege != Privilege::Manager) {
        THROW_ERROR(0);
    }
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        THROW_ERROR(1);
    }
    temp.password_ = new_password;
    if (!user_.Modify(userid, temp)) {
        THROW_ERROR(2);
    }
}
void User::_passwd_(const UserID &userid, const Password &current_password,
                    const Password &new_password) {
    UserInfo temp;
    if (!user_.Find(userid, temp)) {
        THROW_ERROR(0);
    }
    if (temp.password_ != current_password) {
        THROW_ERROR(1);
    }
    temp.password_ = new_password;
    if (!user_.Modify(userid, temp)) {
        THROW_ERROR(2);
    }
}

void User::_useradd_(const UserID &userid, const Password &password, const Privilege &privilege,
                     const Username &username) {
    if (!user_.Insert(userid, UserInfo(userid, password, username, privilege))) {
        THROW_ERROR(0);
    }
}

void User::_delete_(const UserID &userid, const Privilege &operator_privilege) {
    if (operator_privilege != Privilege::Manager) {
        THROW_ERROR(0);
    }
    if (!user_.Erase(userid)) {
        THROW_ERROR(1);
    }
}
}  // namespace User