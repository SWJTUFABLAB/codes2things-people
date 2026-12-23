# -*- coding: utf-8 -*-
"""批量同步学生 htmllog 仓库到 COM2026/ JD2026，并重新生成根目录页 index.html。

可重复运行：学生更新仓库后，再次运行即可刷新。
用法: py tools/sync_students.py [--only 2023112417] [--no-pull]
"""
import argparse
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from urllib.parse import quote

ROOT = Path(__file__).resolve().parent.parent
ROSTER = ROOT / 'data' / 'roster.json'
RESULTS = ROOT / 'data' / 'results.json'
CACHE = ROOT / '.cache' / 'repos'
REPORT = ROOT / 'report.md'

# 拷贝仓库内容时排除的目录（防止学生 .github/workflows 污染本仓库）
EXCLUDE_DIRS = {'.git', '.github', 'node_modules', '__pycache__', '.vscode', '.idea',
                '.cache', '.trae', '.vs', '.cursor', '.claude', '.svn', '.hg'}
SKIP_DIR_PARTS = {'node_modules', '.git', '__pycache__', '.github'}
HTML_NAME = 'index.html'


def run(cmd, cwd=None, timeout=120):
    try:
        return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True,
                              encoding='utf-8', errors='replace', timeout=timeout)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(
            cmd, 124, stdout='', stderr=f'命令超过 {timeout} 秒超时')


def force_remove(path: Path) -> bool:
    """删除目录（Windows 下先清除只读属性，只读的 pack 文件会导致 rmtree 失败）。"""
    def _onexc(func, p, exc):
        try:
            os.chmod(p, stat.S_IWRITE)
            func(p)
        except OSError:
            pass
    for _ in range(3):
        if not path.exists():
            return True
        try:
            shutil.rmtree(path, onexc=_onexc)
        except OSError:
            pass
        time.sleep(1)
    return not path.exists()


def ensure_clone(url: str, sid: str, pull: bool, branch: str = ''):
    """返回 (Path|None, 错误信息|None)。pull 失败时保留旧缓存，不删除。"""
    dest = CACHE / sid
    # 必须验证 .git/HEAD：残缺克隆（超时中断）只有 .git/objects，
    # 否则 git -C 会向上找到本项目仓库，酿成大错
    if dest.exists() and not (dest / '.git' / 'HEAD').exists():
        force_remove(dest)
    if dest.exists() and (dest / '.git' / 'HEAD').exists():
        # 学生仓库可能含 Windows 非法文件名（如 "index.html " 末尾空格），
        # 默认 protectNTFS=true 会让 checkout/reset 整体失败
        run(['git', '-C', str(dest), 'config', 'core.protectNTFS', 'false'], timeout=60)
        # 花名册中的仓库地址可能变更，缓存必须同步切换 origin
        remote = run(['git', '-C', str(dest), 'remote', 'set-url', 'origin', url], timeout=60)
        if remote.returncode != 0:
            run(['git', '-C', str(dest), 'remote', 'add', 'origin', url], timeout=60)
        if pull:
            # 浅克隆的历史边界不构成共同祖先，git pull --ff-only 会报
            # "Not possible to fast-forward"，改用 fetch --depth 1 + reset --hard
            br = branch.strip()
            if not br:
                br = run(['git', '-C', str(dest), 'rev-parse', '--abbrev-ref', 'HEAD'], timeout=60)
                br = (br.stdout or '').strip() or 'HEAD'
            r = run(['git', '-C', str(dest), 'fetch', '--depth', '1', 'origin', br], timeout=180)
            if r.returncode != 0 and not branch.strip():
                # 仓库地址变更后，旧缓存的当前分支可能在新仓库中不存在；
                # 读取远端 HEAD 指向的默认分支并重试。
                head = run(['git', '-C', str(dest), 'ls-remote', '--symref', 'origin', 'HEAD'], timeout=120)
                m = re.search(r'ref: refs/heads/([^\s]+)\s+HEAD', head.stdout or '')
                if m:
                    default_br = m.group(1)
                    if default_br and default_br != br:
                        br = default_br
                        r = run(['git', '-C', str(dest), 'fetch', '--depth', '1', 'origin', br], timeout=180)
            if r.returncode == 0:
                r2 = run(['git', '-C', str(dest), 'reset', '--hard', 'FETCH_HEAD'], timeout=120)
                if r2.returncode == 0:
                    run(['git', '-C', str(dest), 'clean', '-ffd'], timeout=120)
                    return dest, None
                out = (r2.stderr or r2.stdout or '').strip()
            else:
                out = (r.stderr or r.stdout or '').strip()
            err = out.splitlines()[-1:] or ['pull failed']
            return dest, f'pull失败(沿用旧缓存): {err[0][:120]}'
        return dest, None
    if not dest.exists():
        dest.parent.mkdir(parents=True, exist_ok=True)
        last_err = ''
        for attempt in range(3):
            cmd = ['git', 'clone', '--depth', '1']
            if branch.strip():
                cmd += ['--branch', branch.strip()]
            cmd += [url, str(dest)]
            r = run(cmd, timeout=600)
            if r.returncode == 0:
                run(['git', '-C', str(dest), 'config', 'core.protectNTFS', 'false'], timeout=60)
                return dest, None
            shutil.rmtree(dest, ignore_errors=True)
            lines = (r.stderr or r.stdout or '').strip().splitlines()
            last_err = lines[-1][:160] if lines else 'clone failed'
            time.sleep(10 * (attempt + 1))  # 递增等待，规避 gitee 限流
        return None, last_err
    return None, 'unknown'


def find_index(repo: Path) -> Path | None:
    """挑选最合适的入口页：
    1) index.html / index.htm（大小写不敏感）
    2) 任意 .html/.htm 回退（文件名含 log/日志 优先，'新建 文本文档' 靠后）
    3) 无扩展名文件嗅探（内容以 <html / <!doctype 开头）
    路径浅优先，排除 node_modules/.git 等干扰。
    """
    bad_parts = ('backup', 'old', 'bak', 'test', 'example', 'demo', 'temp')
    cands = []
    for p in repo.rglob('*'):
        if not p.is_file():
            continue
        rel = p.relative_to(repo)
        if any(part in SKIP_DIR_PARTS for part in rel.parts):
            continue
        if p.stat().st_size == 0 or p.stat().st_size > 5 * 1024 * 1024:
            continue
        name = p.name.lower()
        depth = len(rel.parts)
        if name in ('index.html', 'index.htm'):
            score = depth * 10
        elif p.suffix.lower() in ('.html', '.htm'):
            score = depth * 10 + 20
            stem = p.stem.lower()
            if any(k in stem for k in ('log', '日志', 'weblog', 'diary', '记录')):
                score -= 8
            if '新建' in p.stem or '文本文档' in p.stem:
                score += 40
        elif p.suffix == '':
            # 嗅探无扩展名文件是否为 html
            try:
                head = p.open('rb').read(512).lower()
            except OSError:
                continue
            if b'<html' not in head and b'<!doctype html' not in head:
                continue
            score = depth * 10 + 30
        else:
            continue
        low = str(rel).lower()
        if any(b in low for b in bad_parts):
            score += 50
        cands.append((score, depth, p))
    if not cands:
        return None
    cands.sort(key=lambda x: (x[0], x[1], str(x[2])))
    return cands[0][2]


def copy_site(repo: Path, dest: Path):
    if dest.exists():
        force_remove(dest)
    dest.mkdir(parents=True)

    def ignore(directory, names):
        return [n for n in names if n in EXCLUDE_DIRS]

    # 拷贝全部内容；若 index.html 在子目录，链接时记录子路径即可
    for item in repo.iterdir():
        if item.name in EXCLUDE_DIRS:
            continue
        target = dest / item.name
        if item.is_dir():
            shutil.copytree(item, target, ignore=ignore, ignore_dangling_symlinks=True)
        else:
            shutil.copy2(item, target)


def sync_one(student: dict, pull: bool) -> dict:
    sid, url = student['sid'], student['url']
    group = student['group']
    dir_name = f"{student['pinyin']}{sid}"
    dest = ROOT / group / dir_name
    result = {'sid': sid, 'name': student['name'], 'cls': student['cls'],
              'dir': None, 'link': None, 'status': 'ok', 'msg': ''}
    if student['url_kind'] != 'git':
        result['status'] = 'external' if student['url_kind'] == 'external' else 'nosubmit'
        result['link'] = url if student['url_kind'] == 'external' else None
        return result

    repo, err = ensure_clone(url, sid, pull, student.get('branch', ''))
    if repo is None:
        # 克隆失败：若上次已同步过，沿用旧内容，不让目录页掉链子
        old_idx = find_index(dest) if dest.exists() else None
        if old_idx is not None:
            rel = old_idx.relative_to(dest).as_posix()
            result['dir'] = f'{group}/{dir_name}'
            result['link'] = f'{group}/{dir_name}/{rel}'
            result['msg'] = f'沿用上次同步（本次更新失败: {err}）'
        else:
            result['status'] = 'clone_fail'
            result['msg'] = f'{url} | {err}'
        return result

    idx = find_index(repo)
    if idx is None:
        result['status'] = 'no_index'
        result['msg'] = url
        # 仍然拷贝，方便人工检查
    try:
        copy_site(repo, dest)
    except Exception as e:  # 路径过长等
        result['status'] = 'copy_fail'
        result['msg'] = str(e)
        return result

    result['dir'] = f'{group}/{dir_name}'
    if idx is not None:
        rel_path = idx.relative_to(repo)
        if idx.suffix == '':
            # 无扩展名的 HTML 在 Pages 上以 application/octet-stream 提供，
            # 浏览器会下载而不是渲染，补一份 index.html 作为可访问入口
            alias = dest / rel_path.parent / HTML_NAME
            if not alias.exists():
                shutil.copy2(idx, alias)
            rel_path = rel_path.parent / HTML_NAME
        rel = rel_path.as_posix()
        result['link'] = f'{group}/{dir_name}/{rel}'
        if rel != HTML_NAME:
            result['msg'] = f'入口在子目录 {rel}'
    else:
        result['status'] = 'no_index'
        result['link'] = None
    if err:  # pull 警告不影响状态
        result['msg'] = (result['msg'] + '；' if result['msg'] else '') + err
    return result


def write_index(roster, results):
    by_sid = {r['sid']: r for r in results}
    lines = [
        '<!DOCTYPE html>',
        '<html lang="zh-CN">',
        '<head>',
        '<meta charset="utf-8">',
        '<title>从代码到实物 课程个人日志网站（HTMLLog）</title>',
        '<link rel="stylesheet" href="style.css">',
        '</head>',
        '<body>',
        '<h1>从代码到实物 课程个人日志网站（HTMLLog）</h1>',
    ]
    order = [('COM2026', '通识选修'), ('COM2026', '软件班'),
             ('JD2026', '半导体'), ('JD2026', '集成')]
    for group, cls in order:
        course = next(s['course'] for s in roster if s['group'] == group)
        lines.append(f'<h2>{group} · {course}（{cls}）</h2>')
        lines.append('<ul>')
        for s in sorted(roster, key=lambda x: x['sid']):
            if s['cls'] != cls:
                continue
            r = by_sid.get(s['sid'], {})
            link, status = r.get('link'), r.get('status')
            label = f"[{s['sid']}]{s['name']}"
            if status == 'ok' and link:
                lines.append(f'  <li><a href="{quote(link)}">{label}</a></li>')
            elif status == 'external' and link:
                lines.append(f'  <li><a href="{link}">{label}（外部站点）</a></li>')
            # clone_fail / no_index / nosubmit 不上目录页，见 report.md
        lines.append('</ul>')
    lines += ['<h2>示例站点</h2>', '<ul>',
              '  <li><a href="JDEXAMPLE/zhangshan1896110515/index.html">示例：JDEXAMPLE / zhangshan1896110515（DIY半导体设备）</a></li>',
              '  <li><a href="COMEXAMPLE/zhangshan1896120515/index.html">示例：COMEXAMPLE / zhangshan1896120515（造你所想）</a></li>',
              '</ul>', '</body>', '</html>']
    (ROOT / 'index.html').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def write_report(roster, results):
    by_sid = {r['sid']: r for r in results}
    lines = ['# 学生提交情况报告', '', f'生成时间：由 tools/sync_students.py 自动生成', '']
    for status, title in [('clone_fail', '克隆失败（链接无效或仓库不存在）'),
                          ('no_index', '仓库中未找到 index.html'),
                          ('copy_fail', '拷贝失败'),
                          ('external', '仅有外部站点链接（未克隆）'),
                          ('nosubmit', '未提交 Git 链接')]:
        items = [r for r in results if r['status'] == status]
        lines.append(f'## {title}（{len(items)} 人）')
        lines.append('')
        for r in items:
            extra = f" — {r['msg']}" if r['msg'] else ''
            lines.append(f"- {r['name']} {r['sid']}（{r['cls']}）{extra}")
        lines.append('')
    lines.append('## 已同步成功（进入目录页）')
    lines.append('')
    for r in results:
        if r['status'] == 'ok':
            note = f" — {r['msg']}" if r['msg'] else ''
            lines.append(f"- {r['name']} {r['sid']}（{r['cls']}）-> {r['link']}{note}")
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--only', help='只处理指定学号')
    ap.add_argument('--no-pull', action='store_true', help='已缓存的仓库不更新')
    args = ap.parse_args()

    roster = json.loads(ROSTER.read_text(encoding='utf-8'))
    run_set = roster
    if args.only:
        run_set = [s for s in roster if s['sid'] == args.only]
    todo = [s for s in run_set if s['url_kind'] == 'git']
    print(f'待克隆/同步: {len(todo)} 个仓库')

    results = []
    with ThreadPoolExecutor(max_workers=4) as ex:
        futs = {ex.submit(sync_one, s, not args.no_pull): s for s in run_set}
        done = 0
        for f in as_completed(futs):
            s = futs[f]
            try:
                r = f.result()
            except Exception as e:
                r = {'sid': s['sid'], 'name': s['name'], 'cls': s['cls'], 'dir': None,
                     'link': None, 'status': 'copy_fail', 'msg': str(e)}
            results.append(r)
            done += 1
            flag = {'ok': '+', 'clone_fail': '!', 'no_index': '?', 'external': '~',
                    'nosubmit': '-', 'copy_fail': '!'}.get(r['status'], '?')
            print(f'[{done}/{len(roster)}] {flag} {r["name"]} {r["sid"]} {r["status"]} {r["msg"]}')

    # 合并进持久化结果（支持 --only 增量运行），并保持花名册顺序
    merged = {r['sid']: r for r in results}
    if RESULTS.exists():
        for r in json.loads(RESULTS.read_text(encoding='utf-8')):
            if r['sid'] not in merged:
                merged[r['sid']] = r
    all_results = list(merged.values())
    order = {s['sid']: i for i, s in enumerate(roster)}
    all_results.sort(key=lambda r: order.get(r['sid'], 9999))
    RESULTS.parent.mkdir(exist_ok=True)
    RESULTS.write_text(json.dumps(all_results, ensure_ascii=False, indent=2), encoding='utf-8')

    # 目录页/报告始终基于完整花名册生成
    write_index(roster, all_results)
    write_report(roster, all_results)

    counts = {}
    for r in results:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    print('汇总:', counts)
    print('已生成 index.html 与 report.md')


if __name__ == '__main__':
    sys.exit(main())
