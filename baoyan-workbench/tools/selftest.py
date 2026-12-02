# -*- coding: utf-8 -*-
"""保研工作台 · 安装自检。

只读检查为主；唯一写入是临时追加一条运行记录并立即还原，不污染真实记录。
用法：python tools/selftest.py
"""
import json
import os
import subprocess
import sys
import urllib.request

try:
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')
except Exception:
    pass

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, 'config.json')
DATA = os.path.join(ROOT, 'data', 'workbench-data.js')
LOG = os.path.join(ROOT, 'data', 'skill-runs.jsonl')
LIVE = os.path.join(ROOT, 'data', 'skill-live.jsonl')
REPORT = os.path.join(ROOT, '自检报告.txt')
SKILLS = [
    'faculty-match',
    'faculty-outreach-mailer',
    'graduate-application-autofill',
    'pre-recommendation-deadline-tracker',
]
PATH_KEYS = [
    ('personalRoot', '导师材料目录'),
    ('appRoot', '申报档案目录'),
    ('outreachRoot', '邮件数据目录'),
    ('deadlineXlsx', '截止工作簿'),
]
RESULT = []


def add(level, name, msg):
    RESULT.append((level, name, msg))
    print('[%s] %s: %s' % (level, name, msg))


def check_files():
    share = os.path.isdir(os.path.join(ROOT, 'skills'))
    need = ['index.html', 'server.py', 'config.json', 'assets/app.js', 'assets/app.css',
            'tools/build_data.py', 'tools/log_run.py', 'tools/xlsx_lite.py']
    if share:
        need += ['setup.py', 'install_skills.py']
    missing = [x for x in need if not os.path.exists(os.path.join(ROOT, x))]
    if missing:
        add('FAIL', '程序文件', '缺少: ' + ', '.join(missing))
    else:
        add('PASS', '程序文件', '主程序、配置与数据脚本齐全')

    bats = ['启动工作台.bat', '更新数据.bat', '自检.bat', '保存版本.bat']
    if share:
        bats += ['首次配置.bat', '安装技能.bat']
    bad = []
    for name in bats:
        p = os.path.join(ROOT, name)
        if not os.path.exists(p):
            bad.append(name + '(缺失)')
            continue
        b = open(p, 'rb').read()
        if any(x >= 128 for x in b) or b.count(b'\r\n') == 0:
            bad.append(name + '(编码/换行)')
    if bad:
        add('FAIL', '启动脚本', '双击可能闪退: ' + ', '.join(bad))
    else:
        add('PASS', '启动脚本', '4 个 bat 均为 ASCII + CRLF，可正常双击')


def check_config():
    try:
        cfg = json.load(open(CONFIG, encoding='utf-8'))
    except Exception as e:
        add('FAIL', 'config.json', '无法解析: %s' % e)
        return None
    pid = cfg.get('activeUserId', '')
    users = cfg.get('users', {}) or {}
    if not pid or pid not in users:
        add('FAIL', '人员配置', 'activeUserId 为空或不在 users 中，请先运行「首次配置.bat」')
    else:
        add('PASS', '人员配置', '当前人员 %s（%s），共 %d 人' %
            (pid, users[pid].get('name', ''), len(users)))
    paths = cfg.get('paths', {}) or {}
    filled = 0
    for key, label in PATH_KEYS:
        v = paths.get(key, '')
        if not v:
            add('WARN', label, '未配置（对应模块不会有数据，可留空）')
        elif not os.path.exists(v):
            add('WARN', label, '路径不存在: %s' % v)
        else:
            filled += 1
            add('PASS', label, '已配置且可访问')
    if not filled and not any(paths.values()):
        add('FAIL', '数据路径', '四个路径全空，说明尚未完成首次配置')
    return cfg


def check_data():
    if not os.path.exists(DATA):
        add('FAIL', '数据快照', '缺少 data/workbench-data.js，请先运行首次配置或更新数据')
        return
    s = open(DATA, encoding='utf-8').read()
    try:
        d = json.loads(s[s.index('{'):s.rindex('}') + 1])
    except Exception as e:
        add('FAIL', '数据快照', '解析失败: %s' % e)
        return
    add('PASS', '数据快照', '生成于 %s' % (d.get('meta', {}).get('builtAt', '未知')))
    parts = [
        ('导师库', len(d.get('faculty') or []), '人'),
        ('邮件批次', len((d.get('outreach') or {}).get('batches') or []), '个'),
        ('截止清单', len(((d.get('deadlines') or {}).get('rows')) or []), '条'),
        ('申报人员', len((d.get('applications') or {}).get('people') or []), '人'),
    ]
    for label, n, unit in parts:
        if n:
            add('PASS', label, '%d %s' % (n, unit))
        else:
            add('WARN', label, '0 %s（未配置数据源或尚未重建）' % unit)


def check_skills():
    target = os.path.expanduser(os.path.join('~', '.workbuddy', 'skills'))
    expected = ROOT.replace('\\', '/') + '/tools/log_run.py'
    for name in SKILLS:
        p = os.path.join(target, name, 'SKILL.md')
        if not os.path.exists(p):
            add('FAIL', '技能 ' + name, '未安装到 ' + target)
            continue
        try:
            s = open(p, encoding='utf-8').read()
        except Exception as e:
            add('FAIL', '技能 ' + name, '无法读取: %s' % e)
            continue
        if '__WORKBENCH_ROOT__' in s:
            add('FAIL', '技能 ' + name, '路径占位符未替换，请重新运行「安装技能.bat」')
        elif expected not in s:
            add('WARN', '技能 ' + name, '运行记录路径不指向本目录，若移动过文件夹请重装技能')
        else:
            add('PASS', '技能 ' + name, '已安装，运行记录路径正确')

    local = os.path.join(ROOT, 'skills')
    if os.path.isdir(local):
        patterns = ['C:/Users/', 'D:/', 'Users\\\\', 'guo-', '@163.com']
        hits = []
        for root, _, files in os.walk(local):
            for fn in files:
                fp = os.path.join(root, fn)
                try:
                    txt = open(fp, encoding='utf-8').read()
                except Exception:
                    continue
                for pat in patterns:
                    if pat in txt:
                        hits.append(os.path.relpath(fp, ROOT) + ' -> ' + pat)
        if hits:
            add('FAIL', '隐私清理', '分享版残留个人信息: ' + '; '.join(hits[:4]))
        else:
            add('PASS', '隐私清理', '技能副本无原作者个人信息')


def strip_run_log(text):
    """去掉工作台追加的「运行登记」章节，只比契约本体。"""
    marker = '## 运行登记'
    i = text.find(marker)
    return text[:i].rstrip() if i > 0 else text.rstrip()


def check_skill_sync():
    """技能有两份副本时，检查 workbuddy 里的那份有没有落后于原版。"""
    src_root = 'D:/codex/codex-home/skills'
    dst_root = os.path.expanduser(os.path.join('~', '.workbuddy', 'skills'))
    if not os.path.isdir(src_root):
        add('WARN', '技能同步', '未找到原版目录 %s，跳过比对' % src_root)
        return
    names = [n for n in sorted(os.listdir(src_root))
             if os.path.isdir(os.path.join(src_root, n))]
    skip_dir = {'__pycache__', '.git', 'node_modules'}
    skip_ext = ('.pyc', '.pyo', '.log')
    checked, drifted = 0, []
    for name in names:
        s_dir = os.path.join(src_root, name)
        d_dir = os.path.join(dst_root, name)
        if not os.path.isdir(d_dir):
            continue
        checked += 1
        for root, dirs, files in os.walk(s_dir):
            dirs[:] = [d for d in dirs if d not in skip_dir]
            for fn in files:
                if fn.lower().endswith(skip_ext):
                    continue
                sp = os.path.join(root, fn)
                rel = os.path.relpath(sp, s_dir)
                dp = os.path.join(d_dir, rel)
                if not os.path.exists(dp):
                    drifted.append(name + '/' + rel + '（缺失）')
                    continue
                try:
                    a = open(sp, encoding='utf-8').read()
                    b = open(dp, encoding='utf-8').read()
                except Exception:
                    continue
                if fn.lower().endswith('.md'):
                    a, b = strip_run_log(a), strip_run_log(b)
                if a.strip() != b.strip():
                    drifted.append(name + '/' + rel)
    if not checked:
        add('WARN', '技能同步', '两份副本没有同名技能，无需比对')
    elif drifted:
        add('WARN', '技能同步', '与 %s 不一致: %s（原版更新后需重新同步）'
            % (src_root, ', '.join(drifted[:3]) + ('…' if len(drifted) > 3 else '')))
    else:
        add('PASS', '技能同步', '%d 个同名技能与 %s 契约一致' % (checked, src_root))


def check_log():
    for path, label in ((LOG, '运行记录'), (LIVE, '实时事件')):
        if os.path.exists(path):
            try:
                lines = [x for x in open(path, encoding='utf-8').read().splitlines() if x.strip()]
                for line in lines:
                    json.loads(line)
            except Exception as e:
                add('FAIL', label, '格式损坏: %s' % e)
                return
            add('PASS', label, '已有 %d 条，格式正常' % len(lines))
        else:
            add('WARN', label, '尚无记录（正常，技能执行后才有）')

    before = {}
    for path in (LOG, LIVE):
        before[path] = open(path, 'rb').read() if os.path.exists(path) else None
    base = [sys.executable, os.path.join(ROOT, 'tools', 'log_run.py'),
            '--skill', 'selftest', '--user', 'selftest', '--task', '自检任务']
    ok = True
    for extra in (['--phase', 'start', '--note', '自检开始'],
                  ['--phase', 'end', '--status', 'done', '--note', '自检结束']):
        try:
            r = subprocess.run(base + extra, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            ok = ok and r.returncode == 0
        except Exception:
            ok = False
    log_after = open(LOG, encoding='utf-8').read() if os.path.exists(LOG) else ''
    live_after = open(LIVE, encoding='utf-8').read() if os.path.exists(LIVE) else ''
    try:
        for path, data in before.items():
            if data is None:
                if os.path.exists(path):
                    os.remove(path)
            else:
                open(path, 'wb').write(data)
    except Exception:
        pass
    if ok and '"skill": "selftest"' in log_after and '"action": "start"' in live_after:
        add('PASS', '记录写入', 'start/end 登记均可写入（测试记录已还原）')
    else:
        add('FAIL', '记录写入', 'log_run.py 阶段登记失败，检查 Python 与 data 目录权限')


def check_service():
    try:
        with urllib.request.urlopen('http://127.0.0.1:8765/api/status', timeout=2) as r:
            d = json.loads(r.read().decode('utf-8'))
        if d.get('online'):
            add('PASS', '本地服务', '已连接，页面将显示在线模式')
            try:
                with urllib.request.urlopen('http://127.0.0.1:8765/api/monitor', timeout=2) as r:
                    m = json.loads(r.read().decode('utf-8'))
                if m.get('ok'):
                    add('PASS', '运行监控接口', '实时状态接口可访问')
                else:
                    add('WARN', '运行监控接口', '接口返回异常')
            except Exception as e:
                add('WARN', '运行监控接口', '无法访问: %s' % e)
            return
        add('WARN', '本地服务', '接口未就绪，请双击「启动工作台.bat」')
    except Exception:
        add('WARN', '本地服务', '未启动（正常，使用前双击「启动工作台.bat」即可）')


def main():
    print('=' * 52)
    print('保研工作台 · 安装自检')
    print('=' * 52)
    if sys.version_info < (3, 6):
        add('FAIL', 'Python', '版本过低，需要 Python 3.6 以上')
    else:
        add('PASS', 'Python', '%d.%d.%d' % sys.version_info[:3])
    check_files()
    check_config()
    check_data()
    check_skills()
    check_skill_sync()
    check_log()
    check_service()

    n_fail = sum(1 for x in RESULT if x[0] == 'FAIL')
    n_warn = sum(1 for x in RESULT if x[0] == 'WARN')
    n_pass = sum(1 for x in RESULT if x[0] == 'PASS')
    if n_fail:
        verdict = '尚不能正常使用，请先处理上面所有 FAIL 项。'
    elif n_warn:
        verdict = '基本可用；WARN 项不影响打开页面，但相应模块没有数据或没运行服务。'
    else:
        verdict = '完全可用：配置、数据、技能、服务全部就绪。'

    print('-' * 52)
    print('结果：PASS %d / WARN %d / FAIL %d' % (n_pass, n_warn, n_fail))
    print('结论：' + verdict)

    lines = ['保研工作台 · 安装自检报告', '=' * 52]
    lines += ['[%s] %s: %s' % x for x in RESULT]
    lines += ['-' * 52, 'PASS %d / WARN %d / FAIL %d' % (n_pass, n_warn, n_fail), verdict]
    try:
        open(REPORT, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
        print('报告已保存：' + REPORT)
    except Exception:
        pass
    return 1 if n_fail else 0


if __name__ == '__main__':
    sys.exit(main())
