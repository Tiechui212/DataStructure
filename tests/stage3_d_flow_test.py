import pathlib
import shutil
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
root = pathlib.Path(__file__).resolve().parents[1]


def run(lines, extra_files=None):
    with tempfile.TemporaryDirectory() as folder:
        work = pathlib.Path(folder)
        shutil.copyfile(root / 'papers.txt', work / 'papers.txt')
        shutil.copyfile(root / 'papers_import.txt', work / 'papers_import.txt')
        for name, content in (extra_files or {}).items():
            (work / name).write_text(content, encoding='utf-8')
        result = subprocess.run(
            [str(exe)], input='\n'.join(lines) + '\n', text=True,
            encoding='utf-8', errors='replace', capture_output=True,
            cwd=work, timeout=20)
        assert result.returncode == 0, result.stderr
        saved = work / 'papers_saved.txt'
        saved_text = saved.read_text(encoding='utf-8') if saved.exists() else ''
        return result.stdout, saved_text


output, saved = run([
    '1', '8', '6', '1001', '9', '6', '1002', '10', '6', '1003',
    '11', 'papers_import.txt', '1', 'n', '5', '0'
])
assert '按年份降序排序完成，搜索索引已重建。' in output
assert '按引用次数降序排序完成，搜索索引已重建。' in output
assert '按标题字母顺序排序完成，搜索索引已重建。' in output
assert '合并成功，当前共有 53 篇论文' in output
assert all(f'ID: {paper_id}' in output for paper_id in (1001, 1002, 1003))
rows = [line.split('|') for line in saved.splitlines()[1:]]
assert len(rows) == 53
assert all((int(rows[i][9]), -int(rows[i][0])) >=
           (int(rows[i + 1][9]), -int(rows[i + 1][0]))
           for i in range(len(rows) - 1))
print('PASS sort menus, index rebuild, merge, display and save')

output, _ = run(['1', '11', 'missing.txt', '6', '1001', '0'])
assert '第二个论文列表加载失败，当前数据保持不变。' in output
assert 'ID: 1001\n标题: Support-Vector Networks' in output
print('PASS missing import leaves current list unchanged')

header = (root / 'papers.txt').read_text(encoding='utf-8').splitlines()[0]
duplicate = '\n'.join([
    header,
    '1001|Conflicting Record|Team D|Testing||||||2026|999|Must not replace the first-list record.',
    '2004|Additional Record|Team D|Testing||||||2022|4|A unique imported paper.'
]) + '\n'
output, _ = run(
    ['1', '11', 'duplicate_import.txt', '3', 'y', '6', '1001', '0'],
    {'duplicate_import.txt': duplicate})
assert '合并成功，当前共有 51 篇论文' in output
assert 'ID: 1001\n标题: Support-Vector Networks' in output
print('PASS deduplication keeps the first-list record')

overflow_rows = [header]
for index in range(951):
    overflow_rows.append(
        f'{3000 + index}|Overflow {index}|Team D|Testing||||||2020|1|Capacity test.')
overflow = '\n'.join(overflow_rows) + '\n'
output, _ = run(
    ['1', '11', 'overflow.txt', '2', 'n', '6', '1001', '0'],
    {'overflow.txt': overflow})
assert '合并失败，可能是数据无效或容量超限；当前数据保持不变。' in output
assert 'ID: 1001\n标题: Support-Vector Networks' in output
print('PASS capacity failure is atomic')
