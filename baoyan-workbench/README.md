# 保研工作台（Baoyan Workbench）

推免全流程的本地看板：**导师检索 → 邮件外联 → 报名截止 → 系统填报**，四段工作流可以各自独立推进，互不阻塞。

零第三方依赖，只用 Python 3 标准库起一个本地 HTTP 服务，前端是原生 HTML/CSS/JS，离线可用。

```
python server.py            # 或双击「启动工作台.bat」
# 浏览器打开 http://127.0.0.1:8765/index.html
```

> 仓库内已带一份**脱敏示例数据**，clone 下来直接启动就能看到完整界面，不需要配置任何真实数据。

---

## 快速开始

1. 安装 Python 3.10+（仅标准库，无需 `pip install`）
2. 双击 `启动工作台.bat`（Windows），或命令行 `python server.py`
3. 浏览器访问 <http://127.0.0.1:8765/index.html>
4. 停止服务：在服务窗口按 `Ctrl+C`

服务只读取本地文件，不回写任何数据；页面顶部的「立即同步」会调用 `tools/build_data.py` 重新生成快照。

## 示例数据说明

| 文件 | 内容 |
|---|---|
| `data/workbench-data.js` | 页面渲染用的数据快照。示例版含 **3 所学校 / 42 位教师 / 57 条截止通知 / 1 个邮件批次 / 2 个申请档案** |
| `data/skill-runs.jsonl` | 示例运行记录（4 条已完成任务） |
| `data/skill-live.jsonl` | 示例实时事件（1 组 start/end 配对） |

示例数据由脱敏脚本生成：**学校名、教师姓名、邮箱、域名、本机路径全部为虚构**（统一使用 `example.edu.cn` / `demo/` 前缀），只保留真实的字段结构与数据规模量级，用于演示各模块的渲染效果。

因此：

- 示例数据下「导师库」「截止」「外联」「填报」四页都能正常浏览、筛选、导出；
- `自检.bat` 的部分检查项（真实目录是否存在、汇总文件是否配套）在示例数据下会提示缺失，这是预期行为。

## 换成自己的数据

1. 复制配置模板：`copy config.example.json config.json`，按注释改 `paths` 与 `users`
2. 让四个技能把产出写到对应目录（见下表）
3. 执行 `python tools/build_data.py` 生成 `data/workbench-data.js`
4. 刷新页面即可

| 模块 | 数据来源 | 产出 |
|---|---|---|
| 导师检索 | `faculty-match` | 每校「Word 联系材料 + Excel 汇总」，按 `第N版简历/大学/学院` 分层，校内另有 `zz_总体汇总` |
| 邮件外联 | `faculty-outreach-mailer` | `batches/<id>/{manifest.json, progress.jsonl, prepared/*.eml}`，只追加不覆盖 |
| 报名截止 | `pre-recommendation-deadline-tracker` | 单一成品工作簿（≥5 张工作表） |
| 系统填报 | `graduate-application-autofill` | `people/<id>/{profile.json, schools/<校>/school.json, 填写记录.md}` |

`tools/build_data.py` 负责解析以上四类产出，压成一份 JSON 快照供前端读取，因此页面刷新不依赖任何在线接口。

## 目录结构

```
baoyan-workbench/
├── server.py             标准库 ThreadingHTTPServer：静态页 + 同步/登记 API
├── index.html            看板入口（单页，多模块切换）
├── assets/
│   ├── app.js            前端逻辑（原生 JS，无框架）
│   ├── app.css           样式
│   └── app-icon.png      图标
├── data/
│   ├── workbench-data.js 数据快照（当前为脱敏示例）
│   └── skill-*.jsonl     运行记录与实时事件（当前为示例）
├── tools/
│   ├── build_data.py     四类产出 → 数据快照
│   ├── selftest.py       环境与数据契约自检
│   ├── log_run.py        运行记录写入
│   ├── make_icon.py      图标生成
│   └── make_shortcut.py  桌面快捷方式
├── config.example.json   配置模板
├── CHANGELOG.md          V1.0 → V1.7 迭代记录
└── *.bat                 启动 / 更新 / 保存版本 / 自检 / 建桌面图标
```

## 界面模块

- **总览**：四技能产出汇总、待办与建议动作、最近截止
- **导师匹配**：按学校/学院/方向/关键词筛选，标注重点联系与邮箱可核实性，支持导出 CSV
- **导师联系**：批次清单、逐封投递状态、未决项核验（结果不明不重发）
- **报名截止**：按学校分组、按日期排序，实时计算剩余天数
- **系统填报**：按人员隔离、按学校归档的申请表与字段完整度
- **技能中心**：填参数 → 生成可直接粘贴回对话的指令
- **运行监控 / 运行记录**：JSONL 事件回放，看到卡住的任务
- **用户与设置 / 数据源**：多用户路径切换、四类数据源清单

## 数据与隐私

- 仓库内的示例数据不含任何真实个人信息；
- 真实使用时，`config.json`、`data/`、`分享版/` 都不应提交到公开仓库（已在根目录 `.gitignore` 中排除）；
- 服务只监听 `127.0.0.1`，不对外暴露端口。

## License

仅用于学习与求职展示。
