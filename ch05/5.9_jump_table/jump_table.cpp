// 第 5 章 5.9 对跳转表使用映射 lambda
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all jump_table.cpp -o jump_table.exe
//       g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow jump_table.cpp -o jump_table.exe -lstdc++exp
//
// 文件结构：[1] 到 [4] 从上到下排列。每个编号对应一个正文小节，依次是说明、本节用到的类和函数、sectionN()。
// main 依次调用 section1() 到 section4()。
//
// ============================================================
// 问题：用 if/else 链处理台灯按键，最直接的写法是：
//     if (key == 'A')      调到 25%；
//     else if (key == 'B') 调到 75%；
//     else if (key == 'X') 退出。
// 想再加一个预设键 P，又得改同一串判断。其实每添一个键，新增的信息只有两样：键名和它要执行的动作。
// 把这两样放进表里，菜单就能共用同一段流程：读一个键，查到对应项，执行其中的动作。
//
//   [1] 按下 B，找到并执行调亮动作
//   [2] 输入小写 b，转成 B 再查表
//   [3] 按下 P，恢复建表时保存的亮度
//   [4] 同样处理 AB?，为什么查找次数不同
// ============================================================
#include <cctype>
#include <cstddef>
#include <functional>
#include <istream>
#include <map>
#include <print>
#include <sstream>
#include <string>
#include <string_view>

// ============================================================
// [1] 按下 B，找到并执行调亮动作
//   台灯的命令表把按键和动作存成一对：first 是按键，second 是可调用的动作。
//          键      动作收到 lamp 后做什么
//          A       把亮度改为 25
//          B       把亮度改为 75
//          X       把 running 改为 false
//
//   拿 B 走一遍：find('B') 找到这一项，it->second 取出函数指针，it->second(lamp) 才把亮度改为 75%。
//   5.8 让每个函数都处理同一个输入；这里由按键选出一个动作。
// ============================================================
struct Lamp
{
    int level = 0;
    bool running = true;
};

using Action = void (*)(Lamp&); // 指向这样的函数：接收一台灯的引用，直接改灯，返回 void。
using Menu = std::map<char, Action>;

Menu make_menu()
{
    // 三个 [] lambda 各有自己的类型，都能转成相同签名的函数指针。建表只保存动作。
    return {
        {'A', [](Lamp& lamp) { lamp.level = 25; }},
        {'B', [](Lamp& lamp) { lamp.level = 75; }},
        {'X', [](Lamp& lamp) { lamp.running = false; }}
    };
}

bool dispatch(const Menu& menu, char key, Lamp& lamp)
{
    const auto it = menu.find(key);
    if (it == menu.end())
    {
        return false;
    }
    it->second(lamp);
    return true;
}

void section1()
{
    const auto menu = make_menu();
    Lamp lamp;
    for (char key : std::string_view{"B?"})
    {
        const bool found = dispatch(menu, key, lamp);
        std::println("键 {}：命中 {}，亮度 {}%，菜单 {} 项", key, found, lamp.level, menu.size());
    }
    // 未知键也可能来自用户。可写 map 的 menu['?'] 会给缺失键新增一项，此处的默认动作是空指针。
    // 对只读菜单用 find：上面输入 ? 后，亮度仍是 75%，表中仍有三项。
}

// ============================================================
// [2] 输入小写 b，转成 B 再查表
//   拿输入行 "b" 走一遍：getline 读出一个字符 → 转成 'B' → dispatch 查表 → B 对应的动作把亮度调到 75%。
//   空行和 "bb" 都继续等下一行；单字符 '?' 可以查表，但查不到动作。
//   输入 "x" 时先执行 X 的退出动作，再结束循环。输入流读完时，getline 失败也会结束循环。
// ============================================================
void run_menu(std::istream& input)
{
    const auto menu = make_menu();
    Lamp lamp;
    std::string line;
    while (lamp.running && std::getline(input, line))
    {
        if (line.size() != 1)
        {
            std::println("输入长度 {}：请输入一个按键", line.size());
            continue;
        }
        // （把输入字节先转成 unsigned char，使它落在 toupper 接受的字符值范围内。）
        const char key = static_cast<char>(std::toupper(static_cast<unsigned char>(line.front())));
        if (!dispatch(menu, key, lamp))
        {
            std::println("未知键 {}", key);
            continue;
        }
        std::println("执行 {}：亮度 {}%，继续运行 {}", key, lamp.level, lamp.running);
    }
}

void section2()
{
    // 用两段固定输入演示退出条件。第一段 x 后面的 a 留在流里；第二段只有一行，读完即结束。
    std::istringstream keys{"b\n\nbb\n?\nx\na\n"};
    run_menu(keys);
    std::string remaining;
    std::getline(keys, remaining);
    std::println("退出后尚未处理的输入：{}", remaining);
    std::istringstream one_key{"a\n"};
    run_menu(one_key);
    std::println("第二段输入已读完");
}

// ============================================================
// [3] 按下 P，恢复建表时保存的亮度
//   如果用户想把 42% 设为预设亮度，可以先调用 make_presets(42)，以后按 P 就恢复这个值。
//   建表时，[level] 把 42 存进 lambda 对象，菜单项里的 std::function 保存这个对象。
//   按 P 时，presets.at('P')(lamp) 才从动作里读出 42，写进这次传入的 lamp.level。
// ============================================================
using Presets = std::map<char, std::function<void(Lamp&)>>;

Presets make_presets(int level)
{
    return {{'P', [level](Lamp& lamp) { lamp.level = level; }}};
}

void section3()
{
    const auto presets = make_presets(42);
    Lamp lamp;
    presets.at('P')(lamp); // P 是 make_presets 固定登记的键；来自用户的键仍用 find。
    std::println("P 的亮度 {}%。", lamp.level);
}

// ============================================================
// [4] 同样处理 AB?，为什么查找次数不同
//   对同一张表依次查 A、B、?。以命中的 B 为例，contains('B') 找到节点后只返回 true，
//   调用者拿不到那个位置；接着 at('B') 要从树根重新查一次。用 find('B') 就能拿着迭代器直接取动作。
//   因此 A、B 各省一次查找；? 没命中，两种写法都只查一次。
//
//   下面数的是键与键的比较次数，一次查找可能比较多个键。对这三个输入，本机 clang++ / libc++ 实测：
//   contains 再 at 共比较 12 次，一次 find 共 7 次；g++ / libstdc++ 分别为 15 次、9 次。
//   读输出时先确认两行都执行了 2 次动作，再对照比较次数。
// ============================================================
struct CountLess
{
    std::size_t& calls;
    bool operator()(char left, char right) const
    {
        ++calls;
        return left < right;
    }
};

void section4()
{
    const auto source = make_menu();
    std::size_t comparisons = 0;
    const std::map<char, Action, CountLess> menu(source.begin(), source.end(), CountLess{comparisons});
    auto measure = [&](std::string_view name, auto lookup)
    {
        comparisons = 0; // 建表和上一轮测量的比较次数都从这里清掉。
        Lamp lamp;
        int actions = 0;
        for (char key : std::string_view{"AB?"})
        {
            if (const Action action = lookup(key))
            {
                action(lamp);
                ++actions;
            }
        }
        std::println("{}：比较 {} 次，执行 {} 次，最后亮度 {}%", name, comparisons, actions, lamp.level);
    };
    measure("contains 再 at",
            [&](char key) -> Action
            {
                if (menu.contains(key))
                {
                    return menu.at(key);
                }
                return nullptr;
            });
    measure("一次 find",
            [&](char key) -> Action
            {
                const auto it = menu.find(key);
                if (it == menu.end())
                {
                    return nullptr;
                }
                return it->second;
            });
    // 读输出时先对照动作次数和最终亮度，再看比较次数。比较次数应以本机这张表的实测值为准。
}

int main()
{
    section1();
    section2();
    section3();
    section4();
}
