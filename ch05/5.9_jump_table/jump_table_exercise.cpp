// 5.9 对跳转表使用映射 lambda —— 练习
// 作答位置：练习 1 填三个整数；练习 2 写两个函数体；练习 3 找两处 bug，每处只改一行；末尾在三个“你的答案”后作答。
// test_ 开头的函数是写好的检查，直接运行。所有键都是已规范成大写的命令字符，本练习从查表这一步开始。
// clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all jump_table_exercise.cpp -o exercise.exe
// g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow jump_table_exercise.cpp -o exercise.exe -lstdc++exp
#include <functional>
#include <map>
#include <print>
#include <string_view>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ==== 练习 1　填三个整数，预测下面这张表会发生什么 ====
// 下面的 test_predictions() 里有一张命令表 table，还有一个整数 value。三题按代码顺序共用这张表。
// table 最初只有两项：按 A 把 value 加 2；按 B 把 value 乘 3。value 从 1 开始，两次查询都不会执行动作。
// P1 填 ans_p1：对缺失的 '?' 调一次 find，然后查看表，表里有几项？
int ans_p1 = 2;
// P2 填 ans_p2：接着只读取 table['?']，不调用取出的指针。现在表里有几项？
int ans_p2 = 3;
// P3 填 ans_p3：从 value = 1 开始，按 A、B 顺序各执行一次；两次都传同一个 value。最后 value 是几？
int ans_p3 = 9;

void test_predictions()
{
    using Action = void (*)(int&);
    std::map<char, Action> table{{'A', [](int& value) { value += 2; }}, {'B', [](int& value) { value *= 3; }}};
    (void)table.find('?');
    check(ans_p1 == static_cast<int>(table.size()), "P1 find 缺失键后的项数");
    (void)table['?']; // 新增的空指针只用来观察项数。
    check(ans_p2 == static_cast<int>(table.size()), "P2 下标访问缺失键后的项数");
    int value = 1;
    table.at('A')(value);
    table.at('B')(value);
    check(ans_p3 == value, "P3 连续执行 A、B 后的值");
}

// ==== 练习 2　自己写：登记两个亮度预设，然后按键执行 ====
// Menu 是一张命令表。每一项由一个 char 键和一个动作组成。动作可以像普通函数一样调用：
//     int light = 0; menu.at('L')(light);   // 在已登记 L 的表里找到动作，把 light 交给它修改。
// std::function<void(int&)> 还能保存有捕获的 lambda，所以每张表都可以拥有自己的预设。
using Menu = std::map<char, std::function<void(int&)>>;

// ① 实现 make_menu(low, high)，返回只含 'L'、'H' 两项的 Menu。
//    调用例：auto menu = make_menu(15, 80); int light = 0;
//    menu.at('L')(light) 后 light 为 15；再调用 menu.at('H')(light)，light 变为 80。
//    要求：两个动作分别按值保存对应的参数。以后即使创建另一张表，第一张表也应继续使用自己的两个值。
Menu make_menu(int low, int high)
{
    return {{'L', [low](int& light) { light = low; }}, {'H', [high](int& light) { light = high; }}};
}

// ② 实现 dispatch(menu, key, light)。先看这里的“动作”怎么用：动作接收一个 int&，可以直接改这个整数。
//    例如 action 是“亮度加 3”：int light = 10; action(light);  调用后 light 为 13。
//    动作也能记住上次做到哪一步。例如预设依次为 25%、50%，一个动作在内部记录下次该选哪档。
//    连续调用表里的同一个动作，第一次得到 25%，第二次就接着得到 50%。
//    要求：用一次 find 查 key。找到有效动作就直接调用表里的那一个，传入 light，执行一次并返回 true。
//    如果键缺失，或键已登记但 std::function 为空，返回 false，light 保持原值。
//    调用例：给 'T' 登记“亮度加 3”。从 10 开始，dispatch(menu, 'T', light) 返回 true，亮度变为 13；
//    再调用 dispatch(menu, '?', light)，若 '?' 未登记，返回 false，亮度仍为 13。
bool dispatch(const Menu& menu, char key, int& light)
{
    auto it = menu.find(key);
    if (it == menu.end() || !it->second)
    {
        return false;
    }
    it->second(light);
    return true;
}
void test_implementation()
{
    const auto first = make_menu(15, 80);
    const auto second = make_menu(7, 61);
    // 骨架返回空表也可以安全运行。沿用测试自己的读取工具，这组检查只依赖第①题。
    auto sets_level = [](const Menu& menu, char key, int expected)
    {
        int light = -1;
        const auto it = menu.find(key);
        if (it == menu.end() || !it->second)
        {
            return false;
        }
        it->second(light);
        return light == expected;
    };
    check(first.size() == 2 && sets_level(first, 'L', 15) && sets_level(first, 'H', 80), "2① 第一张表分别设置 15、80");
    check(second.size() == 2 && sets_level(second, 'L', 7) && sets_level(second, 'H', 61) && sets_level(first, 'L', 15),
          "2① 第二张表独立保存自己的预设");

    int calls = 0;
    const Menu menu{
        {'T',
         [&calls](int& light)
         {
             ++calls;
             light += 3;
         }},
        {'N', [count = 0](int& light) mutable { light = ++count; }},
        {'E', {}}
    };
    int light = 10;
    const bool hit = dispatch(menu, 'T', light);
    check(hit && calls == 1 && light == 13, "2② 命中，执行 T 一次");
    light = 37;
    check(!dispatch(menu, '?', light) && light == 37, "2② 键缺失，保持亮度");
    check(!dispatch(menu, 'E', light) && light == 37, "2② 键存在但动作为空，保持亮度");
    const bool first_hit = dispatch(menu, 'N', light);
    const int first_level = light;
    const bool second_hit = dispatch(menu, 'N', light);
    check(first_hit && second_hit && first_level == 1 && light == 2, "2② 连续调用的是表里同一个计数动作");
}

// ==== 练习 3　找 bug：只改这两处，每处一行 ====
// ① 修好 is_registered，让它准确回答“这个键登记了吗”。
//    表中只有 'E'，且 'E' 的动作为空。现在查询 'E' 得到 false，再查询 '?'，表里多了一项。
//    期望：查询 'E' 得到 true，查询 '?' 得到 false，两次查询后表里仍只有 'E'。
// 改动（补充）：你的 find 写法能区分已登记的 'E' 和缺失的 '?'，查询后仍只有 1 项。
// 本题限改一行。保留原函数签名，只把原来的 return 改成 return menu.contains(key); 就满足要求。
bool is_registered(const Menu& menu, char key)
{
    auto it = menu.find(key);
    return it != menu.end();
}

// ② 修好 run_keys，让它按输入顺序执行动作，处理完 'X' 就结束。
//    已登记 A 和 X，输入 "A?XA" 时，现在执行 A、X、A 三次。期望只执行 A、X，返回 2。
//    如果输入 "?AA"，则跳过未知键，执行两个 A，返回 2。
int run_keys(const Menu& menu, std::string_view keys, int& light)
{
    int hits = 0;
    for (char key : keys)
    {
        const auto it = menu.find(key);
        if (it != menu.end() && it->second)
        {
            it->second(light);
            ++hits;
        }
        if (key == 'X')
        {
            break;
        }
    }
    return hits;
}

void test_fixes()
{
    Menu registered{{'E', {}}};
    check(is_registered(registered, 'E'), "3① 识别已登记的空动作");
    const bool missing = is_registered(registered, '?');
    check(!missing && registered.size() == 1, "3① 查询未知键保持项数");
    const Menu menu{{'A', [](int& light) { light += 1; }}, {'X', [](int& light) { light *= 10; }}};
    int light = 0;
    const int hits = run_keys(menu, "A?XA", light);
    check(hits == 2 && light == 10, "3② 执行 X 后结束，末尾的 A 没有执行");
    light = 0;
    check(run_keys(menu, "?AA", light) == 2 && light == 2, "3② 没有 X 就处理到末尾");
}

int main()
{
    test_predictions();
    test_implementation();
    test_fixes();
}

// ==== 思考题　把解释写在各自的“你的答案”后面 ====
// (a) 解释 P1、P2 中查同一个 '?'，为什么只有一次改变了表的项数？新项的函数指针保存什么值？
// 你的答案：map的[]会插入缺失键，新项默认空指针。
// (b) 解释 make_menu(15, 80) 返回后，执行 menu.at('H')(light) 从哪个对象读到 80，又把 80 写到谁身上？
// 你的答案：{'H', [high](int& light) { light = high; }} light上。
// 改动（补充）：你答对了写到哪里。再看 80 从哪里来：建表时，[high] 把当时的 80 存进 'H' 对应的 lambda 对象。
// make_menu 返回后，这个对象仍由表里的 std::function 保存。执行 menu.at('H')(light) 时，
// light = high 从该对象读出 80，通过 int& 写进调用者传入的那个亮度变量。
// (c) 解释第 2② 题的 'N' 动作。如果每次命中都先写 auto action = it->second，再调用 action(light)，
//     连按两次 N 各得到几？请指出每轮递增的是表里的 count，还是临时副本的 count。
// 你的答案：
// 改动：两次亮度依次为 1、1。表里 'N' 的 count 初值为 0。
// 第一次按 N：auto action = it->second 复制动作，副本的 count 从 0 加到 1，写进 light。这次调用结束时副本销毁。
// 第二次按 N：表里原动作的 count 仍是 0，新副本又从 0 加到 1，light 再次得到 1。
// 你在 dispatch 里写的 it->second(light) 直接调用表里的动作，同一个 count 依次从 0 到 1、再到 2。
