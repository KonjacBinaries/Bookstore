#pragma once
/**
 * Type.hpp
 * 负责存储所有数据类型
 * 涉及的类型:
 *  1. UserInfo: 单个用户信息，作为链表节点出现
 *  2. UserBlock: 用户块信息，作为块状链表节点出现
 */

#include <type_traits>

namespace DataUnit {
    class UserInfo {
    public:
        int berber;
        int verver;
    };
    static_assert(std::is_trivially_copyable_v<UserInfo>);

    class UserBlock {
    public:
        double trytry;
    };
    static_assert(std::is_trivially_copyable_v<UserBlock>);
} // namespace DataUnit