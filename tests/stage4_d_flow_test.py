"""Black-box menu tests with an independent set/deque graph oracle."""
import collections
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

EXE = pathlib.Path(sys.argv[1]).resolve()
ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = (ROOT / 'papers.txt').read_text(encoding='utf-8').splitlines()[0]
PASSED = 0


def paper(paper_id, title, keywords, year=2020, citations=1):
    return [str(paper_id), title, 'Team D', *(keywords + [''] * (6 - len(keywords))),
            str(year), str(citations), 'Integration test abstract.']


FIXTURE = [
    paper(1102, 'Zulu', ['alpha', '', 'beta'], 2020, 3),
    paper(1001, 'Alpha', ['alpha', 'beta', 'gamma'], 2022, 4),
    paper(509, 'Middle', ['beta', 'gamma', 'delta'], 2021, 2),
    paper(77, 'Bridge', ['delta'], 2019, 9),
    paper(-4, 'Island', ['unique'], 2017, 8),
    paper(9999, 'Separate', ['pair'], 2025, 6),
    paper(201, 'Pair', ['pair'], 2018, 5),
]
ADDED = paper(1203, 'Added Paper', ['alpha'], 2026, 7)
IMPORTED = [paper(1102, 'Conflicting', ['pair'], 2027, 999),
            paper(4200, 'Imported Paper', ['alpha'], 2026, 10)]


def text(rows):
    return HEADER + '\n' + '\n'.join('|'.join(row) for row in rows) + '\n'


def run(lines, rows=FIXTURE, extra=None):
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        (work / 'papers.txt').write_text(text(rows), encoding='utf-8')
        shutil.copyfile(ROOT / 'papers_import.txt', work / 'papers_import.txt')
        for name, content in (extra or {}).items():
            (work / name).write_text(content, encoding='utf-8')
        result = subprocess.run([str(EXE)], input='\n'.join(lines) + '\n',
                                text=True, encoding='utf-8', errors='strict',
                                capture_output=True, cwd=work, timeout=30)
        assert result.returncode == 0, (result.returncode, result.stderr)
        saved = work / 'papers_saved.txt'
        saved_rows = ([line.split('|') for line in saved.read_text(encoding='utf-8').splitlines()[1:]]
                      if saved.exists() else None)
        return result.stdout, saved_rows


def oracle(rows, paper_id):
    start = next(i for i, row in enumerate(rows) if int(row[0]) == paper_id)
    keywords = [set(filter(None, row[3:9])) for row in rows]
    queue = collections.deque([start])
    seen = {start}
    order = []
    while queue:
        current = queue.popleft()
        order.append(int(rows[current][0]))
        # A 的头插法使同层邻接节点按当前下标降序被发现。
        for other in reversed(range(len(rows))):
            if other not in seen and keywords[current] & keywords[other]:
                seen.add(other)
                queue.append(other)
    return order


def bfs_results(output):
    results = []
    for match in re.finditer(r'BFS 访问顺序（包含起始论文，共 (\d+) 篇）：\n', output):
        block = output[match.end():].split('\n--- 学术文献管理与关联分析系统 ---', 1)[0]
        ids = [int(value) for value in re.findall(r'^ID: (-?\d+)$', block, re.MULTILINE)]
        assert len(ids) == int(match.group(1)), block
        assert all(label in block for label in ('标题:', '作者:', '关键词:', '年份:', '引用次数:', '摘要:'))
        results.append(ids)
    return results


def passed(name):
    global PASSED
    PASSED += 1
    print('PASS ' + name)


def add_command(row):
    return ['3', *row]


def ordered(rows, key):
    if key == '1':
        return sorted(rows, key=lambda row: (-int(row[9]), int(row[0])))
    if key == '2':
        return sorted(rows, key=lambda row: (-int(row[10]), int(row[0])))
    return sorted(rows, key=lambda row: (row[1], int(row[0])))


output, _ = run(['12', '0'])
assert '请先加载论文数据。' in output and '请输入起始论文 ID:' not in output
passed('menu 12 refuses unloaded data')

original = [line.split('|') for line in (ROOT / 'papers.txt').read_text(encoding='utf-8').splitlines()[1:] if line]
output, _ = run(['1', '12', '1001', '0'], original)
assert '当前共有 50 篇论文' in output
assert bfs_results(output) == [oracle(original, 1001)]
passed('original 50 papers and complete displayed BFS order')

output, _ = run(['1', '12', '1102', '12', '1001', '0'])
assert bfs_results(output) == [oracle(FIXTURE, 1102), oracle(FIXTURE, 1001)]
passed('sparse IDs and hash collision locate correct start')

output, _ = run(['1', '12', '123456', '0'])
assert '未找到 ID 为 123456' in output and not bfs_results(output)
passed('missing ID never traverses')

invalid = ['', 'abc', '1102junk', '2147483648', '-2147483649', '1.5']
commands = ['1']
for value in invalid:
    commands += ['12', value]
output, _ = run(commands + ['12', ' 1102 ', '0'])
assert output.count('无效的 ID，请输入整数。') == len(invalid)
assert bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('empty, noninteger, trailing text, overflow IDs and recovery')

output, _ = run(['1', '12'])
assert '请输入起始论文 ID:' in output and not bfs_results(output)
passed('EOF at BFS prompt exits')

output, _ = run(['1', '12', '-4', '12', '9999', '12', '1102', '0'])
assert bfs_results(output) == [oracle(FIXTURE, value) for value in (-4, 9999, 1102)]
assert '孤立论文' in output
passed('isolated paper, separate component, cycle and indirect association')

after_add = FIXTURE + [ADDED]
after_delete = [row for row in after_add if int(row[0]) != 1001]
output, saved = run(['1', *add_command(ADDED), '12', '1203', '4', '1001',
                     '12', '1203', '6', '509', '7', 'Middle', '5', '0'])
assert bfs_results(output) == [oracle(after_add, 1203), oracle(after_delete, 1203)]
assert output.count('ID: 509\n标题: Middle') >= 2
assert saved == after_delete
passed('add, delete, shifted hash/BST indexes, BFS and save')

commands = ['1']
expected = []
current = FIXTURE
for menu, key in [('8', '1'), ('9', '2'), ('10', '3')]:
    commands += [menu, '12', '1102', '6', '1001', '7', 'Alpha']
    current = ordered(current, key)
    expected.append(oracle(current, 1102))
output, saved = run(commands + ['5', '0'])
assert bfs_results(output) == expected and saved == current
assert output.count('ID: 1001\n标题: Alpha') >= 6
passed('all sort menus rebuild graph, hash and BST')

for key in ('1', '2', '3'):
    retained = {row[0]: row for row in FIXTURE}
    for row in IMPORTED:
        retained.setdefault(row[0], row)
    merged = ordered(list(retained.values()), key)
    output, saved = run(['1', '11', 'import.txt', key, 'y', '12', '4200',
                         '6', '1102', '7', 'Imported Paper', '5', '0'],
                        extra={'import.txt': text(IMPORTED)})
    assert saved == merged and bfs_results(output) == [oracle(merged, 4200)]
    assert 'ID: 1102\n标题: Zulu' in output
    passed('deduplicated merge and graph/index rebuild, sort key ' + key)

merged = ordered(FIXTURE + IMPORTED, '3')
output, saved = run(['1', '11', 'import.txt', '3', 'n', '12', '1102', '5', '0'],
                    extra={'import.txt': text(IMPORTED)})
assert saved == merged and bfs_results(output) == [oracle(merged, 1102)]
passed('non-deduplicated merge retains records and uses first indexed ID')

output, saved = run(['1', '11', 'missing.txt', '12', '1102', '5', '0'])
assert '第二个论文列表加载失败' in output and saved == FIXTURE
assert bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('failed import preserves graph and current data')

overflow = [paper(30000 + i, 'Overflow ' + str(i), []) for i in range(994)]
output, saved = run(['1', '11', 'overflow.txt', '2', 'n', '12', '1102', '5', '0'],
                    extra={'overflow.txt': text(overflow)})
assert '合并失败' in output and saved == FIXTURE
assert bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('capacity failure preserves graph and current data')

output, _ = run(['1', *add_command(ADDED), '12', '1203', '1', '12', '1203', '12', '1102', '0'])
assert bfs_results(output) == [oracle(after_add, 1203), oracle(FIXTURE, 1102)]
assert '未找到 ID 为 1203' in output
passed('reload removes added paper and its graph edges')

output, _ = run(['1', '12', '1102', '0'], [])
assert '成功加载 0 条' in output and '未找到 ID 为 1102' in output
assert not bfs_results(output)
passed('empty dataset rebuild')

for field, prefix, invalid_value in [('ID', ['3'], '1102junk'),
                                      ('year', ['3', *ADDED[:9]], 'bad'),
                                      ('citations', ['3', *ADDED[:10]], '2147483648')]:
    output, saved = run(['1', *prefix, invalid_value, '12', '1102', '5', '0'])
    assert saved == FIXTURE and bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('invalid add ID, year or citations commits no record')

output, saved = run(['1', '3', '1102', '4', '1102junk', '12', '1102', '5', '0'])
assert '论文ID已存在' in output and '无效的 ID，删除操作已取消' in output
assert saved == FIXTURE and bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('duplicate add and malformed delete preserve graph')

for answers in (['4'], ['1', 'maybe']):
    output, saved = run(['1', '11', 'papers_import.txt', *answers, '12', '1102', '5', '0'])
    assert '输入无效，合并操作已取消' in output and saved == FIXTURE
    assert bfs_results(output) == [oracle(FIXTURE, 1102)]
passed('invalid merge choices preserve data and graph')

output, _ = run(['1', '12', '1102', '0'], extra={'papers.txt': HEADER + '\ninvalid\n'})
assert '论文数据加载失败' in output and '请先加载论文数据' in output and not bfs_results(output)
passed('malformed initial load leaves BFS unavailable')

print(f'SUMMARY {PASSED} passed, 0 failed')
