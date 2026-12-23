# -*- coding: utf-8 -*-
"""解析《2026秋从代码到实物Git仓库链接.xlsx》 -> data/roster.json"""
import json
import re
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path
from pypinyin import pinyin, Style

ROOT = Path(__file__).resolve().parent.parent
XLSX = ROOT / '2026秋从代码到实物Git仓库链接.xlsx'
OUT = ROOT / 'data' / 'roster.json'

NS = '{http://schemas.openxmlformats.org/spreadsheetml/2006/main}'
GROUPS = {'交通天下': 'COM2026', '通识选修': 'COM2026', '软件班': 'COM2026', '半导体': 'JD2026', '集成': 'JD2026'}
COURSE = {'COM2026': '从代码到实物：造你所想', 'JD2026': '从代码到实物：DIY半导体设备'}


def read_sheet():
    z = zipfile.ZipFile(XLSX)
    shared = []
    if 'xl/sharedStrings.xml' in z.namelist():
        root = ET.fromstring(z.read('xl/sharedStrings.xml'))
        for si in root.findall(f'{NS}si'):
            shared.append(''.join(t.text or '' for t in si.iter(f'{NS}t')))

    def col_row(ref):
        col = ''.join(c for c in ref if c.isalpha())
        row = int(''.join(c for c in ref if c.isdigit()))
        n = 0
        for c in col:
            n = n * 26 + (ord(c.upper()) - 64)
        return n, row

    root = ET.fromstring(z.read('xl/worksheets/sheet1.xml'))
    rows = {}
    for c in root.iter(f'{NS}c'):
        ref = c.get('r')
        if not ref:
            continue
        col, row = col_row(ref)
        t, v = c.get('t'), c.find(f'{NS}v')
        if t == 's' and v is not None:
            val = shared[int(v.text)]
        elif t == 'inlineStr':
            val = ''.join(x.text or '' for x in c.iter(f'{NS}t'))
        else:
            val = v.text if v is not None else ''
        rows.setdefault(row, {})[col] = (val or '').strip()
    return rows


def name_to_pinyin(name: str) -> str:
    # 只保留汉字/字母参与转拼音，去掉·等分隔符
    chars = re.sub(r'[^一-鿿A-Za-z0-9]', '', name)
    # 常见姓氏的读音修正（pypinyin 默认按常用字读音，如“曾”会拼成 ceng）
    SURNAME_FIX = {'曾': 'zeng', '解': 'xie', '仇': 'qiu', '单': 'shan', '朴': 'piao',
                   '区': 'ou', '查': 'zha', '乐': 'yue', '冼': 'xian', '佘': 'she',
                   '谌': 'chen', '任': 'ren', '尉': 'yu', '覃': 'qin', '翟': 'zhai'}
    # 个别姓名的特殊读音（整名覆盖）
    NAME_OVERRIDE = {'张长瑞': 'zhangchangrui'}
    if name in NAME_OVERRIDE:
        return NAME_OVERRIDE[name]
    parts = []
    for i, ch in enumerate(chars):
        if ch.isascii():
            parts.append(ch.lower())
        elif i == 0 and ch in SURNAME_FIX:
            parts.append(SURNAME_FIX[ch])
        else:
            parts.append(pinyin(ch, style=Style.NORMAL, errors=lambda xs: xs)[0][0])
    return ''.join(parts)


def norm_url(raw: str):
    """返回 (kind, url)。kind: 'git' | 'external' | None"""
    u = re.sub(r'[\s\u200b\u200c\u200d\ufeff]+', '', raw or '')
    if not u:
        return None, None
    if not re.match(r'^https?://', u):
        u = 'https://' + u
    m = re.match(r'^https?://([^/]+)(/.*)?$', u)
    host = (m.group(1) or '').lower()
    path = m.group(2) or ''

    if host in ('gitee.com', 'www.gitee.com', 'github.com', 'www.github.com', 'gitclone.com'):
        # 去掉 blob/tree/commit/分支 等深层路径、query、fragment
        path = re.split(r'/(?:blob|tree|commit|commits|src|raw|releases|edit)/', path)[0]
        path = path.split('?')[0].split('#')[0].rstrip('/')
        base = 'https://gitee.com' if 'gitee' in host else 'https://github.com'
        return 'git', base + path + ('' if path.endswith('.git') else '.git')

    if host.endswith('.github.io'):
        user = host.split('.')[0]
        seg = path.strip('/').split('/')[0] if path.strip('/') else ''
        if seg:
            return 'git', f'https://github.com/{user}/{seg}.git'
        return 'external', u.split('?')[0].rstrip('/')

    return 'external', u.split('#')[0]


def main():
    rows = read_sheet()
    roster = []
    for r in sorted(rows):
        cells = rows[r]
        sid, name, cls = cells.get(2, ''), cells.get(3, ''), cells.get(4, '')
        raw_url, note = cells.get(5, ''), cells.get(8, '')
        if cls not in GROUPS or not sid.isdigit() or not name:
            continue  # 表头行、空行
        kind, url = norm_url(raw_url)
        roster.append({
            'order': len(roster) + 1,
            'sid': sid,
            'name': name,
            'pinyin': name_to_pinyin(name),
            'cls': cls,
            'group': GROUPS[cls],
            'course': COURSE[GROUPS[cls]],
            'url_raw': raw_url,
            'url_kind': kind,       # 'git' / 'external' / None(未提交)
            'url': url,
            'note': note,
        })
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(json.dumps(roster, ensure_ascii=False, indent=2), encoding='utf-8')
    n_git = sum(1 for s in roster if s['url_kind'] == 'git')
    n_ext = sum(1 for s in roster if s['url_kind'] == 'external')
    print(f'共 {len(roster)} 人: git {n_git}, 仅外部链接 {n_ext}, 未提交 {len(roster) - n_git - n_ext}')
    print(f'-> {OUT}')


if __name__ == '__main__':
    main()
