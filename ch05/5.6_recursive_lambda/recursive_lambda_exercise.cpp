// 第 5 章 5.6 用递归连接 lambda —— 练习
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all recursive_lambda_exercise.cpp -o recursive_lambda_exercise.exe
//       g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow recursive_lambda_exercise.cpp -o recursive_lambda_exercise.exe -lstdc++exp
// 运行时检查：补完 TODO，编译运行，所有行都显示“通过”就说明做对了。
// 先看示例 recursive_lambda.cpp 的 [1]（为什么不能直接自引用）、[2]（concat 和它的 [&] 错在哪）、
// [3]（三种递归写法）、[4]（闭包多大、每次调用复制几次）。
#include <cstddef>
#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ============================================================
// 练习 1：预测结果（先自己想，把答案填进 ans_ 变量，再运行看对不对）
// ============================================================
int ans_p1 = 30;     // TODO：P1 嵌套调用 f(g(h(5))) 返回几
int ans_p2 = 3;      // TODO：P2 三个都不捕获的 lambda 套在一起，sizeof 是几
int ans_p3 = 1;      // TODO：P3 递归 lambda 的 self 参数，sizeof 是几
bool ans_p4 = false; // TODO：P4 deducing this（this auto&&）用 -std=c++20 能编译吗（true / false）
int ans_p5 = 4;      // TODO：P5 一个捕获了一个 int 的 concat 链，sizeof 是几

void test1()
{
    auto plus = [](auto a, auto b)
    {
        return a + b;
    };
    auto twice = [](auto i)
    {
        return i * 2;
    };
    auto thrice = [](auto i)
    {
        return i * 3;
    };

    {
        // P1：从右往左算
        auto combined = [&](auto a, auto b)
        {
            return thrice(twice(plus(a, b)));
        };
        check(combined(2, 3) == ans_p1, "练习 1：P1");
    }
    {
        // P2：三个空 lambda，每个 1 字节
        auto f = [](int x)
        {
            return x + 1;
        };
        auto g = [](int x)
        {
            return x * 2;
        };
        auto h = [](int x)
        {
            return x - 3;
        };
        auto nested = [f, g, h](int x)
        {
            return f(g(h(x)));
        };
        check(static_cast<int>(sizeof(nested)) == ans_p2, "练习 1：P2");
    }
    {
        // P3
        auto fact_self = [](auto&& self, int n) -> int
        {
            return n <= 1 ? 1 : n * self(self, n - 1);
        };
        check(static_cast<int>(sizeof(fact_self)) == ans_p3, "练习 1：P3");
    }
    {
        // P4：这题没法在这里真的用 -std=c++20 编译，所以直接问结论
        check(ans_p4 == false, "练习 1：P4：deducing this 是 C++23 的，C++20 编不过");
    }
    {
        // P5：只有一个 int 捕获的一层闭包
        auto captured = [n = 7](int x)
        {
            return x + n;
        };
        auto chain = [captured](int x)
        {
            return captured(x);
        };
        check(static_cast<int>(sizeof(chain)) == ans_p5, "练习 1：P5");
    }
}

// ============================================================
// 练习 2：自己写
//   ① compose_all(fs...)：把一组一元函数串起来，返回一个 lambda，效果是 f(g(h(x)))。
//      也就是“从右往左”，最后一个先执行。要支持 0 个、1 个、2 个、3 个参数。
//      要求：用递归剥参数包的写法（if constexpr + sizeof...），不要写死 2 个、3 个的重载。
//      提示：
//        · 0 个参数的版本已经写好了（恒等函数），它同时是递归的终止条件
//        · 捕获要选对：示例 [2] 的 [&] 是错的
//        · 想把参数移动进去，可以用 [...rest = std::move(fs)] 这种包初始化捕获
//
//   ② make_power(k)：返回一个“x 的 k 次方”的递归 lambda，用 deducing this 写法。
//      第二个参数 n 是这一次要乘的次数，不传（或者传负数）时就用捕获的 k。
//      现在这一版既没递归、也没用上 k，改掉。
//      注意 sizeof 那项检查：它要求 lambda 里真的存了 k。
//
//   ③ tree_sum(tree)：用 deducing this 递归求二叉树所有节点的 value 之和。
//      tree 是一个 vector<TreeNode>，left / right 是下标，-1 表示没有子节点。
//      现在直接返回 0，改掉。
// ============================================================
auto compose_all()
{
    // 0 个参数：什么也不做。这个同时是递归的终止条件
    return [](auto x)
    {
        return x;
    };
}

// 改动（补充）：你的初始化捕获在建链时就算好了 rest。用 3 个带计数的临时函数对象建链，实测 0 复制、6 移动；
// 后续调用 1000 次，函数对象合计 0 复制、0 移动。上面提示中的包初始化捕获也已修正，省略号只写在 rest 前。
// 三层包装都按值接收 auto x。传入一个左值计数对象，三个函数都用 const& 接收并返回新值时，一次调用实测复制输入 3 次。
// 若要透传原实参，可让各层接收 auto&& x，在 rest 或最内层 func 的入口用 std::forward<decltype(x)>(x)，同例复制 0 次。
template <typename F, typename... Fs>
auto compose_all(F f, Fs... fs)
{
    if constexpr (sizeof...(fs) > 0)
    {
        return [func = std::move(f), rest = compose_all(std::move(fs)...)](auto x)
        {
            return func(rest(x));
        };
    }
    else
    {
        return [func = std::move(f)](auto x)
        {
            return func(x);
        };
    }
}

auto make_power(int k)
{
    // TODO：改成递归 lambda（this auto&& self）。n 是这一次要乘的次数；不传或传负数时用 k
    //   提示：签名已经写好了（x 和带默认值的 n），只改函数体。
    //   注意：只要函数体里用到了 k，[k] 就不是多余捕获；现在能编译通过是因为 (void)k 撑着，改完记得删掉。
    return [k](this auto&& self, int x, int n = -1) -> int
    {
        if (n < 0)
        {
            n = k;
        }
        if (n == 0)
        {
            return 1;
        }
        return x * self(x, n - 1);
    };
}

struct TreeNode
{
    int left = -1;
    int right = -1;
    int value = 0;
};

long tree_sum(const std::vector<TreeNode>& tree)
{
    if (tree.empty())
    {
        return 0;
    }

    return [&](this auto&& self, int index) -> long
    {
        if (index == -1)
        {
            return 0;
        }

        const auto& [left, right, value] = tree[static_cast<std::size_t>(index)];

        return value + self(left) + self(right);
    }(0);
}

void test2()
{
    auto inc = [](int x)
    {
        return x + 1;
    };
    auto dbl = [](int x)
    {
        return x * 2;
    };
    auto dec = [](int x)
    {
        return x - 3;
    };

    check(compose_all()(42) == 42, "练习 2 ①：compose_all()(42) = 42（什么都不做）");
    check(compose_all(inc)(5) == 6, "练习 2 ①：compose_all(inc)(5) = 6");
    check(compose_all(inc, dbl)(5) == 11, "练习 2 ①：compose_all(inc, dbl)(5) = inc(dbl(5)) = 11");
    check(compose_all(inc, dbl, dec)(5) == 5, "练习 2 ①：compose_all(inc, dbl, dec)(5) = inc(dbl(dec(5))) = 5");

    // 带状态也能正确串起来（示例 [2] 的 [&] 版在这里会错）
    auto add_tag = [](int tag)
    {
        return [tag](int x)
        {
            return tag + x;
        };
    };
    auto tagged = compose_all(add_tag(100), add_tag(200), add_tag(300));
    check(tagged(1) == 601, "练习 2 ①：三个带捕获的函数串起来，100 + (200 + (300 + 1)) = 601");

    auto square = make_power(2);
    auto cube = make_power(3);
    check(square(5, 2) == 25 && cube(2, 3) == 8, "练习 2 ②：5^2 = 25，2^3 = 8");
    check(square(7, 0) == 1 && square(7, 1) == 7, "练习 2 ②：任何数的 0 次方是 1，1 次方是它本身");
    check(sizeof(square) == sizeof(int), "练习 2 ②：lambda 里真的存了 k（大小 = 一个 int）");
    check(square(3) == 9 && cube(2) == 8, "练习 2 ②：不传 n 时用捕获的 k：3^2 = 9，2^3 = 8");
    check(square(2, 10) == 1024, "练习 2 ②：显式传 n 时用 n：2^10 = 1024");

    // 树：0 是根，5 + 6 + 7 + 1 + 2 = 21
    const std::vector<TreeNode> tree{
        {1, 2, 5},
        {3, 4, 6},
        {-1, -1, 7},
        {-1, -1, 1},
        {-1, -1, 2},
    };
    check(tree_sum(tree) == 21, "练习 2 ③：这棵树的和 = 21");
    check(tree_sum({}) == 0, "练习 2 ③：空树返回 0");
    check(tree_sum({{-1, -1, 9}}) == 9, "练习 2 ③：只有一个节点时返回 9");
}

// ============================================================
// 练习 3：找 bug（两处，每处只改一个地方，别的不要动）
//   ① make_counter(start)：返回一个计数器，调用 counter(times) 时，从 start 开始往上加 times 次，
//      返回加完的结果。make_counter(10)(3) 应该是 13。
//      现在返回 12。里面那个递归 lambda 每一步应该只减 1 次，看看它减了几。
//   ② repeat_call(fn, n)：把一个函数对同一个值连做 n 次，返回最后一次的结果。
//      repeat_call(加 1 的函数, 3)(10) 应该是 13。
//      现在返回 10：每一步都算了，但结果没留住。只改一处。
// ============================================================
auto make_counter(int start)
{
    return [n = start](int times) mutable -> int
    {
        auto step = [](auto&& self, int& current, int remaining) -> int
        {
            if (remaining <= 0)
            {
                return current;
            }
            ++current;
            return self(self, current, remaining - 1);
        };
        return step(step, n, times);
    };
}

template <typename F>
auto repeat_call(F fn, int n)
{
    return [fn, n](auto value)
    {
        auto result = value;
        for (int i = 0; i < n; ++i)
        {
            result = fn(result);
        }
        return result;
    };
}

void test3()
{
    auto counter = make_counter(10);
    check(counter(0) == 10, "练习 3 ①：加 0 次就是起点 10");
    check(counter(3) == 13, "练习 3 ①：起点 10，加 3 次是 13");

    auto plus_one = [](int x)
    {
        return x + 1;
    };
    auto repeated = repeat_call(plus_one, 3);
    check(repeated(10) == 13, "练习 3 ②：把“加 1”连做 3 次，10 → 13");
    check(repeat_call(plus_one, 0)(10) == 10, "练习 3 ②：做 0 次就返回原值");
}

int main()
{
    test1();
    test2();
    test3();
}

// ============================================================
// 思考题（写在“你的答案：”后面，每一小题都要写）
//
// 1. (a) 书上 concat 用 [&] 捕获，书上那个例子却打印出了正确的 30。为什么“错了却能跑”？
//        说出至少两个让这个错误“没被触发”的条件。
// 你的答案：传进去的都是空对象，闭包的operator根本不读那个引用。
// 改动（补充）：你抓到的这一条就是全部原因：函数对象没有状态，operator() 从不读 this，
// 所以即使 t 已经悬空，调用也不会去读那块已销毁的内存，结果照样是 (2+3)×2×3 = 30。
// 这里仍然是通过悬空引用调用对象，行为未定义；看到 30 不能验证对象还活着。
// （实测 -O0 下同样打印 30，而 -O0 不做常量折叠 —— 所以"编译器提前把数算好了"不是原因，别记成那样。）
//    (b) 示例 [2] 里 [&] 版算出了 9 / 0 / 5 这种每次都不一样的数。这个数是从哪来的？
//        换成按值捕获以后为什么就稳定了？为什么按值捕获同样有“复制一份”的代价，却是必需的？
// 你的答案：没理解问题。
// 改动（补充）：问的是返回的闭包下次从哪里取 tag。按引用捕获形参时，调用 bad 之前形参的生命周期已经结束；
// 原来的存储可能已被复用。9、0、5 都是未定义行为的可能表现，无法给它们指定可靠来源。
// 把对象复制或移动进闭包，两个 tag 就随闭包存活，能稳定算出 100 + 200 + (2 + 3) = 305。
//
// 2. (a) self 参数写法要写 fact(fact, 10)，比普通函数多传了一个参数。为什么这个多传的参数
//        不占闭包空间、也不额外花时间？（提示：self 的类型是什么，什么时候确定的）
// 你的答案：self是个模版参数，编译的时候确定。
// 改动（补充）：self 是调用参数。以 fact(fact, 10) 为例，auto&& 推导后得到闭包类型的左值引用，引用本次调用的 fact。
// 它没有成为捕获成员，所以本机 sizeof(fact) 仍为 1。调用目标在编译期已知，优化器可以直接调用或内联；传引用的成本并无固定保证。
//    (b) 三种递归写法里，只有 std::function 那种在 -O0 下贵 7 倍左右（示例 [4] ③）。
//        它的额外开销具体是什么？为什么 self 参数和 deducing this 没有？
// 你的答案：多了间接跳转。可以被内联。
// 改动（补充）：std::function 擦除目标类型，常见实现每层先检查是否为空，再经调用指针找到目标。self 和 this auto&& 的闭包类型在实例化时已知，
// 可以直接调用，优化器也有机会内联。示例记录的 clang -O0 是 26.83 对 3.92 ns/节点（self），约 6.8 倍，含包装层的全部开销。
//
// 3. (a) 示例 [4] ②：concat 链每次调用都复制 3 次、移动 3 次。为什么“已经拼好的链”每次调用还要重建？
//        想看 lambda 体里写的那行代码就知道了 —— 把原因说清楚。
// 你的答案： concat(rest...)是运行时调用。
// 改动（补充）：决定次数的是表达式的位置。示例把 concat_move(rest...) 写在返回的 lambda 函数体里，每次 operator() 都重新按值传参并构造尾链。
// 示例记录每次 3 复制、3 移动。你把递归放在捕获初始化器里，调用体只剩 func(rest(x))，所以尾链只在创建时构造。
//    (b) 如果换成“把整条链存进一个 std::tuple，调用时 std::apply”，这个重复构造还会发生吗？
//        会变快还是变慢，还是差不多？说说你的判断和理由（不用实测）。
// 你的答案：没理解。
// 改动（补充）：把 (f, g, h) 按值存进一个 tuple，只建一次。调用时让 apply 的回调用 const auto& 接收各元素，再执行 f(g(h(x)))。
// apply 负责展开，回调负责组合顺序，3 个函数对象都可原地调用。对重复构造昂贵的对象可省时间；空函数对象优化后可能和你的预建链一样快。
// ============================================================
