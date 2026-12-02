# -*- coding: utf-8 -*-
"""在桌面创建「保研工作台」快捷方式，指向 启动工作台.bat，并套上 assets/app.ico 图标。

用 -EncodedCommand 传 shell 脚本（base64 UTF-16LE），避免中文路径在 cmd 里变乱码。

用法：
  python tools/make_shortcut.py                 # 强制重建
  python tools/make_shortcut.py --if-missing    # 桌面已有且指向本项目时跳过（启动时静默调用）
  python tools/make_shortcut.py --name 自定义名称
"""
import base64
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.join(ROOT, '启动工作台.bat')
ICON = os.path.join(ROOT, 'assets', 'app.ico')
DEFAULT_NAME = '保研工作台'


def ps_quote(s):
    return "'" + str(s).replace("'", "''") + "'"


def build_script(name, if_missing=False):
    lnk_name = name + '.lnk'
    lines = [
        "$ErrorActionPreference = 'Stop'",
        "$desk = [Environment]::GetFolderPath('Desktop')",
        "if (-not $desk) { throw 'Desktop folder not found' }",
        "$path = Join-Path $desk " + ps_quote(lnk_name),
        "$ws = New-Object -ComObject WScript.Shell",
    ]
    if if_missing:
        # 已存在且仍指向本项目 → 直接跳过，避免每次启动重写快捷方式
        lines += [
            "if (Test-Path -LiteralPath $path) {",
            "  $old = ''",
            "  try { $old = $ws.CreateShortcut($path).TargetPath } catch { $old = '' }",
            "  if ($old -eq " + ps_quote(TARGET) + ") { Write-Output 'SKIP'; exit 0 }",
            "}",
        ]
    lines += [
        "$s = $ws.CreateShortcut($path)",
        "$s.TargetPath = " + ps_quote(TARGET),
        "$s.WorkingDirectory = " + ps_quote(ROOT),
        "$s.IconLocation = " + ps_quote(ICON) + " + ',0'",
        "$s.Description = " + ps_quote('保研工作台 · 四个技能总控（本地服务 127.0.0.1:8765）'),
        "$s.WindowStyle = 1",
        "$s.Save()",
        "if (-not (Test-Path -LiteralPath $path)) { throw 'shortcut not created' }",
        "Write-Output ('OK ' + $path)",
        "",
    ]
    return '\n'.join(lines)


def main():
    name = DEFAULT_NAME
    if '--name' in sys.argv:
        idx = sys.argv.index('--name')
        if idx + 1 < len(sys.argv):
            name = sys.argv[idx + 1].strip() or DEFAULT_NAME
    if_missing = '--if-missing' in sys.argv

    missing = [p for p in (TARGET, ICON) if not os.path.exists(p)]
    if missing:
        print('缺少文件：' + '、'.join(missing))
        print('先运行 python tools/make_icon.py 生成图标，并确认 启动工作台.bat 在项目根目录。')
        return 1

    script = build_script(name, if_missing)
    encoded = base64.b64encode(script.encode('utf-16-le')).decode('ascii')
    cmd = ['powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-EncodedCommand', encoded]
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=60,
                             encoding='utf-8', errors='replace')
    except Exception as exc:  # noqa: BLE001
        print('调用系统脚本宿主失败：%s' % exc)
        return 1
    text = ((out.stdout or '') + (out.stderr or '')).strip()
    if 'SKIP' in (out.stdout or ''):
        if not if_missing:
            print('快捷方式已存在且指向本项目，未做改动。')
        return 0
    if out.returncode != 0 or 'OK ' not in (out.stdout or ''):
        print('创建快捷方式失败：')
        print(text or '(无输出)')
        return 1
    for line in text.splitlines():
        if line.startswith('OK '):
            print('桌面快捷方式已创建：' + line[3:].strip())
            break
    print('图标：' + ICON)
    return 0


if __name__ == '__main__':
    sys.exit(main())
