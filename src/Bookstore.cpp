// Replace src/Bookstore.cpp with this file for local debugging.
#include "Shell.hpp"

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace bookstore_debug {

using Core = Kernel::Kernel;
using Args = std::vector<std::string>;
namespace fs = std::filesystem;

// Map the exact private members for this debug entry point only. Project headers
// keep the same definitions in every .cpp, including all access specifiers.
template<class Tag, auto Member>
struct DebugAccess {
    friend auto GetMember(Tag) { return Member; }
};

#define DEBUG_MEMBER(Tag, Owner, Member) \
    struct Tag { friend auto GetMember(Tag); }; \
    template struct DebugAccess<Tag, &Owner::Member>;

DEBUG_MEMBER(KernelBooks, Core, book_)
DEBUG_MEMBER(KernelUsers, Core, user_)
DEBUG_MEMBER(KernelLog, Core, system_log_)
DEBUG_MEMBER(CurrentUser, Core, current_user_)
DEBUG_MEMBER(LoginStack, Core, user_stack_)
DEBUG_MEMBER(LoggedInUsers, Core, user_set_)
DEBUG_MEMBER(BookSlots, Core, book_stack_)
DEBUG_MEMBER(ReverseSlots, Core, find_book_stack_index_)
DEBUG_MEMBER(BookRows, Book::Book, book_)
DEBUG_MEMBER(UserRows, User::User, user_)
DEBUG_MEMBER(SystemFile, Log::SystemLog, system_log_)
DEBUG_MEMBER(FinanceLog, Log::SystemLog, finance_log_)
DEBUG_MEMBER(StaffLog, Log::SystemLog, staff_log_)
DEBUG_MEMBER(FinanceFile, Log::SystemLog::FinanceLog, finance_log_)
DEBUG_MEMBER(StaffFile, Log::SystemLog::StaffLog, staff_log_)
#undef DEBUG_MEMBER

template<class Object, class Tag>
decltype(auto) View(Object &object, Tag tag) {
    return (object.*GetMember(tag));
}

[[noreturn]] void Invalid() {
    throw std::runtime_error("Invalid");
}

User::Privilege CurrentPrivilege(Core &core) {
    return View(core, LoginStack{}).empty() ? User::Privilege::Guest
                                         : View(core, CurrentUser{}).privilege_;
}

std::string Money(std::size_t cents) {
    return std::to_string(cents / 100) + '.' +
           static_cast<char>('0' + (cents / 10) % 10) +
           static_cast<char>('0' + cents % 10);
}

void Seed(Core &core) {
    auto &users = View(core, KernelUsers{});
    auto &books = View(core, KernelBooks{});
    auto &log = View(core, KernelLog{});

    users._useradd_(User::UserID("staff1"), User::Password("staff1pass"), User::Privilege::Staff,
                    User::Username("Alice"));
    users._useradd_(User::UserID("staff2"), User::Password("staff2pass"), User::Privilege::Staff,
                    User::Username("Bob"));
    users._register_(User::UserID("reader1"), User::Password("reader1pass"), User::Username("Charlie"));

    const auto add = [&](const char *id, const char *name, const char *author, const char *keyword,
                         std::size_t price, std::size_t stock, std::size_t cost) {
        const Book::ISBN isbn(id);
        books._select_(isbn);
        books._modify_(isbn, std::nullopt, Book::Bookname(name), Book::Author(author),
                       Book::Keyword(keyword), price);
        if (stock > 0) {
            books._import_(isbn, stock);
            log._import_(isbn, stock, cost);
        }
    };

    add("DBG-001", "C++ Primer", "Alice Author", "cpp|intro", 3990, 10, 20000);
    add("DBG-002", "Algorithms", "Bob Author", "algorithm|cpp", 5990, 6, 24000);
    add("DBG-003", "Database Basics", "Alice Author", "database|index", 2500, 0, 0);
    const Book::ISBN sample_isbn("DBG-001");
    const auto revenue = books._buy_(sample_isbn, 1);
    log._buy_(sample_isbn, 1, revenue);
    log.Report<true, false, false>("[Debug] Demo data loaded.");
}

void Dump(Core &core) {
    auto &books = View(core, KernelBooks{});
    auto &users = View(core, KernelUsers{});
    std::cout << "\n=== BOOKS ===\nISBN\tNAME\tAUTHOR\tKEYWORDS\tPRICE\tSTOCK\n";
    View(books, BookRows{}).Process([](const auto &key, const auto &book, void *) {
        std::cout << key << '\t' << std::quoted(std::string(book.bookname_)) << '\t'
                  << std::quoted(std::string(book.author_)) << '\t'
                  << std::quoted(std::string(book.keyword_)) << '\t'
                  << Money(book.price_) << '\t' << book.stock_;
        if (key != book.isbn_) {
            std::cout << "\t[record ISBN=" << book.isbn_ << ']';
        }
        std::cout << '\n';
    });

    std::cout << "\n=== USERS (DEBUG DATA) ===\nUSER ID\tNAME\tPRIVILEGE\tPASSWORD\n";
    View(users, UserRows{}).Process([](const auto &key, const auto &user, void *) {
        std::cout << key << '\t' << std::quoted(std::string(user.username_)) << '\t'
                  << static_cast<std::size_t>(user.privilege_) << '\t' << user.password_;
        if (key != user.user_id_) {
            std::cout << "\t[record user ID=" << user.user_id_ << ']';
        }
        std::cout << '\n';
    });

    auto remaining = View(core, LoginStack{});
    const auto &slots = View(core, BookSlots{});
    std::vector<std::pair<User::UserID, std::size_t>> frames;
    std::multiset<User::UserID> users_in_stack;
    std::vector<std::size_t> actual_counts(slots.size(), 0);
    while (!remaining.empty()) {
        users_in_stack.insert(remaining.top().first);
        frames.push_back(remaining.top());
        remaining.pop();
    }

    const auto &current = View(core, CurrentUser{});
    std::cout << "\n=== LOGIN STACK (bottom -> top) ===\n";
    std::cout << "active=" << (frames.empty() ? "<guest>" : std::string(frames.front().first))
              << ", cached user=" << std::quoted(std::string(current.user_id_))
              << ", cached privilege=" << static_cast<std::size_t>(current.privilege_) << '\n';
    for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
        const auto &[user, slot] = *it;
        std::cout << user << " slot=" << slot << " ISBN=";
        if (slot == 0) {
            std::cout << "<none>";
        } else if (slot < slots.size()) {
            ++actual_counts[slot];
            std::cout << slots[slot].first;
        } else {
            std::cout << "<out of range>";
        }
        if (it + 1 == frames.rend()) {
            std::cout << " [top]";
        }
        std::cout << '\n';
    }

    const auto &logged_in = View(core, LoggedInUsers{});
    std::cout << "\n=== USER SET (user_set_) ===\n";
    std::cout << "entries (" << logged_in.size() << "):";
    if (logged_in.empty()) {
        std::cout << " <empty>";
    }
    for (const auto &id : logged_in) {
        std::cout << ' ' << id;
    }
    std::cout << '\n';

    if (logged_in != users_in_stack) {
        std::cout << "[mismatch] login stack contains (" << users_in_stack.size() << "):";
        if (users_in_stack.empty()) {
            std::cout << " <empty>";
        }
        for (const auto &id : users_in_stack) {
            std::cout << ' ' << id;
        }
        std::cout << '\n';
    }

    std::cout << "\n=== BOOK SELECTION SLOTS ===\n";
    if (slots.size() <= 1) {
        std::cout << "<none>\n";
    }
    for (std::size_t i = 1; i < slots.size(); ++i) {
        std::cout << '#' << i << ' ' << slots[i].first << ' ' << "stored=" << slots[i].second
                  << " frames=" << actual_counts[i];
        if (slots[i].second != actual_counts[i]) {
            std::cout << " [count mismatch]";
        }
        std::cout << '\n';
    }

    std::cout << "ISBN -> slot:";
    for (const auto &[isbn, slot] : View(core, ReverseSlots{})) {
        std::cout << ' ' << isbn << "->" << slot;
        if (slot == 0 || slot >= slots.size() || slots[slot].first != isbn) {
            std::cout << "[invalid]";
        }
    }
    std::cout << "\n\n";
}

void FlushLogs(Core &core) {
    auto &log = View(core, KernelLog{});
    View(log, SystemFile{}).flush();
    View(View(log, StaffLog{}), StaffFile{}).flush();
    View(View(log, FinanceLog{}), FinanceFile{}).flush();
}

void PrintLogs(Core &core) {
    FlushLogs(core);
    for (const char *name : {"system.log", "staff.log", "finance.log"}) {
        std::cout << "\n=== " << name << " ===\n";
        std::ifstream input(name);
        for (std::string line; std::getline(input, line);) {
            std::cout << line << '\n';
        }
    }
}

void DebugLogin(Core &core, const User::UserID &id) {
    auto &user = View(core, KernelUsers{});
    auto &current = View(core, CurrentUser{});
    auto account = current;
    if (!View(user, UserRows{}).Find(id, account)) {
        Invalid();
    }

    auto &logged_in = View(core, LoggedInUsers{});
    const auto entry = logged_in.insert(id);
    try {
        View(core, LoginStack{}).emplace(id, 0);
    } catch (...) {
        logged_in.erase(entry);
        throw;
    }
    current = account;
    std::cout << "[debug] pushed session without calling su\n";
}

Args Split(std::string_view line) {
    Args args;
    for (std::size_t pos = 0; (pos = line.find_first_not_of(" \r", pos)) != std::string_view::npos;) {
        const auto tail = line.substr(pos);
        std::size_t end = line.find_first_of(" \r", pos);
        for (std::string_view prefix : {"-name=\"", "-author=\"", "-keyword=\""}) {
            if (tail.starts_with(prefix)) {
                const auto quote = line.find('"', pos + prefix.size());
                if (quote == std::string_view::npos) {
                    Invalid();
                }
                end = quote + 1;
                if (end < line.size() && line[end] != ' ' && line[end] != '\r') {
                    Invalid();
                }
                break;
            }
        }
        if (end == std::string_view::npos) {
            end = line.size();
        }
        args.emplace_back(line.substr(pos, end - pos));
        pos = end;
    }
    return args;
}

void CheckCount(const Args &args, std::size_t low, std::size_t high) {
    if (args.size() < low || args.size() > high) {
        Invalid();
    }
}

template<class T>
T Text(const std::string &value, std::size_t max_length) {
    if (value.empty() || value.size() > max_length) {
        Invalid();
    }
    return T(value);
}

std::size_t Number(std::string_view token, std::size_t minimum = 0) {
    std::size_t value = 0;
    const auto result = std::from_chars(token.data(), token.data() + token.size(), value);
    if (result.ec != std::errc() || result.ptr != token.data() + token.size() ||
        token.size() > 10 || value < minimum || value > 2147483647ULL) {
        Invalid();
    }
    return value;
}

// Money is converted to integer cents. Round a third fractional digit half-up.
std::size_t ParseMoney(std::string_view token) {
    if (token.empty() || token.size() > 13) {
        Invalid();
    }
    bool dot = false;
    bool digit_seen = false;
    int digits_after_dot = 0;
    std::size_t whole = 0;
    std::size_t fraction = 0;

    for (char c : token) {
        if (c == '.' && !dot) {
            dot = true;
            continue;
        }
        if (c < '0' || c > '9') {
            Invalid();
        }
        digit_seen = true;
        const auto digit = static_cast<std::size_t>(c - '0');
        if (!dot) {
            whole = whole * 10 + digit;
        } else {
            ++digits_after_dot;
            if (digits_after_dot == 1) {
                fraction += digit * 10;
            } else if (digits_after_dot == 2) {
                fraction += digit;
            } else if (digits_after_dot == 3 && digit >= 5) {
                ++fraction;
            }
        }
    }
    if (!digit_seen) {
        Invalid();
    }
    return whole * 100 + fraction;
}

struct BookArgs {
    std::optional<Book::ISBN> isbn;
    std::optional<Book::Bookname> name;
    std::optional<Book::Author> author;
    std::optional<Book::Keyword> keyword;
    std::optional<std::size_t> price;
};

BookArgs ReadBookArgs(const Args &args, bool modifying) {
    CheckCount(args, modifying ? 2 : 1, modifying ? 6 : 2);
    BookArgs fields;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const auto &token = args[i];
        const auto equals = token.find('=');
        if (equals == std::string::npos) {
            Invalid();
        }
        const auto name = token.substr(0, equals);
        auto value = token.substr(equals + 1);
        if (name == "-name" || name == "-author" || name == "-keyword") {
            if (value.size() < 2 || value.front() != '"' || value.back() != '"') {
                Invalid();
            }
            value = value.substr(1, value.size() - 2);
        }
        if (name == "-ISBN" && !fields.isbn) {
            fields.isbn = Text<Book::ISBN>(value, Book::ISBN_MaxLength);
        } else if (name == "-name" && !fields.name) {
            fields.name = Text<Book::Bookname>(value, Book::Bookname_MaxLength);
        } else if (name == "-author" && !fields.author) {
            fields.author = Text<Book::Author>(value, Book::Author_MaxLength);
        } else if (name == "-keyword" && !fields.keyword) {
            if (!modifying && value.find('|') != std::string::npos) {
                Invalid();
            }
            fields.keyword = Text<Book::Keyword>(value, Book::Keyword_MaxLength);
            std::set<Book::Keyword> seen;
            for (const auto &keyword : Book::Utils::KeywordLexer(*fields.keyword)) {
                if (keyword.Size() == 0 || !seen.insert(keyword).second) {
                    Invalid();
                }
            }
        } else if (name == "-price" && modifying && !fields.price) {
            fields.price = ParseMoney(value);
        } else {
            Invalid();
        }
    }
    return fields;
}

Book::ISBN SelectedBook(Core &core) {
    const auto &sessions = View(core, LoginStack{});
    const auto &slots = View(core, BookSlots{});
    if (sessions.empty() || sessions.top().second == 0 || sessions.top().second >= slots.size()) {
        Invalid();
    }
    return slots[sessions.top().second].first;
}

bool UserCommand(Core &core, const Args &args, bool module) {
    const auto &cmd = args.front();
    auto &user = View(core, KernelUsers{});
    const auto uid = [](const std::string &s) { return Text<User::UserID>(s, User::UserID_MaxLength); };
    const auto pass = [](const std::string &s) { return Text<User::Password>(s, User::Password_MaxLength); };
    const auto name = [](const std::string &s) { return Text<User::Username>(s, User::Username_MaxLength); };

    if (cmd == "su") {
        CheckCount(args, 2, 3);
        const auto id = uid(args[1]);
        if (args.size() == 2) {
            if (module) user._su_(id, CurrentPrivilege(core));
            else core._su_(id);
        } else {
            if (module) user._su_(id, pass(args[2]));
            else core._su_(id, pass(args[2]));
        }
        if (module) std::cout << "[module] authentication accepted\n";
    } else if (cmd == "logout") {
        CheckCount(args, 1, 1);
        core._logout_();
    } else if (cmd == "register") {
        CheckCount(args, 4, 4);
        if (module) user._register_(uid(args[1]), pass(args[2]), name(args[3]));
        else core._register_(uid(args[1]), pass(args[2]), name(args[3]));
    } else if (cmd == "passwd") {
        CheckCount(args, 3, 4);
        const auto id = uid(args[1]);
        if (args.size() == 3) {
            if (module) user._passwd_(id, CurrentPrivilege(core), pass(args[2]));
            else core._passwd_(id, pass(args[2]));
        } else {
            if (module) user._passwd_(id, pass(args[2]), pass(args[3]));
            else core._passwd_(id, pass(args[2]), pass(args[3]));
        }
    } else if (cmd == "useradd") {
        CheckCount(args, 5, 5);
        if (args[3].size() != 1) Invalid();
        const auto privilege = Number(args[3]);
        if (module) {
            if ((privilege != 1 && privilege != 3 && privilege != 7) ||
                privilege >= static_cast<std::size_t>(CurrentPrivilege(core))) {
                Invalid();
            }
            user._useradd_(uid(args[1]), pass(args[2]), static_cast<User::Privilege>(privilege),
                           name(args[4]));
        } else {
            core._useradd_(uid(args[1]), pass(args[2]), privilege, name(args[4]));
        }
    } else if (cmd == "delete") {
        CheckCount(args, 2, 2);
        if (module) user._delete_(uid(args[1]), CurrentPrivilege(core));
        else core._delete_(uid(args[1]));
    } else {
        return false;
    }
    return true;
}

bool BookCommand(Core &core, const Args &args, bool module) {
    const auto &cmd = args.front();
    auto &books = View(core, KernelBooks{});
    auto &log = View(core, KernelLog{});

    if (cmd == "select") {
        CheckCount(args, 2, 2);
        const auto isbn = Text<Book::ISBN>(args[1], Book::ISBN_MaxLength);
        if (module) books._select_(isbn);
        else core._select_(isbn);
    } else if (cmd == "show") {
        const auto fields = ReadBookArgs(args, false);
        if (!module) {
            core._show_(fields.isbn, fields.name, fields.author, fields.keyword);
        } else if (fields.isbn) {
            books._show_(*fields.isbn, std::cout);
        } else if (fields.name) {
            books._show_(Book::Trait_Bookname, *fields.name, std::cout);
        } else if (fields.author) {
            books._show_(Book::Trait_Author, *fields.author, std::cout);
        } else if (fields.keyword) {
            books._show_(Book::Trait_Keyword, *fields.keyword, std::cout);
        } else {
            books._show_(std::cout);
        }
    } else if (cmd == "modify") {
        const auto fields = ReadBookArgs(args, true);
        if (module) {
            books._modify_(SelectedBook(core), fields.isbn, fields.name, fields.author,
                           fields.keyword, fields.price);
            if (fields.isbn) {
                std::cout << "[module] ISBN changed; Kernel selection slots were not updated\n";
            }
        } else {
            core._modify_(fields.isbn, fields.name, fields.author, fields.keyword, fields.price);
        }
    } else if (cmd == "import") {
        CheckCount(args, 3, 3);
        const auto quantity = Number(args[1], 1);
        const auto cost = ParseMoney(args[2]);
        if (args[2].find_first_of("123456789") == std::string::npos) Invalid();
        if (module) {
            const auto isbn = SelectedBook(core);
            books._import_(isbn, quantity);
            log._import_(isbn, quantity, cost);
        } else {
            core._import_(quantity, cost);
        }
    } else if (cmd == "buy") {
        CheckCount(args, 3, 3);
        const auto isbn = Text<Book::ISBN>(args[1], Book::ISBN_MaxLength);
        const auto quantity = Number(args[2], 1);
        if (module) {
            // Purchase failures throw. Zero cents is a successful purchase.
            const auto amount = books._buy_(isbn, quantity);
            log._buy_(isbn, quantity, amount);
            std::cout << Money(amount) << '\n';
        } else {
            core._buy_(isbn, quantity);
        }
    } else {
        return false;
    }
    return true;
}

bool LogCommand(Core &core, const Args &args, bool module) {
    auto &log = View(core, KernelLog{});
    if (args[0] == "show" && args.size() >= 2 && args[1] == "finance") {
        CheckCount(args, 2, 3);
        if (args.size() == 2) {
            if (module) log._show_finance_(std::cout);
            else core._show_finance_();
        } else {
            const auto count = Number(args[2]);
            if (module) {
                log._show_finance_(count, std::cout);
            } else {
                core._show_finance_(count);
            }
        }
    } else if (args[0] == "log") {
        CheckCount(args, 1, 1);
        if (module) log._log_(std::cout);
        else core._log_();
    } else if (args[0] == "report") {
        CheckCount(args, 2, 2);
        if (args[1] == "finance") {
            if (module) log._report_finance_(std::cout);
            else core._report_finance_();
        } else if (args[1] == "employee") {
            if (module) log._report_employee_(std::cout);
            else core._report_employee_();
        } else {
            Invalid();
        }
    } else {
        return false;
    }
    return true;
}

// false tells main to end after printing the last state snapshot.
bool Execute(Core &core, Args args) {
    if (args[0] == "exit" || args[0] == "quit") {
        CheckCount(args, 1, 1);
        return false;
    }
    if (args[0] == ":logs") {
        CheckCount(args, 1, 1);
        PrintLogs(core);
        return true;
    }
    if (args[0] == ":as") {
        CheckCount(args, 2, 2);
        DebugLogin(core, Text<User::UserID>(args[1], User::UserID_MaxLength));
        return true;
    }
    const bool module = args[0] == ":module";
    if (module) {
        CheckCount(args, 2, 7);
        args.erase(args.begin());
    }
    std::cout << (module ? "[module] " : "[kernel] ") << args[0] << '\n';
    if (LogCommand(core, args, module) || UserCommand(core, args, module) ||
        BookCommand(core, args, module)) {
        return true;
    }
    Invalid();
}

} // namespace bookstore_debug

int main() {
    using namespace bookstore_debug;
    try {
        const auto directory = fs::current_path();
        const bool seed = !fs::exists("config.ini");
        std::cout << "[debug] data directory: " << directory << '\n';

        Shell::Shell shell(std::cin, std::cout);
        Core kernel;
        shell.Connect(kernel);
        kernel.Connect(shell);
        if (seed) {
            Seed(kernel);
        }
        FlushLogs(kernel);
        Dump(kernel);

        for (std::string line; std::getline(std::cin, line);) {
            bool keep_running = true;
            try {
                auto args = Split(line);
                if (args.empty()) continue;
                keep_running = Execute(kernel, std::move(args));
            } catch (const std::exception &error) {
                std::cout << error.what() << '\n';
            } catch (std::size_t error) {
                std::cout << "[module] error code " << error << '\n';
            } catch (...) {
                std::cout << "[debug] unknown exception\n";
            }
            FlushLogs(kernel);
            Dump(kernel);
            std::cout << std::string(120, '=') << "\n\n" << std::flush;
            if (!keep_running) break;
        }
    } catch (const std::exception &error) {
        std::cerr << "[debug] Cannot start: " << error.what() << '\n';
        return 1;
    } catch (std::size_t error) {
        std::cerr << "[debug] Cannot seed data, error code " << error << '\n';
        return 1;
    }
}
