#pragma once

#include <pthread.h>
#include "Structure.hpp"
#include "Book.hpp"
#include "Log.hpp"

namespace Kernel {
    class Kernel;
} // namespace Kernel


namespace User {

constexpr std::size_t UserID_MaxLength = 30;
using UserID = Structure::String<UserID_MaxLength>;

constexpr std::size_t Password_MaxLength = 30;
using Password = Structure::String<Password_MaxLength>;

constexpr std::size_t Username_MaxLength = 30;
using Username = Structure::String<Username_MaxLength>;

enum class Privilege : std::size_t {
    Guest = 0,
    Customer = 1,
    Staff = 3,
    Manager = 7
};

// 全局只允许存在一个User对象，用于管理用户信息
class User {
    friend Kernel::Kernel;
    
private:

#ifdef DEBUG
public:
#endif

    // 用户信息
    struct UserInfo {
        UserID user_id_{};
        Password password_{};
        Username username_{};
        Privilege privilege_ = Privilege::Guest;

        UserInfo() = default;
        UserInfo(const UserID &user_id, const Password &password, const Username &username, Privilege privilege) : 
            user_id_(user_id), password_(password), username_(username), privilege_(privilege) {}
        
        UserInfo(const UserInfo &other) = default;
        UserInfo &operator=(const UserInfo &other) = default;
    };

    [[no_unique_address]] File::FileIO FileIO_;
    Structure::Map<UserID, UserInfo,
                 File::FileConfig::FileID::user_block,
                 File::FileConfig::FileID::user_index,
                 Structure::DefaultBlockCapacity,
                 Structure::DefaultCacheCapacity> user_;

public:
    User() : user_() {
        if (FileIO_.isFirstRun()) {
            user_.Insert(UserID("root"), UserInfo(
                UserID("root"), Password("sjtu"), Username(""), Privilege::Manager
            ));
        }
    }
    ~User() = default;

    // 登录帐户
    bool _su_(const UserID &userid, const Privilege &operator_privilege);
    bool _su_(const UserID &userid, const Password &password);

    // 注销帐户
    // 这部分由Kernel负责

    // 注册帐户
    bool _register_(const UserID &userid, const Password &password, const Username &username);

    // 修改密码
    bool _passwd_(const UserID &userid, const Privilege &operator_privilege, const Password &new_password);
    bool _passwd_(const UserID &userid, const Password &current_password, const Password &new_password);

    // 创建账户
    bool _useradd_(const UserID &userid, const Password &password, const Privilege &privilege, const Username &username, const Privilege &operator_privilege);

    // 删除帐户
    bool _delete_(const UserID &userid, const Privilege &operator_privilege);
};

}