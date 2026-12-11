#pragma once

#include "File.hpp"
#include "User.hpp"
#include "Log.hpp"

#include <stdexcept>
#include <vector>

namespace Kernel {
class Kernel {
private:
    File::FileIO FileIO_Lock_; // 防止其他FileIO析构而意外触发最终析构

    Log::SystemLog system_log_;

    Book::Book book_;
    User::User user_;

    User::User::UserInfo current_user_;
    std::stack<std::pair<User::UserID, std::size_t> > user_stack_; // 登录栈，后一项表示选中了哪个槽位的书（0表示未选中）

    std::vector<std::pair<Book::ISBN, std::size_t> > book_stack_; // 被选中的书(1-based) | 每个槽位(1-based)的书被选中了几次
    std::map<Book::ISBN, std::size_t> find_book_stack_index_; // 通过书找到对应的槽位
public:
    Kernel() : FileIO_Lock_(),
               system_log_(),
               book_(),
               user_(),
               current_user_(),
               user_stack_(),
               book_stack_(),
               find_book_stack_index_() {
        book_stack_.push_back(std::make_pair(Book::ISBN(), 0));
    }
    ~Kernel() = default;
};

} // namespace Kernel