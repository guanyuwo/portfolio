# -*- coding: utf-8 -*-
"""从四个技能的真实产出目录抽取数据，生成 data/workbench-data.js（供 index.html 离线使用）。

四个数据源：
  1. faculty-match        -> 导师汇总 xlsx + 导师联系材料 docx
  2. faculty-outreach-mailer -> manifest.json + progress.jsonl
  3. pre-recommendation-deadline-tracker -> 2026预推免报名截止时间汇总.xlsx
  4. graduate-application-autofill -> registry.json / profile.json / schools/*/school.json

运行：python tools/build_data.py
"""
import glob
import hashlib
import json
import os
import re
import sys
from datetime import datetime, timedelta

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xlsx_lite import read_xlsx  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG_PATH = os.path.join(ROOT, 'config.json')


def load_config():
    """读取工作台配置；路径可由用户按人/按机器覆盖。"""
    if os.path.exists(CONFIG_PATH):
        try:
            return json.load(open(CONFIG_PATH, encoding='utf-8'))
        except Exception as exc:
            print('  ! config.json 读取失败，使用默认路径：', exc)
    return {}


CFG = load_config()
P = CFG.get('paths', {})
PERSONAL = P.get('personalRoot', '')
APP_ROOT = P.get('appRoot', '')
OUTREACH_ROOT = P.get('outreachRoot', '')
DEADLINE_XLSX = P.get('deadlineXlsx', '')
NOW = datetime.now()

# 简历：以技能持久登记（state.json）为准，未登记时回退到用户指定的一份。
RESUME_DIR = P.get('resumeRoot') or os.path.join(PERSONAL, '简历')
V1_RESUME_NAME = '新郭轶文五专业课.pdf'
SKILL_STATE = os.path.expanduser('~/.codex/faculty-match-data/state.json')
DATE_RE = re.compile(r'(20\d{2})[-_/.](\d{1,2})[-_/.](\d{1,2})')
CN_NUM = {'一': 1, '二': 2, '三': 3, '四': 4, '五': 5, '六': 6, '七': 7, '八': 8, '九': 9, '十': 10}


# ---------------------------------------------------------------- 工具

def norm(s):
    return re.sub(r'\s+', ' ', str(s or '')).strip()


def sha8(path):
    """短哈希，用于区分简历/材料版本；读不到时返回空串。"""
    try:
        if os.path.getsize(path) > 20 * 1024 * 1024:
            return ''
        h = hashlib.sha256()
        with open(path, 'rb') as fh:
            for chunk in iter(lambda: fh.read(1 << 20), b''):
                h.update(chunk)
        return h.hexdigest()[:8]
    except Exception:
        return ''


def resume_version_of(text):
    """从路径/文件名识别「第N版简历」；识别不到返回空串（历史未标注）。"""
    m = re.search(r'第\s*([0-9一二三四五六七八九十]+)\s*版简历', str(text or ''))
    if not m:
        return ''
    raw = m.group(1)
    if raw.isdigit():
        return 'V' + raw
    return 'V' + str(CN_NUM.get(raw[0], raw))


def has_date(text):
    return bool(DATE_RE.search(str(text or '')))


def list_files(folder):
    try:
        return [f for f in os.listdir(folder) if os.path.isfile(os.path.join(folder, f)) and not f.startswith('~$')]
    except Exception:
        return []


def excel_date(v):
    """Excel 序列号 / 文本日期 -> 'YYYY-MM-DD HH:MM' 或 ''。"""
    if v in (None, ''):
        return ''
    s = str(v).strip()
    if re.fullmatch(r'\d+(\.\d+)?', s):
        f = float(s)
        if f < 20000:  # 不是日期序列
            return ''
        dt = datetime(1899, 12, 30) + timedelta(days=f)
        return dt.strftime('%Y-%m-%d %H:%M') if dt.hour or dt.minute else dt.strftime('%Y-%m-%d')
    m = re.match(r'(\d{4})[-/.年](\d{1,2})[-/.月](\d{1,2})', s)
    if m:
        return '%s-%02d-%02d' % (m.group(1), int(m.group(2)), int(m.group(3)))
    return s[:24]


def find_header(rows, must='姓名', scan=15):
    for i, r in enumerate(rows[:scan]):
        cells = [norm(c) for c in r]
        if must in cells:
            return i, cells
    return None, None


def col_map(header, rules):
    """rules: {目标键: [可选列名片段...]}，按顺序优先精确匹配。"""
    out = {}
    for key, names in rules.items():
        for name in names:
            for i, h in enumerate(header):
                if h == name:
                    out[key] = i
                    break
            if key in out:
                break
        if key not in out:
            for name in names:
                for i, h in enumerate(header):
                    if name and name in h:
                        out[key] = i
                        break
                if key in out:
                    break
    return out


def pick(row, idx):
    if idx is None or idx >= len(row):
        return ''
    return norm(row[idx])


# ---------------------------------------------------------------- 1. 导师匹配

FAC_RULES = {
    'name': ['姓名'],
    'email': ['个人邮箱', '邮箱'],
    'email_status': ['邮箱状态'],
    'unit': ['学院/单位', '学院系所', '学院'],
    'sub': ['系所/类别', '系所/研究所', '二级单位', '系所'],
    'title': ['职称', '身份/资格', '指导/招生资格'],
    'direction': ['官网研究方向', '官网方向', '研究方向'],
    'marker': ['重点标记', '联系提醒'],
    'fit': ['方向匹配'],
    'rfit': ['简历匹配'],
    'link': ['官网来源', '个人官网来源', '联系信息官网来源', '个人主页'],
    'date': ['核验日期'],
}


def school_of(fname):
    base = os.path.basename(fname)
    s = base.split('_')[0]
    return s or '未命名'


def folder_hint(path):
    """从历史文件夹名推断发送状态（仅作线索，非发送证据）。"""
    name = os.path.basename(path)
    if '没有发' in name or '没发' in name:
        return '未发送'
    if '只发送了' in name:
        return '部分发送'
    if '已经发' in name or '发送了' in name or '发送部分' in name or '发送重点' in name:
        return '部分发送'
    return ''


def scope_of(fname, folder):
    base = os.path.splitext(os.path.basename(fname))[0]
    scope = base
    for p in (school_of(fname), '导师汇总', '阶段汇总', '第1版简历'):
        scope = scope.replace(p, '')
    scope = re.sub(r'_+', ' ', scope).strip(' _0123456789-')
    scope = re.sub(r'\d{4}-\d{2}-\d{2}', '', scope).strip(' _')
    if not scope:
        scope = os.path.basename(folder)
    return scope


SUMMARY_DIR = 'zz_总体汇总'
VER_DIR_RE = re.compile(r'第\s*[0-9一二三四五六七八九十]+\s*版简历')


def contract_path(path):
    """按 resume-and-storage.md 反推契约层级：根目录/第N版简历/大学名称/学院名称/文件。

    返回 versionDir（第N版简历，未遵循时为空）、schoolDir、unitDir、isSummary。
    学院目录与 zz_总体汇总 并列；汇总目录内不再按学院分文件夹。
    """
    parts = os.path.abspath(path).replace('\\', '/').split('/')
    out = {'versionDir': '', 'schoolDir': '', 'unitDir': '', 'isSummary': False, 'layers': 0}
    vi = -1
    for i, seg in enumerate(parts):
        if VER_DIR_RE.fullmatch(seg.strip()):
            vi = i
    if vi < 0:
        return out
    out['versionDir'] = parts[vi].strip()
    # 文件本身是最后一段，其上是学院、大学
    if vi + 3 <= len(parts) - 1:
        out['schoolDir'] = parts[vi + 1].strip()
        out['unitDir'] = parts[vi + 2].strip()
        out['layers'] = 3
    elif vi + 2 <= len(parts) - 1:
        out['schoolDir'] = parts[vi + 1].strip()
        out['layers'] = 2
    out['isSummary'] = out['unitDir'] == SUMMARY_DIR
    return out


def school_dir_ok(school, school_dir):
    """大学目录应只用官方校名：允许全称一致或互为前缀，不接受口语目录名。"""
    if not school_dir:
        return False
    a, b = norm(school), norm(school_dir)
    if not a or not b:
        return False
    if a == b:
        return True
    return a.startswith(b) or b.startswith(a)


def unit_dir_ok(school, unit_dir):
    """学院目录应只用学院名，不能等于校名、不能是口语描述。"""
    if not unit_dir:
        return False
    if unit_dir == SUMMARY_DIR:
        return True
    if school_dir_ok(school, unit_dir):
        return False
    return not re.search(r'(发送|没发|没有发|汇总$|导师材料$|材料$)', unit_dir)


def load_faculty():
    files = [f for f in glob.glob(PERSONAL + '/**/*导师汇总*.xlsx', recursive=True) if '~$' not in f]
    packages = []
    for f in files:
        try:
            book = read_xlsx(f, max_rows=9000)
        except Exception as exc:
            print('  ! 读取失败', f, exc)
            continue
        rows, header = [], None
        for sheet_rows in book.values():
            hi, hcells = find_header(sheet_rows)
            if hi is not None and hcells:
                rows, header = sheet_rows[hi + 1:], hcells
                break
        if header is None:
            print('  ! 未找到表头', f)
            continue
        cm = col_map(header, FAC_RULES)
        people, seen = [], set()
        for r in rows:
            name = pick(r, cm.get('name'))
            if not name or len(name) > 24:
                continue
            unit = pick(r, cm.get('unit')) or pick(r, cm.get('sub'))
            key = (name, unit)
            if key in seen:
                continue
            seen.add(key)
            email = pick(r, cm.get('email'))
            if email and '@' not in email:
                email = ''
            marker = pick(r, cm.get('marker'))
            people.append({
                'n': name,
                'u': unit,
                's': pick(r, cm.get('sub')),
                't': pick(r, cm.get('title')) or '未注明',
                'e': email,
                'es': pick(r, cm.get('email_status')),
                'd': pick(r, cm.get('direction'))[:120],
                'k': 1 if '重点联系' in marker or '重点' in marker else 0,
                'f': pick(r, cm.get('fit')),
                'r': pick(r, cm.get('rfit')),
                'l': pick(r, cm.get('link')),
                'dt': excel_date(pick(r, cm.get('date'))),
            })
        folder = os.path.dirname(f)
        stem = os.path.splitext(os.path.basename(f))[0]
        school = school_of(f)
        ver = resume_version_of(f)
        cand = [os.path.join(folder, stem.replace('导师汇总', '导师联系材料') + '.docx')]
        for name in list_files(folder):
            low = name.lower()
            if not low.endswith('.docx') or '导师联系材料' not in name:
                continue
            if school and not name.startswith(school[:4]):
                continue
            if ver and ver != resume_version_of(name) and ver not in name:
                continue
            cand.append(os.path.join(folder, name))
        docx = next((x for x in cand if os.path.exists(x)), '')
        dir_files = list_files(folder)
        cp = contract_path(f)
        packages.append({
            'school': school,
            'scope': scope_of(f, folder),
            'dir': folder,
            'xlsx': f,
            'docx': docx,
            'people': people,
            'count': len(people),
            'key': sum(p['k'] for p in people),
            'mail': sum(1 for p in people if p['e']),
            'mtime': os.path.getmtime(f),
            'mtimeStr': datetime.fromtimestamp(os.path.getmtime(f)).strftime('%Y-%m-%d'),
            'label': os.path.basename(folder),
            'hint': folder_hint(folder),
            'docxOnly': 0,
            'resume': ver or '未标注',
            'resumeVersion': ver,
            'layer': cp,
            'dirFiles': [{'name': n, 'kb': round(os.path.getsize(os.path.join(folder, n)) / 1024.0)} for n in dir_files],
            'contract': {
                'versionLayer': bool(cp['versionDir']),
                'schoolLayer': school_dir_ok(school, cp['schoolDir']),
                'unitLayer': unit_dir_ok(school, cp['unitDir']),
                'dateInName': has_date(stem) and (has_date(os.path.basename(docx)) if docx else False),
                'rangeInName': stem.count('_') >= 2,
                'paired': bool(docx),
                'noPdf': not any(n.lower().endswith('.pdf') for n in dir_files),
                'resumeTagged': bool(ver),
            },
        })

    # 同一学校只保留最完整的一份，其余记为旧版/子集
    by_school = {}
    for p in packages:
        by_school.setdefault(p['school'], []).append(p)
    def in_tree(p):
        cp = p.get('layer') or {}
        return 1 if (cp.get('versionDir') and cp.get('unitDir')) else 0

    out = []
    for school, group in by_school.items():
        # 已按新契约归档的包优先作为该校主包，其次才是人数与时间
        group.sort(key=lambda x: (in_tree(x), x['count'], x['mtime']), reverse=True)
        main = group[0]
        main['alternates'] = [
            {'scope': g['scope'], 'xlsx': g['xlsx'], 'count': g['count'], 'mail': g['mail'],
             'key': g['key'], 'dir': g['dir'], 'label': g['label'], 'docx': g['docx']}
            for g in group[1:]
        ]
        out.append(main)

    # 只有 Word 材料、没有汇总表的院校，单独列出（不虚构人数）
    known = sorted({p['school'] for p in out}, key=len, reverse=True)

    def base_school(s):
        for k in known:
            if s.startswith(k):
                return k
        i = s.find('大学')
        if i > 0:
            return s[:i + 2]
        return s

    docxs = [f for f in glob.glob(PERSONAL + '/**/*导师联系材料*.docx', recursive=True) if '~$' not in f]
    idx = {}
    for f in docxs:
        idx.setdefault(base_school(school_of(f)), []).append(f)
    for sch, files in idx.items():
        # 已归入新契约目录的 Word 优先，避免同名的旧副本抢成主文件
        files.sort(key=lambda f: (1 if contract_path(f)['versionDir'] else 0,
                                  os.path.getmtime(f)), reverse=True)
        pkg = next((p for p in out if p['school'] == sch), None)
        if pkg:
            if not pkg['docx']:
                pkg['docx'] = files[0]
            pkg['docxCount'] = len(files)
        else:
            out.append({
                'school': sch,
                'scope': '',
                'dir': os.path.dirname(files[0]),
                'xlsx': '',
                'docx': files[0],
                'docxCount': len(files),
                'people': [],
                'count': 0,
                'key': 0,
                'mail': 0,
                'mtime': os.path.getmtime(files[0]),
                'label': os.path.basename(os.path.dirname(files[0])),
                'hint': folder_hint(os.path.dirname(files[0])),
                'docxOnly': 1,
                'alternates': [],
            })
            d0 = os.path.dirname(files[0])
            d0_files = list_files(d0)
            cp0 = contract_path(files[0])
            packages.append({
                'school': sch, 'scope': '', 'dir': d0, 'xlsx': '', 'docx': files[0],
                'people': [], 'count': 0, 'key': 0, 'mail': 0,
                'mtime': os.path.getmtime(files[0]),
                'mtimeStr': datetime.fromtimestamp(os.path.getmtime(files[0])).strftime('%Y-%m-%d'),
                'label': os.path.basename(d0), 'hint': folder_hint(d0), 'docxOnly': 1,
                'resume': resume_version_of(files[0]) or '未标注',
                'resumeVersion': resume_version_of(files[0]),
                'layer': cp0,
                'dirFiles': [{'name': n, 'kb': round(os.path.getsize(os.path.join(d0, n)) / 1024.0)} for n in d0_files],
                'contract': {
                    'versionLayer': bool(cp0['versionDir']),
                    'schoolLayer': school_dir_ok(sch, cp0['schoolDir']),
                    'unitLayer': unit_dir_ok(sch, cp0['unitDir']),
                    'dateInName': has_date(os.path.basename(files[0])),
                    'rangeInName': os.path.basename(files[0]).count('_') >= 2,
                    'paired': False,
                    'noPdf': not any(n.lower().endswith('.pdf') for n in d0_files),
                    'resumeTagged': bool(resume_version_of(files[0])),
                },
            })
            print('  · 仅 Word：%s（%d 份材料）' % (sch, len(files)))

    # 已按新契约归档、但只有 Word 的学院目录，也要在树里出现
    seen_docx = {os.path.basename(p['docx']) for p in packages if p.get('docx')}
    for f in docxs:
        cp = contract_path(f)
        if not (cp['versionDir'] and cp['unitDir']):
            continue
        base = os.path.basename(f)
        if base in seen_docx:
            continue
        seen_docx.add(base)
        d = os.path.dirname(f)
        d_files = list_files(d)
        sch = cp['schoolDir']
        packages.append({
            'school': sch, 'scope': cp['unitDir'], 'dir': d, 'xlsx': '', 'docx': f,
            'people': [], 'count': 0, 'key': 0, 'mail': 0,
            'mtime': os.path.getmtime(f),
            'mtimeStr': datetime.fromtimestamp(os.path.getmtime(f)).strftime('%Y-%m-%d'),
            'label': os.path.basename(d), 'hint': folder_hint(d), 'docxOnly': 1,
            'resume': resume_version_of(f) or '未标注',
            'resumeVersion': resume_version_of(f),
            'layer': cp,
            'dirFiles': [{'name': n, 'kb': round(os.path.getsize(os.path.join(d, n)) / 1024.0)} for n in d_files],
            'contract': {
                'versionLayer': True,
                'schoolLayer': school_dir_ok(sch, cp['schoolDir']),
                'unitLayer': unit_dir_ok(sch, cp['unitDir']),
                'dateInName': has_date(base),
                'rangeInName': base.count('_') >= 2,
                'paired': False,
                'noPdf': not any(n.lower().endswith('.pdf') for n in d_files),
                'resumeTagged': bool(resume_version_of(f)),
            },
        })

    for p in out:
        p.setdefault('docxCount', 1 if p['docx'] else 0)

    # 目录内是否只有一所学校（旧口径，保留展示，不再计入契约分）
    dir_schools = {}
    for p in packages:
        dir_schools.setdefault(p['dir'], set()).add(p['school'])
    score_keys = ('versionLayer', 'schoolLayer', 'unitLayer', 'dateInName', 'resumeTagged', 'paired', 'noPdf')
    for p in packages:
        p['contract']['oneSchoolPerDir'] = len(dir_schools.get(p['dir'], ())) <= 1
        c = p['contract']
        c['pass'] = sum(1 for k in score_keys if c.get(k))
        c['total'] = len(score_keys)

    # 契约树：根目录/第N版简历/大学名称/学院名称 + 每校 zz_总体汇总
    tree = {}
    legacy = []
    for p in packages:
        cp = p.get('layer') or {}
        if not cp.get('versionDir') or not cp.get('unitDir'):
            legacy.append(p)
            continue
        node = tree.setdefault(cp['versionDir'], {}).setdefault(
            cp['schoolDir'], {'units': {}, 'summary': None})
        item = {
            'unit': cp['unitDir'], 'isSummary': cp['isSummary'],
            'files': [x['name'] for x in p['dirFiles']],
            'xlsx': p['xlsx'], 'docx': p['docx'],
            'count': p['count'], 'key': p['key'], 'mail': p['mail'],
            'pass': p['contract']['pass'], 'total': p['contract']['total'],
        }
        if cp['isSummary']:
            node['summary'] = item
        else:
            node['units'][cp['unitDir']] = item

    tree_out = []
    tree_names = set()
    for p in packages:
        cp = p.get('layer') or {}
        if cp.get('versionDir') and cp.get('unitDir'):
            for k in ('xlsx', 'docx'):
                if p.get(k):
                    tree_names.add(os.path.basename(p[k]))
    for ver_dir in sorted(tree):
        schools = []
        for sdir in sorted(tree[ver_dir]):
            node = tree[ver_dir][sdir]
            units = [node['units'][k] for k in sorted(node['units'])]
            summary = node['summary']
            schools.append({
                'school': sdir, 'dir': sdir, 'units': units,
                'unitCount': len(units),
                'people': sum(u['count'] for u in units),
                'key': sum(u['key'] for u in units),
                'mail': sum(u['mail'] for u in units),
                'summary': summary,
                'summaryMissing': summary is None,
                'summaryCount': (summary or {}).get('count', 0),
                'summaryGap': max(0, sum(u['count'] for u in units) - (summary or {}).get('count', 0)) if summary else sum(u['count'] for u in units),
            })
        tree_out.append({'version': ver_dir, 'schools': schools})

    versions = sorted({p['resume'] for p in packages}, key=lambda v: (v == '未标注', v))
    schools = sorted({p['school'] for p in packages})
    matrix = []
    for sch in schools:
        cells = {}
        for ver in versions:
            group = [p for p in packages if p['school'] == sch and p['resume'] == ver]
            if not group:
                continue
            group.sort(key=lambda x: (x['count'], x['mtime']), reverse=True)
            g = group[0]
            cells[ver] = {
                'count': g['count'], 'key': g['key'], 'mail': g['mail'],
                'date': g['mtimeStr'], 'dir': g['dir'], 'xlsx': g['xlsx'],
                'pass': g['contract']['pass'], 'total': g['contract']['total'],
                'scope': g['scope'],
            }
        matrix.append({'school': sch, 'cells': cells, 'missing': [v for v in versions if v not in cells]})

    extras = {
        'versions': versions,
        'matrix': matrix,
        'all': [{
            'school': p['school'], 'scope': p['scope'], 'dir': p['dir'],
            'xlsx': p['xlsx'], 'docx': p['docx'], 'count': p['count'],
            'key': p['key'], 'mail': p['mail'], 'resume': p['resume'],
            'mtimeStr': p['mtimeStr'], 'contract': p['contract'],
            'dirFiles': p['dirFiles'], 'hint': p['hint'],
        } for p in sorted(packages, key=lambda x: (x['school'], x['resume']))],
        'roots': sorted({os.path.relpath(p['dir'], PERSONAL) for p in packages}),
        'compliant': sum(1 for p in packages
                         if p['contract']['pass'] == p['contract']['total']),
        'packages': len(packages),
        'tree': tree_out,
        # 已归档进新契约的文件不再重复列入“待迁移”，只留真正没搬的旧包
        'legacy': [{
            'school': p['school'], 'dir': p['dir'], 'label': p['label'],
            'xlsx': p['xlsx'], 'docx': p['docx'], 'count': p['count'],
            'resume': p['resume'],
        } for p in sorted(legacy, key=lambda x: (x['school'], x['dir']))
            if os.path.basename(p['xlsx']) not in tree_names
            and os.path.basename(p['docx'] or '') not in tree_names],
    }

    out.sort(key=lambda x: (-x['count'], x['school']))
    total_people = sum(p['count'] for p in out)
    print('  导师包 %d 个（全部 %d 个），教师 %d 人，目录合规 %d/%d'
          % (len(out), len(packages), total_people, extras['compliant'], len(packages)))
    return out, total_people, extras


# ---------------------------------------------------------------- 1b. 简历版本

def load_skill_state():
    """读取技能持久登记 state.json：当前简历版本、输出根、目录布局、遗留导入队列。

    工作台以登记为准，避免自己维护一套会跟技能漂移的版本号。
    """
    out = {'ok': False, 'path': SKILL_STATE, 'outputRoot': '', 'layout': '',
           'currentVersion': 0, 'resumeFile': '', 'resumeSha': '',
           'resumeStored': '', 'legacyQueue': 0, 'summaryFolder': ''}
    if not os.path.isfile(SKILL_STATE):
        return out
    try:
        d = json.load(open(SKILL_STATE, encoding='utf-8'))
    except Exception as exc:
        print('  ! state.json 读取失败', exc)
        return out
    out['ok'] = True
    out['outputRoot'] = str(d.get('output_root') or '')
    out['layout'] = str(d.get('storage_layout') or '')
    out['summaryFolder'] = str(d.get('school_summary_folder') or '')
    cur = d.get('current_resume_version') or 0
    out['currentVersion'] = cur
    for r in d.get('resumes') or []:
        if r.get('version') == cur:
            src = str(r.get('original_path') or r.get('stored_path') or '')
            out['resumeFile'] = os.path.basename(src.replace('\\', '/'))
            out['resumeStored'] = str(r.get('stored_path') or '')
            out['resumeSha'] = str(r.get('sha256') or '')[:8]
    out['legacyQueue'] = len([x for x in (d.get('legacy_import_queue') or [])
                              if str(x.get('kind')) != 'directory'])
    return out


def load_resumes(state=None):
    """登记简历文件。V1 以技能登记为准；其余只登记、不擅自编号。"""
    st = state or load_skill_state()
    v1_name = st.get('resumeFile') or V1_RESUME_NAME
    items = []
    v1 = os.path.join(RESUME_DIR, v1_name)
    seen = set()

    def add(path, label, note=''):
        real = os.path.abspath(path)
        if real in seen or not os.path.isfile(real):
            return
        seen.add(real)
        items.append({
            'label': label,
            'file': os.path.basename(real),
            'path': real,
            'sha8': sha8(real),
            'kb': round(os.path.getsize(real) / 1024.0),
            'date': datetime.fromtimestamp(os.path.getmtime(real)).strftime('%Y-%m-%d'),
            'v1': real == os.path.abspath(v1),
            'note': note,
        })

    v1_tag = 'V%d · 技能登记在册' % st['currentVersion'] if st.get('currentVersion') else 'V1 · 用户指定'
    if os.path.isfile(v1):
        add(v1, v1_tag, '技能 state.json 登记的当前版本' if st.get('ok') else '用户指定第一版')
    elif st.get('resumeStored') and os.path.isfile(st['resumeStored']):
        add(st['resumeStored'], v1_tag, '原件目录已没有，取登记里保存的副本')
    for name in sorted(os.listdir(RESUME_DIR)) if os.path.isdir(RESUME_DIR) else []:
        p = os.path.join(RESUME_DIR, name)
        if name in ('学长', '老师', '参考') or name.startswith('照片'):
            continue
        if os.path.isdir(p):
            pdfs = [f for f in list_files(p) if f.lower().endswith('.pdf')]
            if pdfs:
                add(os.path.join(p, pdfs[0]), name, '版本目录')
        elif name.lower().endswith(('.pdf', '.docx')) and not name.startswith('照片'):
            add(p, name, '散放文件')
    items.sort(key=lambda x: (not x['v1'], x['date']), reverse=False)
    print('  简历版本 %d 份（V%d=%s）' % (len(items), st.get('currentVersion') or 1,
                                     v1_name))
    return items


# ---------------------------------------------------------------- 2. 导师联系

STATE_LABEL = {
    'smtp_accepted': 'SMTP 已接收',
    'sent': '已发送',
    'sending': '发送中/未落盘',
    'unknown': '结果未知',
    'failed': '失败',
    'skipped': '已跳过',
}


def load_outreach():
    batches = []
    if not os.path.isdir(os.path.join(OUTREACH_ROOT, 'batches')):
        return {'sender': '', 'batches': []}
    for name in sorted(os.listdir(os.path.join(OUTREACH_ROOT, 'batches'))):
        d = os.path.join(OUTREACH_ROOT, 'batches', name)
        mp = os.path.join(d, 'manifest.json')
        if not os.path.exists(mp):
            continue
        m = json.load(open(mp, encoding='utf-8'))
        prog = []
        pp = os.path.join(d, 'progress.jsonl')
        if os.path.exists(pp):
            for line in open(pp, encoding='utf-8'):
                line = line.strip()
                if line:
                    try:
                        prog.append(json.loads(line))
                    except Exception:
                        pass
        final = {}
        for ev in prog:
            k = str(ev.get('number'))
            cur = final.get(k)
            # 后写覆盖，但 unknown/failed 一旦出现不被早期 sending 覆盖
            if cur in ('unknown', 'failed') and ev.get('status') == 'sending':
                continue
            final[k] = ev.get('status')
        recs = []
        for r in m.get('records', []):
            no = str(r.get('number'))
            recs.append({
                'no': no,
                'name': r.get('name', ''),
                'email': r.get('email', ''),
                'unit': r.get('unit', ''),
                'state': final.get(no, 'pending'),
                'time': '',
            })
        for ev in prog:
            for r in recs:
                if r['no'] == str(ev.get('number')) and ev.get('status') in ('smtp_accepted', 'sent'):
                    r['time'] = (ev.get('recorded_at') or '')[:19].replace('T', ' ')
        counts = {}
        for r in recs:
            counts[r['state']] = counts.get(r['state'], 0) + 1
        pre_dir = os.path.join(d, 'prepared')
        prepared = len([x for x in list_files(pre_dir) if x.lower().endswith('.eml')]) if os.path.isdir(pre_dir) else 0
        batches.append({
            'id': name,
            'school': m.get('school', ''),
            'scope': m.get('scope', ''),
            'marker': m.get('marker', ''),
            'batchId': m.get('batch_id', ''),
            'total': m.get('selected_total') or len(recs),
            'sendable': m.get('sendable_total') or len(recs),
            'skipped': m.get('skipped_total', 0),
            'matchingTotal': m.get('matching_total', 0),
            'resend': bool(m.get('resend_authorized')),
            'sender': m.get('sender_account', ''),
            'subject': m.get('subject', ''),
            'attachment': os.path.basename(m.get('attachment', '')),
            'date': m.get('body_date', ''),
            'source': m.get('source_docx', ''),
            'counts': counts,
            'records': recs,
            'mtime': os.path.getmtime(mp),
            'lines': len(prog),
            'dir': d,
            'prepared': prepared,
            'files': list_files(d) + (['prepared/'] if os.path.isdir(pre_dir) else []),
            'contract': {
                'hasManifest': True,
                'hasProgress': os.path.exists(pp),
                'hasPrepared': prepared > 0,
                'senderAccount': bool(m.get('sender_account')),
                'attachmentSha': bool(m.get('attachment_sha256')),
                'immutableNote': '已有批次禁止覆盖，续发需新批次',
            },
        })
    batches.sort(key=lambda x: (-x['lines'], -x['mtime']))
    sender = ''
    sp = os.path.join(OUTREACH_ROOT, 'sender-state.json')
    if os.path.exists(sp):
        sender = json.load(open(sp, encoding='utf-8')).get('default_sender', '')
    print('  邮件批次 %d 个' % len(batches))
    return {'sender': sender, 'batches': batches}


# ---------------------------------------------------------------- 3. 截止时间

def load_deadlines():
    if not os.path.exists(DEADLINE_XLSX):
        return None
    book = read_xlsx(DEADLINE_XLSX, max_rows=6000)
    rows_out = []
    sheet = book.get('完整清单') or []
    if sheet:
        hi, h = find_header(sheet, '学校/单位')
        cm = col_map(h or [], {
            'school': ['学校/单位'], 'college': ['学院/研究所'], 'start': ['报名开始'],
            'end': ['报名截止'], 'status': ['截止状态'], 'tag': ['标签/批次'],
            'title': ['通知标题'], 'link': ['官方通知'], 'entry': ['报名入口'],
            'note': ['数据备注'], 'sid': ['站内编号'], 'key': ['来源记录键'],
        })
        for r in sheet[hi + 1:]:
            school = pick(r, cm.get('school'))
            if not school:
                continue
            end = excel_date(pick(r, cm.get('end')))
            rows_out.append({
                'school': school,
                'college': pick(r, cm.get('college')) or pick(r, cm.get('title')).replace('【%s】——' % school, ''),
                'start': excel_date(pick(r, cm.get('start'))),
                'end': end,
                'status': pick(r, cm.get('status')),
                'tag': pick(r, cm.get('tag')),
                'title': pick(r, cm.get('title')),
                'link': pick(r, cm.get('link')),
                'entry': pick(r, cm.get('entry')),
                'note': pick(r, cm.get('note')),
                'sid': pick(r, cm.get('sid')),
            })
    summary = []
    sh = book.get('学校汇总') or []
    if sh:
        hi, h = find_header(sh, '学校/单位')
        cm = col_map(h or [], {
            'school': ['学校/单位'], 'total': ['已发布条目'], 'open': ['未截止'],
            'earliest': ['最早未截止时间'], 'conclusion': ['结论'], 'note': ['备注'],
        })
        for r in sh[hi + 1:]:
            school = pick(r, cm.get('school'))
            if school:
                summary.append({
                    'school': school,
                    'total': pick(r, cm.get('total')) or '0',
                    'open': pick(r, cm.get('open')) or '0',
                    'earliest': excel_date(pick(r, cm.get('earliest'))),
                    'conclusion': pick(r, cm.get('conclusion')),
                    'note': pick(r, cm.get('note')),
                })
    stat_date = ''
    for r in (book.get('说明') or []):
        if r and norm(r[0]) == '统计日期' and len(r) > 1:
            stat_date = excel_date(r[1])
    outdir = os.path.dirname(DEADLINE_XLSX)
    siblings = [f for f in list_files(outdir) if f.lower().endswith('.xlsx') and not f.startswith('~$')]
    sheets = list(book.keys())
    need = {'学校汇总', '完整清单', '说明'}
    print('  截止清单 %d 条，学校 %d 所，统计日 %s，工作表 %d 张'
          % (len(rows_out), len(summary), stat_date, len(sheets)))
    return {
        'xlsx': DEADLINE_XLSX,
        'statDate': stat_date,
        'rows': rows_out,
        'summary': summary,
        'mtime': datetime.fromtimestamp(os.path.getmtime(DEADLINE_XLSX)).strftime('%Y-%m-%d %H:%M'),
        'dir': outdir,
        'sheets': sheets,
        'files': siblings,
        'contract': {
            'singleXlsx': len(siblings) <= 1,
            'sheets5': len(sheets) >= 5,
            'requiredSheets': need.issubset(set(sheets)),
            'statDateToday': stat_date == NOW.strftime('%Y-%m-%d'),
        },
    }


# ---------------------------------------------------------------- 4. 系统填报

def load_applications():
    reg = json.load(open(os.path.join(APP_ROOT, 'registry.json'), encoding='utf-8'))
    active = reg.get('active_person_id')
    people = []
    for pid, info in reg.get('people', {}).items():
        ppath = os.path.join(APP_ROOT, info['path'].replace('\\', '/'))
        prof = json.load(open(ppath, encoding='utf-8'))
        fields = prof.get('fields', {})
        filled = sum(1 for k, v in fields.items() if v.get('value') not in (None, '', []))
        confirmed = sum(1 for k, v in fields.items() if v.get('status') in ('confirmed', 'source_verified'))
        schools = []
        sdir = os.path.join(os.path.dirname(ppath), 'schools')
        for sid in sorted(os.listdir(sdir)) if os.path.isdir(sdir) else []:
            sp = os.path.join(sdir, sid, 'school.json')
            if not os.path.exists(sp):
                continue
            sj = json.load(open(sp, encoding='utf-8'))
            apps = []
            for aid, app in sj.get('applications', {}).items():
                rec = {}
                for r in app.get('records', []):
                    if r.get('application'):
                        rec = r['application']
                    rec_kind = r.get('kind')
                    rec_summary = r.get('summary', '')
                pend = [u for u in (rec.get('unresolved') or []) if u]
                apps.append({
                    'id': aid,
                    'college': rec.get('college', ''),
                    'major': rec.get('major', ''),
                    'degree': rec.get('degree') or '',
                    'status': rec.get('status_as_of_source') or rec_kind or '未知',
                    'web': rec.get('current_web_status') or 'not_checked',
                    'reg': rec.get('registration_number', ''),
                    'batch': rec.get('batch') or rec.get('special_plan') or '',
                    'summary': rec_summary[:160],
                    'pending': pend[:3],
                    'fields': len(rec.get('fields') or {}),
                    'records': len(app.get('records', [])),
                })
            atts = sj.get('attachments', [])
            sdir_s = os.path.join(sdir, sid)
            schools.append({
                'id': sid,
                'name': sj.get('name', sid),
                'apps': sorted(apps, key=lambda x: x['id']),
                'attachments': len(atts),
                'pendingReviews': len([u for u in sj.get('update_review', []) if u.get('status') == 'pending']),
                'dir': sdir_s,
                'contract': {
                    'schoolJson': True,
                    'recordMd': os.path.exists(os.path.join(sdir_s, '填写记录.md')),
                    'files': os.path.isdir(os.path.join(sdir_s, 'files')),
                    'history': os.path.isdir(os.path.join(sdir_s, 'history')),
                    'evidence': os.path.isdir(os.path.join(sdir_s, 'evidence')),
                },
            })
        pdir = os.path.dirname(ppath)
        mdir = os.path.join(pdir, 'materials')
        hash_dirs = [d for d in os.listdir(mdir) if os.path.isdir(os.path.join(mdir, d))] if os.path.isdir(mdir) else []
        people.append({
            'id': pid,
            'name': info.get('display_name', pid),
            'active': pid == active,
            'fieldsTotal': len(fields),
            'fieldsFilled': filled,
            'fieldsConfirmed': confirmed,
            'searchRoots': prof.get('search_roots') or [],
            'schools': schools,
            'dir': pdir,
            'tree': {
                'profile': True,
                'materialsIndex': os.path.exists(os.path.join(mdir, 'index.json')),
                'materialHashes': len(hash_dirs),
                'history': len(list_files(os.path.join(pdir, 'history'))) if os.path.isdir(os.path.join(pdir, 'history')) else 0,
                'latestMaterials': len(prof.get('latest_materials') or {}),
                'schools': len(schools),
            },
        })
    print('  申报档案 %d 人，%d 校' % (len(people), sum(len(p['schools']) for p in people)))
    return {'root': APP_ROOT, 'people': people, 'registry': os.path.join(APP_ROOT, 'registry.json')}


# ---------------------------------------------------------------- 5. 技能运行记录

def load_runs():
    """读取 data/skill-runs.jsonl（append-only），按时间倒序。"""
    path = os.path.join(ROOT, 'data', 'skill-runs.jsonl')
    out = []
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            line = line.strip()
            if line:
                try:
                    out.append(json.loads(line))
                except Exception:
                    pass
    out.sort(key=lambda x: x.get('at', ''), reverse=True)
    print('  技能运行记录 %d 条' % len(out))
    return out


# ---------------------------------------------------------------- 汇总

def main():
    print('抽取数据 ...')
    faculty, total_people, fac_extra = load_faculty()
    state = load_skill_state()
    resumes = load_resumes(state)
    outreach = load_outreach()
    deadlines = load_deadlines()
    applications = load_applications()
    runs = load_runs()

    sources = []
    for p in faculty:
        sources.append({'group': '导师匹配', 'path': p['xlsx'], 'kind': 'Excel'})
        if p['docx']:
            sources.append({'group': '导师匹配', 'path': p['docx'], 'kind': 'Word'})
    if deadlines:
        sources.append({'group': '截止追踪', 'path': deadlines['xlsx'], 'kind': 'Excel'})
    for b in outreach['batches']:
        sources.append({'group': '邮件批次', 'path': os.path.join(OUTREACH_ROOT, 'batches', b['id'], 'manifest.json'), 'kind': 'JSON'})
        sources.append({'group': '邮件批次', 'path': os.path.join(OUTREACH_ROOT, 'batches', b['id'], 'progress.jsonl'), 'kind': 'JSONL'})
    sources.append({'group': '系统填报', 'path': os.path.join(APP_ROOT, 'registry.json'), 'kind': 'JSON'})
    for p in applications['people']:
        sources.append({'group': '系统填报', 'path': os.path.join(APP_ROOT, 'people', p['id'], 'profile.json'), 'kind': 'JSON'})

    data = {
        'meta': {
            'builtAt': NOW.strftime('%Y-%m-%d %H:%M'),
            'today': NOW.strftime('%Y-%m-%d'),
            'person': next((p['name'] for p in applications['people'] if p['active']), ''),
            'facultyPeople': total_people,
            'facultyPackages': len(faculty),
            'facultyAll': fac_extra['packages'],
            'facultyCompliant': fac_extra['compliant'],
            'facultyLegacy': len(fac_extra['legacy']),
            'resumeV1': state.get('resumeFile') or V1_RESUME_NAME,
            'resumeSha': state.get('resumeSha', ''),
            'resumeVersion': state.get('currentVersion') or 0,
            'resumeCount': len(resumes),
            'outreachSender': outreach.get('sender', ''),
            'deadlineStatDate': (deadlines or {}).get('statDate', ''),
            'sources': sources,
        },
        'faculty': faculty,
        'facultyAll': fac_extra['all'],
        'facultyMatrix': {'versions': fac_extra['versions'], 'rows': fac_extra['matrix']},
        'facultyTree': {'versions': fac_extra['tree'], 'legacy': fac_extra['legacy']},
        'resumes': resumes,
        'outreach': outreach,
        'deadlines': deadlines,
        'applications': applications,
        'config': CFG,
        'runs': runs,
        'skillState': state,
    }
    out = os.path.join(ROOT, 'data', 'workbench-data.js')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    payload = json.dumps(data, ensure_ascii=False, separators=(',', ':'))
    with open(out, 'w', encoding='utf-8') as fh:
        fh.write('/* 由 tools/build_data.py 生成，请勿手工编辑。 */\n')
        fh.write('window.WB=' + payload + ';\n')
    print('输出 %s  %.1f KB' % (out, os.path.getsize(out) / 1024.0))


if __name__ == '__main__':
    main()
