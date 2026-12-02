# -*- coding: utf-8 -*-
"""保研工作台本地服务：静态页面 + 数据同步 API + 技能运行记录 API。

启动：双击「启动工作台.bat」，或 python server.py
访问：http://127.0.0.1:8765/index.html
关闭：在服务窗口按 Ctrl+C
"""
import glob
import json
import os
import socket
import subprocess
import sys
import threading
import webbrowser
from datetime import datetime
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

ROOT = os.path.dirname(os.path.abspath(__file__))
DATA_JS = os.path.join(ROOT, 'data', 'workbench-data.js')
LOG = os.path.join(ROOT, 'data', 'skill-runs.jsonl')
LIVE = os.path.join(ROOT, 'data', 'skill-live.jsonl')
CONFIG = os.path.join(ROOT, 'config.json')
PORT = 8765


def paths():
    if os.path.exists(CONFIG):
        try:
            return json.load(open(CONFIG, encoding='utf-8')).get('paths', {})
        except Exception:
            pass
    return {}


def stamp(t):
    return datetime.fromtimestamp(t).strftime('%Y-%m-%d %H:%M') if t else ''


def source_status():
    """列出四类源数据的最新修改时间，用于判断工作台快照是否过期。"""
    p = paths()
    out = []

    def add(label, files):
        files = [f for f in files if os.path.isfile(f)]
        newest = max((os.path.getmtime(f) for f in files), default=0)
        out.append({
            'label': label,
            'count': len(files),
            'mtime': stamp(newest),
            'ts': newest,
        })

    add('导师材料', glob.glob(os.path.join(p.get('personalRoot', ''), '**', '*导师汇总*.xlsx'), recursive=True))
    add('邮件进度', glob.glob(os.path.join(p.get('outreachRoot', ''), 'batches', '*', 'progress.jsonl')))
    book = p.get('deadlineXlsx', '')
    add('截止工作簿', [book] if book else [])
    add('申报档案', glob.glob(os.path.join(p.get('appRoot', ''), 'registry.json')) +
        glob.glob(os.path.join(p.get('appRoot', ''), 'people', '*', 'profile.json')) +
        glob.glob(os.path.join(p.get('appRoot', ''), 'people', '*', 'schools', '*', 'school.json')))
    return out


def data_time():
    return os.path.getmtime(DATA_JS) if os.path.exists(DATA_JS) else 0


def read_runs():
    out = []
    if os.path.exists(LOG):
        for line in open(LOG, encoding='utf-8'):
            line = line.strip()
            if line:
                try:
                    out.append(json.loads(line))
                except Exception:
                    pass
    out.sort(key=lambda x: x.get('at', ''), reverse=True)
    return out


def read_live():
    """回放 start/end 事件，得到当前正在运行的任务。"""
    events = []
    if os.path.exists(LIVE):
        for line in open(LIVE, encoding='utf-8'):
            line = line.strip()
            if line:
                try:
                    events.append(json.loads(line))
                except Exception:
                    pass
    running = {}
    for ev in events:
        key = (ev.get('skill', ''), ev.get('user', ''), ev.get('task', ''))
        if ev.get('action') == 'start':
            running[key] = {
                'skill': ev.get('skill', ''),
                'user': ev.get('user', ''),
                'task': ev.get('task', ''),
                'at': ev.get('at', ''),
                'note': ev.get('note', ''),
            }
        elif ev.get('action') == 'end':
            running.pop(key, None)
    now = datetime.now()
    out = []
    for x in running.values():
        try:
            start = datetime.strptime(x['at'], '%Y-%m-%d %H:%M:%S')
            x['minutes'] = int((now - start).total_seconds() // 60)
        except Exception:
            x['minutes'] = 0
        out.append(x)
    out.sort(key=lambda x: x.get('at', ''), reverse=True)
    events.reverse()
    return out, events[:80]


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=ROOT, **kwargs)

    def log_message(self, fmt, *args):
        pass

    def _json(self, obj, code=200):
        body = json.dumps(obj, ensure_ascii=False).encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(body)

    def _body(self):
        try:
            n = int(self.headers.get('Content-Length', 0))
            return json.loads(self.rfile.read(n).decode('utf-8')) if n else {}
        except Exception:
            return {}

    def do_GET(self):
        path = self.path.split('?')[0]
        if path == '/api/status':
            src = source_status()
            built = data_time()
            stale = [s['label'] for s in src if s['ts'] > built + 1]
            self._json({
                'ok': True, 'online': True,
                'builtAt': stamp(built),
                'sources': [{k: v for k, v in s.items() if k != 'ts'} for s in src],
                'stale': stale,
                'runs': len(read_runs()),
            })
            return
        if path == '/api/runs':
            self._json({'ok': True, 'runs': read_runs()})
            return
        if path == '/api/monitor':
            running, events = read_live()
            self._json({
                'ok': True, 'online': True,
                'now': datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
                'builtAt': stamp(data_time()),
                'running': running,
                'events': events,
                'runs': read_runs()[:60],
            })
            return
        return super().do_GET()

    def do_POST(self):
        path = self.path.split('?')[0]
        if path == '/api/refresh':
            try:
                r = subprocess.run(
                    [sys.executable, os.path.join(ROOT, 'tools', 'build_data.py')],
                    cwd=ROOT, capture_output=True, text=True, encoding='utf-8', timeout=180,
                )
                if r.returncode != 0:
                    self._json({'ok': False, 'error': (r.stderr or r.stdout or '构建失败')[-600:]}, 500)
                    return
                self._json({'ok': True, 'builtAt': stamp(data_time()), 'output': r.stdout[-600:]})
            except Exception as exc:
                self._json({'ok': False, 'error': str(exc)}, 500)
            return
        if path == '/api/runs':
            b = self._body()
            skill = str(b.get('skill', '')).strip()
            if not skill:
                self._json({'ok': False, 'error': '缺少 skill'}, 400)
                return
            os.makedirs(os.path.dirname(LOG), exist_ok=True)
            rec = {
                'at': datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
                'skill': skill,
                'user': str(b.get('user', '')),
                'status': str(b.get('status', 'done')),
                'cmd': str(b.get('cmd', ''))[:500],
                'note': str(b.get('note', ''))[:300],
            }
            with open(LOG, 'a', encoding='utf-8') as fh:
                fh.write(json.dumps(rec, ensure_ascii=False) + '\n')
            self._json({'ok': True, 'record': rec})
            return
        if path == '/api/monitor/close':
            b = self._body()
            skill = str(b.get('skill', '')).strip()
            if not skill:
                self._json({'ok': False, 'error': '缺少 skill'}, 400)
                return
            os.makedirs(os.path.dirname(LOG), exist_ok=True)
            now = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
            status = str(b.get('status', 'done'))
            task = str(b.get('task', '')).strip() or 'default'
            rec = {
                'at': now, 'skill': skill, 'user': str(b.get('user', '')),
                'status': status, 'cmd': '监控页手动调整',
                'note': str(b.get('note', '监控页手动调整'))[:300], 'task': task[:120],
            }
            ev = {
                'at': now, 'action': 'end', 'skill': skill,
                'user': str(b.get('user', '')), 'task': task[:120],
                'status': status, 'note': str(b.get('note', '监控页手动调整'))[:300],
            }
            with open(LOG, 'a', encoding='utf-8') as fh:
                fh.write(json.dumps(rec, ensure_ascii=False) + '\n')
            with open(LIVE, 'a', encoding='utf-8') as fh:
                fh.write(json.dumps(ev, ensure_ascii=False) + '\n')
            self._json({'ok': True, 'record': rec})
            return
        self.send_error(404)


def port_open():
    s = socket.socket()
    s.settimeout(0.4)
    try:
        s.connect(('127.0.0.1', PORT))
        return True
    except OSError:
        return False
    finally:
        s.close()


def main():
    url = 'http://127.0.0.1:%d/index.html' % PORT
    if port_open():
        print('工作台服务已经在运行，正在打开浏览器：' + url)
        webbrowser.open(url)
        sys.exit(2)  # 退出码 2 告诉 bat「已在运行」，不必停在 pause
    server = ThreadingHTTPServer(('127.0.0.1', PORT), Handler)
    print('保研工作台服务已启动：' + url)
    print('数据源有变化时，页面顶部点「立即同步」即可刷新；在工作台窗口按 Ctrl+C 停止服务。')
    threading.Timer(1.0, lambda: webbrowser.open(url)).start()
    server.serve_forever()


if __name__ == '__main__':
    main()
