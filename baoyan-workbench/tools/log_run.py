# -*- coding: utf-8 -*-
"""登记技能运行状态到工作台。

同时写两个文件：
  data/skill-runs.jsonl  完整运行记录（开始/结束各一条）
  data/skill-live.jsonl  实时状态事件（start / end），供「运行监控」页面轮询

用法：
  # 开始
  python tools/log_run.py --phase start --skill faculty-match --user <当前人员ID> --task "<学校-方向>" --note "开始检索"
  # 结束
  python tools/log_run.py --phase end --skill faculty-match --user <当前人员ID> --task "<学校-方向>" --status done --note "本次结果摘要"

兼容旧写法：
  python tools/log_run.py --skill faculty-match --user <当前人员ID> --status done --note "摘要"
状态：started / done / partial / failed
"""
import argparse
import json
import os
from datetime import datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(ROOT, 'data', 'skill-runs.jsonl')
LIVE = os.path.join(ROOT, 'data', 'skill-live.jsonl')


def append(path, obj):
    with open(path, 'a', encoding='utf-8') as fh:
        fh.write(json.dumps(obj, ensure_ascii=False) + '\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--skill', required=True)
    ap.add_argument('--user', default='')
    ap.add_argument('--status', default='done', choices=['started', 'done', 'partial', 'failed'])
    ap.add_argument('--cmd', default='')
    ap.add_argument('--note', default='')
    ap.add_argument('--task', default='', help='任务标签，用于区分同一技能的多次运行')
    ap.add_argument('--phase', default='', choices=['', 'start', 'end'], help='明确指定开始/结束')
    a = ap.parse_args()

    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    now = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
    task = (a.task or '').strip() or ((a.note or '').strip()[:40] or 'default')

    phase = a.phase
    if not phase:
        if a.status == 'started':
            phase = 'start'
        elif a.task:
            phase = 'end'

    status = 'started' if phase == 'start' else a.status
    rec = {
        'at': now,
        'skill': a.skill,
        'user': a.user,
        'status': status,
        'cmd': a.cmd[:500],
        'note': a.note[:300],
        'task': task[:120],
    }
    append(LOG, rec)

    if phase:
        ev = {
            'at': now,
            'action': phase,
            'skill': a.skill,
            'user': a.user,
            'task': task[:120],
            'note': a.note[:300],
        }
        if phase == 'end':
            ev['status'] = a.status
        append(LIVE, ev)

    print('已记录 %s  %s  %s  %s' % (now, a.skill, status, task))


if __name__ == '__main__':
    main()
