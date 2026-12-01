# 阶段三 B：有序论文列表合并

对应任务 3.2 和分工中第二部分 B。生产文件放在仓库根目录：`merge.h`、`merge.cpp`；复用原有 `paper.h`，不重新定义 `PaperList` 或 `g_papers`。

## 交付与运行

在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_merge_tests.ps1
```

脚本默认使用本机 MinGW，也可用 `-Compiler '编译器完整路径'` 指定；生产模块兼容 C++11，独立测试使用 C++17。测试程序含单独的 `main()`，不加入正式菜单程序。Windows 链接参数设置 16 MB 栈，以兼容现有加载器的大型局部对象。

实测 **26 组通过、0 组失败**，编译开启 `-Wall -Wextra -pedantic`，无警告。详见 `tests/merge_test_results.txt`。覆盖三种标准、空表、单篇、交错顺序、相同主关键字按 ID 排序、极值 ID、两个列表内部及跨列表重复 ID、内容冲突、恰好 1000 条、超限失败、2000 条去重后恰好 1000 条、无效参数和输出别名。三种标准分别执行固定种子 `20261201` 的 80 轮随机测试，每轮检查普通和去重模式；独立对照先选择记录再排序，不复用双指针合并。还将原始 50 篇论文拆为两表，验证三种标准和两种模式下所有记录字段完整。正常及容量失败时逐字节检查输入未变，容量失败时还检查输出未变。

## 公共排序接口与依赖

仓库当前尚无 A 的 `sort.h / sort.cpp`。本次附上与分工完全一致的 `sort.h` 公共接口声明；A 后续直接沿用此文件并在 `sort.cpp` 实现比较和快速排序。合并模块调用 `paperComesBefore()`，不私自实现另一套生产排序规则。

为独立验证 B，`tests/support/sort_contract.cpp` 仅提供测试版比较函数：年份和引用次数降序，标题按 `strcmp()` 升序，主关键字相同时 ID 升序。它不实现快速排序，不参与正式构建。测试脚本发现根目录已有 `sort.cpp` 后会自动使用 A 的真实实现，届时再运行同一测试即可检查模块契合程度。正式链接 `merge.cpp` 时必须同时链接 A 的 `sort.cpp`，不能再链接此测试替代文件。

## 接口与行为

```cpp
bool mergeSortedPaperLists(const PaperList& first, const PaperList& second,
                          PaperList& result, SortKey key,
                          bool removeDuplicateId = false);
```

- 两个输入必须使用同一 `SortKey`，并已满足完整比较规则（包括 ID 次关键字）。函数验证顺序，不在内部排序。
- 普通模式保留所有记录。相同比较键时先取第一个列表的记录。
- 去重模式按 ID 判断。某 ID 在第一个列表存在时始终优先保留其中最先出现的记录；否则保留第二个列表中最先出现的记录。“最先”以传入有序列表中的位置为准。内部重复和跨表重复均处理，ID 可以为负数、零或整数极值。
- 即使第二个列表的冲突记录年份更新、引用更多或标题更靠前，也会跳过它，最终保留第一表记录。保留下来的记录仍按自身字段有序。
- 去重模式按实际输出数量检查容量：两表总长大于 `MAX_PAPERS`，但去重后不超限时允许成功。
- 无效枚举、负长度、长度超限、标题缺少结束符、输入无序、输出与任一输入是同一对象、容量不足或内存申请失败时返回 `false`，`result` 不变。两个输入可以是同一个对象，只要求输出独立。
- 成功时更新 `result.length` 和有效记录区；尾部闲置空间不清零。两个输入在任何情况下均不修改。堆上的临时表构建完毕后才提交到结果，避免失败污染数据。

## D 的接入示例

```cpp
#include "merge.h"
#include "search_service.h"
#include <memory>

// 第二表必须已经独立加载并按相同 key 排序；排序和显示由 A/D 提供。
auto merged = std::unique_ptr<PaperList>(new PaperList);
const SortKey key = SortKey::YearDesc;
sortPapers(g_papers, key);
rebuildSearchIndexes();  // 当前表排序后立刻重建，合并失败也不会留下旧索引。
sortPapers(imported, key);
if (mergeSortedPaperLists(g_papers, imported, *merged, key, true)) {
    g_papers = *merged;
    rebuildSearchIndexes();
    displayPaperList(g_papers);
} else {
    // D 在菜单中提示输入无序、参数错误、内存不足或容量超限等失败。
}
```

`imported` 由 D 用堆内存独立加载，不能调用会直接覆盖 `g_papers` 的旧加载接口来代替。正式菜单编号沿用现有菜单 11；本次不改动 D 的主程序。上例只表示接口衔接：若菜单要求“加载失败/合并失败时连原排序也不改变”，应先复制当前表到堆上的工作副本，排序并合并成功后再整体提交。

## 算法与复杂度（报告可用）

先验证输入的长度、标题和顺序。双指针每次取两个当前位置中靠前的一条并向前移动对应指针，最多处理 `n + m` 条记录。去重时先建立第一表 ID 集合，再以已输出 ID 集合跳过重复。由于重复 ID 不一定相邻，不能只和上一条输出比较；也不能直接保留双指针首次遇到的版本，否则可能误保留第二表记录。

普通模式时间 `O(n+m)`；哈希去重模式期望时间 `O(n+m)`，极端哈希冲突下最坏可为 `O((n+m)^2)`。计入字符串比较时还依赖标题长度，当前标题固定最多 255 字节。输出临时表固定分配 `MAX_PAPERS` 个位置，辅助空间 `O(MAX_PAPERS)`；去重集合额外使用 `O(n+m)`，实际受两表容量约束。这里只做双表合并，额外的排序性能比较和 K 路合并说明由 C 按分工完成。
