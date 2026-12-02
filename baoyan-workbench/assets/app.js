/* 保研工作台 前端逻辑（无第三方依赖，离线可用） */
(function () {
  'use strict';

  var D = window.WB || {};
  var META = D.meta || {};
  var NOW = new Date();

  /* ------------------------------------------------ 多用户配置层
     来源优先级：浏览器本地改动 > config.json（由 build_data.py 烘入） > 数据派生默认值。
     本地改动即时生效；导出 JSON 后覆盖 config.json，可让「更新数据.bat」也按新路径取数。 */
  var CFG_KEY = 'baoyan-workbench-config-v1';
  var EMPTY_TARGETS = function () {
    return { schools: [], keyOnly: false, mailOnly: false, onlyOpen: false, degree: '', direction: '' };
  };
  function normalizeSenders(u) {
    var list = Array.isArray(u.senders) ? u.senders : [];
    if (!list.length && u.sender) list = [{ email: u.sender, label: '默认账号', def: true }];
    list = list.map(function (s, i) {
      var x = typeof s === 'string' ? { email: s } : (s || {});
      return {
        id: x.id || ('acct' + (i + 1)),
        email: String(x.email || '').trim(),
        label: String(x.label || '').trim(),
        def: !!x.def
      };
    }).filter(function (s) { return s.email; });
    if (list.length && !list.some(function (s) { return s.def; })) list[0].def = true;
    return list;
  }
  function normalizeUser(u, id) {
    u = u || {};
    var senders = normalizeSenders(u);
    return {
      id: id,
      name: u.name || id,
      appRoot: u.appRoot || '',
      searchRoots: u.searchRoots || [],
      sender: (senders.filter(function (s) { return s.def; })[0] || senders[0] || {}).email || '',
      senders: senders,
      resume: u.resume || '',
      goal: u.goal || '',
      targets: Object.assign(EMPTY_TARGETS(), u.targets || {})
    };
  }
  function userSenders(u) { return (u && u.senders) || []; }
  function defaultSender(u) {
    var list = userSenders(u);
    return list.filter(function (s) { return s.def; })[0] || list[0] || { email: '', label: '' };
  }
  function dataUser() {
    var people = ((D.applications || {}).people) || [];
    var p = people.filter(function (x) { return x.active; })[0] || people[0] || {};
    return {
      id: p.id || 'default', name: p.name || META.person || '默认用户',
      appRoot: (D.applications || {}).root || '', searchRoots: p.searchRoots || [],
      sender: (D.outreach || {}).sender || '', resume: '',
      goal: '2027 推免', targets: EMPTY_TARGETS()
    };
  }
  function defaultCfg() {
    var u = dataUser(), f = D.config || {};
    var users = {}, ids = Object.keys(f.users || {});
    ids.forEach(function (k) { users[k] = normalizeUser(f.users[k], k); });
    if (!ids.length) users[u.id] = normalizeUser(u, u.id);
    var active = f.activeUserId && users[f.activeUserId] ? f.activeUserId : (users[u.id] ? u.id : ids[0] || '');
    return {
      paths: Object.assign({
        personalRoot: '', appRoot: u.appRoot,
        outreachRoot: '', deadlineXlsx: (D.deadlines || {}).xlsx || ''
      }, f.paths || {}),
      activeUserId: active,
      users: users,
      updatedAt: f.updatedAt || ''
    };
  }
  function loadCfg() {
    try {
      var raw = localStorage.getItem(CFG_KEY);
      if (raw) {
        var c = JSON.parse(raw), d = defaultCfg();
        c.paths = Object.assign({}, d.paths, c.paths || {});
        if (!c.users || !Object.keys(c.users).length) c.users = d.users;
        Object.keys(c.users).forEach(function (k) { c.users[k] = normalizeUser(c.users[k], k); });
        if (!c.users[c.activeUserId]) c.activeUserId = Object.keys(c.users)[0] || '';
        return c;
      }
    } catch (e) { }
    return defaultCfg();
  }
  var CFG = loadCfg();
  function saveCfg() {
    CFG.updatedAt = new Date().toISOString().slice(0, 16).replace('T', ' ');
    try { localStorage.setItem(CFG_KEY, JSON.stringify(CFG)); } catch (e) { }
  }
  function USER() { return CFG.users[CFG.activeUserId] || normalizeUser({}, CFG.activeUserId || 'default'); }
  function T() { return USER().targets || EMPTY_TARGETS(); }
  function targetSchools() {
    return String(T().schools || '').split(/[,，、;；\n]/).map(function (s) { return s.trim(); }).filter(Boolean);
  }
  function inTargets(school) {
    var ts = targetSchools();
    return !ts.length || ts.some(function (t) { return matchName(school, t); });
  }

  /* ------------------------------------------------ 数据同步（本地服务模式） */
  var MODE = 'checking', API_STATUS = null, AUTO_KEY = 'wb-auto-sync';
  var MONITOR_KEY = 'wb-monitor-interval', MONITOR_TIMER = null, MONITOR_DATA = null;
  function autoSyncOn() {
    try { return localStorage.getItem(AUTO_KEY) === '1'; } catch (e) { return false; }
  }
  function renderSyncBar() {
    var el = document.getElementById('syncbar');
    if (!el) return;
    document.body.classList.add('has-sync');
    var stale = API_STATUS && API_STATUS.stale && API_STATUS.stale.length;
    var cls = MODE === 'offline' ? 'off' : stale ? 'warn' : '';
    var left;
    if (MODE === 'online') {
      left = '<span class="sb-dot"></span><b>本地服务已连接</b><span>数据快照 ' + esc(API_STATUS.builtAt || '—') + '</span>';
      if (stale) left += '<span>· <b>' + esc(stale.join('、')) + '</b> 有新改动</span>';
    } else if (MODE === 'checking') {
      left = '<span class="sb-dot"></span><span>正在检测数据服务…</span>';
    } else {
      left = '<span class="sb-dot"></span><b>离线模式</b><span>双击「启动工作台.bat」可开启实时同步与运行记录</span>';
    }
    var right = MODE === 'online'
      ? '<label class="check" style="color:inherit"><input type="checkbox" id="autoSync"' + (autoSyncOn() ? ' checked' : '') + '> 自动同步</label>' +
        '<button class="btn sm" data-sync-now>立即同步数据</button>'
      : '<a class="btn sm" href="#settings">查看更新方式</a>';
    el.innerHTML = '<div class="syncbar ' + cls + '">' + left + '<span class="sp"></span>' + right + '</div>';
  }
  function checkApi() {
    if (location.protocol !== 'http:' && location.protocol !== 'https:') {
      MODE = 'offline'; renderSyncBar(); return;
    }
    fetch('/api/status', { cache: 'no-store' })
      .then(function (r) { return r.ok ? r.json() : Promise.reject(new Error('no api')); })
      .then(function (j) {
        if (!j.ok) throw new Error('bad api');
        MODE = 'online'; API_STATUS = j; renderSyncBar();
        if (j.stale && j.stale.length && autoSyncOn()) doSync();
      })
      .catch(function () { MODE = 'offline'; renderSyncBar(); });
  }
  function doSync() {
    if (MODE !== 'online') { toast('当前是离线模式，请双击「启动工作台.bat」'); return; }
    toast('正在重新抽取四个技能的数据…');
    fetch('/api/refresh', { method: 'POST' })
      .then(function (r) { return r.json(); })
      .then(function (j) {
        if (!j.ok) { toast('同步失败：' + String(j.error || '').slice(0, 40)); return; }
        toast('数据已更新，正在刷新页面');
        setTimeout(function () { location.reload(); }, 400);
      })
      .catch(function () { toast('同步失败，请检查服务窗口'); });
  }

  /* ------------------------------------------------ 运行监控（轮询实时状态） */
  function monitorInterval() {
    var n = 0;
    try { n = parseInt(localStorage.getItem(MONITOR_KEY) || '3000', 10); } catch (e) { }
    return [1500, 3000, 5000, 10000].indexOf(n) >= 0 ? n : 3000;
  }
  function stopMonitor() {
    if (MONITOR_TIMER) { clearInterval(MONITOR_TIMER); MONITOR_TIMER = null; }
  }
  function startMonitor() {
    stopMonitor();
    monitorTick();
    MONITOR_TIMER = setInterval(monitorTick, monitorInterval());
  }
  function mtime(s) { return String(s || '').slice(5, 16); }
  function monitorStatus(sk, running, events) {
    var act = running.filter(function (x) { return x.skill === sk.id; });
    if (act.length) return act.some(function (x) { return x.minutes > 30; }) ? ['可能卡住', 'warn'] : ['运行中', 'info'];
    var last = events.filter(function (x) { return x.skill === sk.id; })[0];
    if (!last) return ['未运行', 'idle'];
    if (last.action === 'start') return ['运行中', 'info'];
    var m = { done: ['完成', 'ok'], partial: ['部分完成', 'warn'], failed: ['失败', 'bad'] };
    return m[last.status] || ['已结束', 'idle'];
  }
  function monitorCardsHtml() {
    var d = MONITOR_DATA || {}, running = d.running || [], events = d.events || [];
    return SKILLS.map(function (sk) {
      var act = running.filter(function (x) { return x.skill === sk.id; });
      var st = monitorStatus(sk, running, events);
      var body;
      if (act.length) {
        body = act.map(function (x) {
          var task = x.task || '默认任务';
          var qs = cmdQ(task), qu = cmdQ(x.user || CFG.activeUserId);
          return '<div class="mon-row"><div class="mon-task">' + esc(task) + '</div>' +
            '<div class="mon-meta">人员 ' + esc(x.user || '未指定') + ' · 开始 ' + esc(mtime(x.at)) + ' · 已运行 ' + (+x.minutes || 0) + ' 分钟</div>' +
            (x.note ? '<div class="mon-note">' + esc(x.note) + '</div>' : '') +
            '<div class="mon-actions"><button class="btn sm" data-monitor-close="done" data-skill="' + esc(sk.id) + '" data-user="' + esc(qu) + '" data-task="' + esc(qs) + '">标完成</button>' +
            '<button class="btn sm" data-monitor-close="failed" data-skill="' + esc(sk.id) + '" data-user="' + esc(qu) + '" data-task="' + esc(qs) + '">标失败</button></div></div>';
        }).join('');
      } else {
        var last = events.filter(function (x) { return x.skill === sk.id; })[0];
        body = last
          ? '<div class="mon-row"><div class="mon-task">' + esc(last.task || '默认任务') + '</div><div class="mon-meta">' +
            esc(last.action === 'start' ? '开始' : '结束') + ' ' + esc(mtime(last.at)) + ' · ' + esc(last.user || '未指定') + '</div>' +
            (last.note ? '<div class="mon-note">' + esc(last.note) + '</div>' : '') + '</div>'
          : empty('尚未收到运行登记。技能开始/结束时会自动登记。');
      }
      return '<div class="card"><div class="card-hd">' + icon(sk.icon) + '<h2>' + esc(sk.label) + '</h2>' +
        pill(st[0], st[1]) + '<span class="hint mono" style="margin-left:auto">' + esc(sk.id) + '</span></div>' +
        '<div class="card-bd">' + body + '</div></div>';
    }).join('');
  }
  function monitorEventHtml(ev) {
    var k = ev.action === 'start' ? 'info' : ({ done: 'ok', partial: 'warn', failed: 'bad' }[ev.status] || 'idle');
    var label = ev.action === 'start' ? '开始' : (ev.status === 'done' ? '完成' : (ev.status === 'partial' ? '部分完成' : (ev.status === 'failed' ? '失败' : '结束')));
    return '<div class="run-row"><div class="rt">' + esc(mtime(ev.at)) + '</div><div class="rb"><b class="mono">' + esc(ev.skill) + '</b> ' + pill(label, k) +
      ' <span style="font-size:11.5px;color:var(--muted)">' + esc(ev.user || '未指定') + '</span>' +
      '<span class="rnote">' + esc(ev.task || '默认任务') + (ev.note ? ' · ' + esc(ev.note) : '') + '</span></div></div>';
  }
  function monitorRunHtml(r) {
    var k = { started: 'info', done: 'ok', partial: 'warn', failed: 'bad' }[r.status] || 'idle';
    var label = { started: '开始', done: '完成', partial: '部分完成', failed: '失败' }[r.status] || r.status || '未知';
    return '<div class="run-row"><div class="rt">' + esc(mtime(r.at)) + '</div><div class="rb"><b class="mono">' + esc(r.skill) + '</b> ' + pill(label, k) +
      ' <span style="font-size:11.5px;color:var(--muted)">' + esc(r.user || '未指定') + '</span>' +
      (r.note ? '<span class="rnote">' + esc(r.note) + '</span>' : '') + '</div></div>';
  }
  function renderMonitorData(j) {
    MONITOR_DATA = j;
    var clock = document.getElementById('monitorClock');
    if (clock) clock.textContent = '最后刷新 ' + esc(mtime(j.now)) + ' · 快照 ' + esc(mtime(j.builtAt));
    var cards = document.getElementById('monitorCards');
    if (cards) cards.innerHTML = monitorCardsHtml();
    var ev = document.getElementById('monitorEvents');
    if (ev) ev.innerHTML = (j.events || []).slice(0, 20).map(monitorEventHtml).join('') || empty('还没有实时事件。');
    var rn = document.getElementById('monitorRuns');
    if (rn) rn.innerHTML = (j.runs || []).slice(0, 20).map(monitorRunHtml).join('') || empty('还没有运行记录。');
  }
  function monitorTick() {
    if (MODE !== 'online') {
      var cards = document.getElementById('monitorCards');
      if (cards) cards.innerHTML = '<div class="card"><div class="card-bd">' + empty('监控需要本地服务。双击「启动工作台.bat」后再打开本页。') + '</div></div>';
      return;
    }
    fetch('/api/monitor', { cache: 'no-store' })
      .then(function (r) { return r.ok ? r.json() : Promise.reject(new Error('no api')); })
      .then(renderMonitorData)
      .catch(function () {
        var clock = document.getElementById('monitorClock');
        if (clock) clock.textContent = '连接失败，请检查服务窗口';
      });
  }
  function viewMonitor() {
    var iv = monitorInterval();
    var opts = [1500, 3000, 5000, 10000].map(function (n) {
      return '<option value="' + n + '"' + (n === iv ? ' selected' : '') + '>' + (n / 1000) + ' 秒</option>';
    }).join('');
    return topbar('运行监控', '四个技能的状态实时轮询，边跑边看', personChip()) +
      '<div class="note info"><b>怎么用：</b>在「技能中心」生成指令时会自动附带开始登记和结束登记。把指令发到 WorkBuddy 对话后，本页每几秒刷新一次；看到卡住可手动标完成/标失败，看到源数据有变动可点「同步数据」。</div>' +
      '<div class="monitor-tools"><label>刷新间隔 <select id="monitorInterval">' + opts + '</select></label>' +
      '<button class="btn sm" data-monitor-refresh>立即刷新状态</button><button class="btn sm" data-monitor-sync>同步数据</button>' +
      '<span id="monitorClock" class="hint">正在连接…</span></div>' +
      '<div class="grid g2" id="monitorCards"></div>' +
      '<div class="grid g2 mt14"><div class="card"><div class="card-hd"><h2>实时事件</h2></div><div class="card-bd" style="padding:6px 18px 12px" id="monitorEvents"></div></div>' +
      '<div class="card"><div class="card-hd"><h2>最近运行记录</h2></div><div class="card-bd" style="padding:6px 18px 12px" id="monitorRuns"></div></div></div>';
  }

  /* ------------------------------------------------ 工具 */
  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }
  function cmdQ(s) { return String(s == null ? '' : s).replace(/["\\]/g, ' ').slice(0, 100); }

  /* 外链规范化：源表里偶有 “yzb.tju.edu.cn” 这种缺协议的写法，直接当 href 会变成站内相对路径而打不开 */
  function safeUrl(u) {
    var s = String(u == null ? '' : u).trim();
    if (!s) return '';
    if (/^\/\//.test(s)) return 'https:' + s;
    if (/^https?:\/\//i.test(s)) return s;
    if (/^[a-z][a-z0-9+.-]*:/i.test(s)) return '';           // javascript: / data: 等一律丢弃
    return 'https://' + s.replace(/^\/+/, '');
  }
  function hostOf(u) {
    var m = safeUrl(u).match(/^https?:\/\/([^\/?#]+)/i);
    return m ? m[1].toLowerCase() : '';
  }
  function siteRoot(u) {
    var h = hostOf(u);
    return h ? 'https://' + h + '/' : '';
  }
  /* 外链按钮：点击在新窗口打开；被拦截或内嵌预览里打不开时自动复制链接并提示 */
  function extLink(url, label, title) {
    var u = safeUrl(url);
    if (!u) return '';
    return '<a class="btn ghost sm" href="' + esc(u) + '" target="_blank" rel="noreferrer" data-ext="' + esc(u) + '"' +
      ' title="' + esc(title || u) + '">' + esc(label) + '</a>';
  }
  function num(n) { return (n || 0).toLocaleString('zh-CN'); }
  function pct(a, b) { return b ? Math.round((a / b) * 100) : 0; }
  function parseDate(s) {
    if (!s) return null;
    var m = String(s).match(/(\d{4})-(\d{2})-(\d{2})(?:[ T](\d{2}):(\d{2}))?/);
    if (!m) return null;
    return new Date(+m[1], +m[2] - 1, +m[3], m[4] ? +m[4] : 23, m[5] ? +m[5] : 59);
  }
  function dayDiff(d) {
    if (!d) return null;
    var a = new Date(NOW.getFullYear(), NOW.getMonth(), NOW.getDate());
    var b = new Date(d.getFullYear(), d.getMonth(), d.getDate());
    return Math.round((b - a) / 86400000);
  }
  function dayText(d) {
    var n = dayDiff(d);
    if (n === null) return '—';
    if (n === 0) return '今天截止';
    if (n > 0) return '剩 ' + n + ' 天';
    return '已截止 ' + (-n) + ' 天';
  }
  function shortDate(s) {
    if (!s) return '—';
    if (s instanceof Date) {
      var p = function (n) { return (n < 10 ? '0' : '') + n; };
      return p(s.getMonth() + 1) + '/' + p(s.getDate()) + ' ' + p(s.getHours()) + ':' + p(s.getMinutes());
    }
    var m = String(s).match(/(\d{4})-(\d{2})-(\d{2})(?:[ T](\d{2}):(\d{2}))?/);
    return m ? m[2] + '/' + m[3] + (m[4] ? ' ' + m[4] + ':' + m[5] : '') : String(s);
  }
  function toast(msg) {
    var t = document.getElementById('toast');
    t.textContent = msg;
    t.classList.add('on');
    clearTimeout(t._h);
    t._h = setTimeout(function () { t.classList.remove('on'); }, 1600);
  }
  function copy(text, label) {
    var done = function () { toast((label || '已复制') + '：' + String(text).slice(0, 34) + (String(text).length > 34 ? '…' : '')); };
    if (navigator.clipboard && window.isSecureContext) {
      navigator.clipboard.writeText(text).then(done, function () { fallback(text, done); });
    } else fallback(text, done);
  }
  function fallback(text, done) {
    var ta = document.createElement('textarea');
    ta.value = text;
    ta.style.position = 'fixed'; ta.style.opacity = '0';
    document.body.appendChild(ta); ta.select();
    try { document.execCommand('copy'); done(); } catch (e) { alert(text); }
    document.body.removeChild(ta);
  }
  function pill(text, kind) { return '<span class="pill ' + (kind || 'idle') + '">' + esc(text) + '</span>'; }
  function shortTitle(t) {
    if (!t) return '未注明';
    return String(t)
      .replace(/博士研究生导师|博士生导师/g, '博导')
      .replace(/硕士研究生导师|硕士生导师/g, '硕导')
      .replace(/官网教师身份已核实；?/g, '')
      .slice(0, 10);
  }
  function empty(msg) { return '<div class="empty">' + esc(msg) + '</div>'; }
  function matchName(name, target) {
    if (!name || !target) return false;
    if (name === target) return true;
    if (name.indexOf(target) >= 0 || target.indexOf(name) >= 0) return true;
    return name.slice(0, 4) === target.slice(0, 4) && Math.abs(name.length - target.length) <= 8;
  }

  /* ------------------------------------------------ 派生指标 */
  var FAC = D.faculty || [];
  var FAC_TOTAL = FAC.reduce(function (s, p) { return s + p.count; }, 0);
  var FAC_KEY = FAC.reduce(function (s, p) { return s + p.key; }, 0);
  var FAC_MAIL = FAC.reduce(function (s, p) { return s + p.mail; }, 0);
  var FAC_TABLE = FAC.filter(function (p) { return p.count > 0; });
  var FAC_DOCX = FAC.filter(function (p) { return p.docxOnly; });
  var FAC_ALL = D.facultyAll || [];
  var FMAT = D.facultyMatrix || { versions: [], rows: [] };
  var FTREE = D.facultyTree || { versions: [], legacy: [] };
  var ST = D.skillState || {};
  var RESUMES = D.resumes || [];

  var OUT = D.outreach || { batches: [] };
  var BATCH = (OUT.batches || [])[0] || null;

  var DL = D.deadlines || null;
  var DL_ROWS = (DL && DL.rows) || [];
  var DL_SCHOOLS = {};
  DL_ROWS.forEach(function (r) { DL_SCHOOLS[r.school] = 1; });
  var DL_SCHOOL_N = Object.keys(DL_SCHOOLS).length;
  var DL_OPEN = DL_ROWS.filter(function (r) { var d = dayDiff(parseDate(r.end)); return d !== null && d >= 0; }).length;
  var DL_STAT_DIFF = DL && DL.statDate ? dayDiff(parseDate(DL.statDate)) : null;

  var APP = D.applications || { people: [] };
  var ACTIVE = (APP.people || []).filter(function (p) { return p.active; })[0] || (APP.people || [])[0] || null;
  var APP_SCHOOL_N = ACTIVE ? ACTIVE.schools.length : 0;
  var APP_COUNT = ACTIVE ? ACTIVE.schools.reduce(function (s, x) { return s + x.apps.length; }, 0) : 0;

  /* ------------------------------------------------ 路由 */
  var VIEWS = [
    { id: 'overview', label: '总览', icon: 'grid', count: null },
    { id: 'faculty', label: '导师匹配', icon: 'users', count: FAC_TABLE.length },
    { id: 'outreach', label: '导师联系', icon: 'mail', count: BATCH ? BATCH.total : 0 },
    { id: 'deadlines', label: '报名截止', icon: 'clock', count: DL_ROWS.length },
    { id: 'apply', label: '系统填报', icon: 'edit', count: APP_SCHOOL_N },
    { id: 'skills', label: '技能中心', icon: 'spark', count: 4 },
    { id: 'monitor', label: '运行监控', icon: 'pulse', count: null },
    { id: 'settings', label: '用户与设置', icon: 'gear', count: null },
    { id: 'runs', label: '运行记录', icon: 'history', count: (D.runs || []).length },
    { id: 'sources', label: '数据源', icon: 'db', count: null }
  ];

  var ICONS = {
    grid: '<path d="M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z"/>',
    users: '<path d="M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2"/><circle cx="9" cy="7" r="4"/><path d="M22 21v-2a4 4 0 0 0-3-3.87"/>',
    mail: '<rect x="2" y="4" width="20" height="16" rx="2"/><path d="m2 7 10 6 10-6"/>',
    clock: '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
    edit: '<path d="M12 20h9"/><path d="M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4z"/>',
    db: '<ellipse cx="12" cy="5" rx="8" ry="3"/><path d="M4 5v14c0 1.7 3.6 3 8 3s8-1.3 8-3V5"/><path d="M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3"/>',
    spark: '<path d="M12 3l1.7 5.1L19 10l-5.3 1.9L12 17l-1.7-5.1L5 10l5.3-1.9z"/><path d="M19 17l.7 2.1L22 20l-2.3.9L19 23l-.7-2.1L16 20l2.3-.9z"/>',
    gear: '<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.5 1.5 0 0 0 .3 1.7l.1.1-2.8 2.8-.1-.1a1.5 1.5 0 0 0-1.7-.3 1.5 1.5 0 0 0-1 1.4V21h-4v-.1a1.5 1.5 0 0 0-1-1.4 1.5 1.5 0 0 0-1.7.3l-.1.1-2.8-2.8.1-.1a1.5 1.5 0 0 0 .3-1.7 1.5 1.5 0 0 0-1.4-1H3v-4h.1a1.5 1.5 0 0 0 1.4-1 1.5 1.5 0 0 0-.3-1.7l-.1-.1 2.8-2.8.1.1a1.5 1.5 0 0 0 1.7.3 1.5 1.5 0 0 0 1-1.4V3h4v.1a1.5 1.5 0 0 0 1 1.4 1.5 1.5 0 0 0 1.7-.3l.1-.1 2.8 2.8-.1.1a1.5 1.5 0 0 0-.3 1.7 1.5 1.5 0 0 0 1.4 1H21v4h-.1a1.5 1.5 0 0 0-1.5 1z"/>',
    history: '<path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M12 7v5l3 2"/>',
    pulse: '<path d="M2 12h4l3-8 4 16 3-8h6"/>'
  };
  function icon(name) {
    return '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">' + (ICONS[name] || '') + '</svg>';
  }

  function renderNav() {
    var hash = (location.hash || '#overview').slice(1);
    document.getElementById('nav').innerHTML = VIEWS.map(function (v) {
      return '<a class="nav-item' + (v.id === hash ? ' active' : '') + '" href="#' + v.id + '">' +
        icon(v.icon) + '<span>' + v.label + '</span>' +
        (v.count != null ? '<span class="badge num">' + num(v.count) + '</span>' : '') + '</a>';
    }).join('');
  }

  function topbar(title, sub, right) {
    return '<div class="topbar"><div><h1>' + esc(title) + '</h1><div class="sub">' + esc(sub) + '</div></div>' +
      '<div class="topbar-right">' + (right || '') + '</div></div>';
  }

  function personChip() {
    var u = USER();
    return '<span class="chip"><span class="dot"></span>' + esc(u.name || '未指定') + ' · ' + esc(u.goal || '2027 推免') + '</span>' +
      '<a class="btn sm" href="#settings" title="切换用户 / 改路径 / 设目标">设置</a>';
  }
  function filterChip(extra) {
    var t = T(), ts = targetSchools();
    var parts = [];
    if (ts.length) parts.push('学校 ' + ts.join('、'));
    if (t.direction) parts.push('方向 ' + t.direction);
    if (t.keyOnly) parts.push('仅重点');
    if (t.mailOnly) parts.push('仅有邮箱');
    if (t.onlyOpen) parts.push('仅未截止');
    if (t.degree) parts.push(t.degree);
    if (!parts.length) return extra || '';
    return (extra ? '<span class="chip">' + esc(extra) + '</span>' : '') +
      '<span class="chip" style="border-color:#bcd9d9;background:var(--teal-soft)">目标：' + esc(parts.join(' · ')) + '</span>';
  }

  /* ------------------------------------------------ 智能建议 */
  function suggestions() {
    var u = USER(), t = u.targets || {}, out = [];
    var stale = DL_STAT_DIFF === null ? 0 : -DL_STAT_DIFF;
    if (stale > 3) {
      out.push({ id: 'dl', skill: 'pre-recommendation-deadline-tracker', title: '重查报名截止时间',
        why: '统计日 ' + (DL && DL.statDate) + '，距今已 ' + stale + ' 天，页面只计算天数不会抓取新通知',
        cmd: '用 $pre-recommendation-deadline-tracker 更新截止时间工作簿，统计日取今天，对已登记学校全量重查，保留原有五张表结构。', page: 'deadlines' });
    }
    if (!(u.searchRoots || []).length) {
      out.push({ id: 'roots', skill: 'graduate-application-autofill', title: '登记材料检索目录',
        why: u.name + ' 的检索目录为空，自动取数无法运行',
        cmd: '用 $graduate-application-autofill 把【材料目录】登记为' + u.name + '的检索目录，写入 profile.json.search_roots，不要扩大到全盘。', page: 'settings' });
    }
    (OUT.batches || []).forEach(function (b) {
      var pend = (b.counts.pending || 0) + (b.counts.sending || 0) + (b.counts.unknown || 0);
      if (pend) out.push({ id: 'mail-' + b.id, skill: 'faculty-outreach-mailer', title: '核验未决邮件',
        why: '批次「' + b.id + '」有 ' + pend + ' 封未落盘，按规则不能直接重发',
        cmd: '用 $faculty-outreach-mailer 核验批次「' + b.id + '」的未决项，只对无尝试记录者续发。', page: 'outreach' });
    });
    var ts = targetSchools();
    if (ts.length) {
      var missing = ts.filter(function (s) { return !FAC.some(function (p) { return matchName(p.school, s); }); });
      if (missing.length) out.push({ id: 'newfac', skill: 'faculty-match', title: '补全目标院校导师库',
        why: '目标院校 ' + missing.join('、') + ' 尚无结构化汇总表',
        cmd: '用 $faculty-match 检索' + missing.join('、') + '相关学院，全量收录教师并核验官网邮箱，生成 Word 与 Excel 材料。', page: 'faculty' });
    }
    if (FAC_DOCX.length) {
      out.push({ id: 'docx', skill: 'faculty-match', title: '把仅 Word 材料补成名单',
        why: FAC_DOCX.length + ' 所院校只有 Word，无法名单级筛选与批量联系',
        cmd: '用 $faculty-match 把' + FAC_DOCX.slice(0, 3).map(function (p) { return p.school; }).join('、') + '的 Word 材料补成结构化导师汇总表。', page: 'faculty' });
    }
    if (!out.length) out.push({ id: 'more', skill: 'faculty-match', title: '继续扩展导师库',
      why: '当前无紧急项，可补充目标院校教师',
      cmd: '用 $faculty-match 检索【学校】【方向】，全量收录并核验官网邮箱，生成联系材料。', page: 'skills' });
    return out.slice(0, 4);
  }

  function suggestCard(items) {
    return '<div class="card"><div class="card-hd"><h2>建议动作</h2>' +
      '<span class="hint">按当前数据与目标自动判断；复制指令后发到对话即可调用技能</span></div><div class="card-bd" style="padding:6px 18px 10px">' +
      items.map(function (i) {
        return '<div class="suggest-row"><span class="sg-skill mono">' + esc(i.skill) + '</span>' +
          '<div class="sg-body"><b>' + esc(i.title) + '</b><span>' + esc(i.why) + '</span></div>' +
          '<button class="btn sm" data-copy="' + esc(i.cmd) + '">复制</button>' +
          '<a class="btn ghost sm" href="#' + i.page + '">前往</a></div>';
      }).join('') + '</div></div>';
  }

  /* ------------------------------------------------ 总览 */
  function viewOverview() {
    var openRate = pct(DL_OPEN, DL_ROWS.length);
    var batchOk = BATCH ? (BATCH.counts.smtp_accepted || 0) + (BATCH.counts.sent || 0) : 0;

    var todos = [];
    if (DL_STAT_DIFF !== null && DL_STAT_DIFF < -14) {
      todos.push({ p: 'p1', t: '截止时间数据已过期 ' + (-DL_STAT_DIFF) + ' 天', d: '统计日 ' + (DL && DL.statDate) + '，需重新检索通知大全与官网。' });
    }
    if (ACTIVE && !(ACTIVE.searchRoots || []).length) {
      todos.push({ p: 'p1', t: '申报资料库未设置检索目录', d: '首次填写前需为 ' + ACTIVE.name + ' 指定材料检索目录，否则无法自动取数。' });
    }
    (OUT.batches || []).forEach(function (b) {
      if (!b.lines) return;
      var pend = (b.counts.pending || 0) + (b.counts.sending || 0) + (b.counts.unknown || 0);
      if (pend) todos.push({ p: 'p2', t: '邮件批次「' + b.id + '」有 ' + pend + ' 封未决', d: '未落盘的发送意图不能直接重发，需先核验页面或已发送记录。' });
    });
    var noMail = FAC_TABLE.filter(function (p) { return p.count && pct(p.mail, p.count) < 60; });
    if (noMail.length) todos.push({ p: 'p2', t: noMail.length + ' 所院校邮箱覆盖率偏低', d: noMail.map(function (p) { return p.school + ' ' + pct(p.mail, p.count) + '%'; }).join('、') });
    if (FAC_DOCX.length) todos.push({ p: 'p3', t: FAC_DOCX.length + ' 所院校仅有 Word 材料', d: '未生成结构化汇总表，无法进入名单级筛选与批量联系：' + FAC_DOCX.slice(0, 5).map(function (p) { return p.school; }).join('、') });
    var unchecked = ACTIVE ? ACTIVE.schools.reduce(function (s, x) { return s + x.apps.filter(function (a) { return a.web === 'not_checked'; }).length; }, 0) : 0;
    if (unchecked) todos.push({ p: 'p3', t: unchecked + ' 个申请为历史记录，未在线复核', d: '本地状态只证明当时填写，不能代表当前网页状态。' });
    if (!todos.length) todos.push({ p: 'p3', t: '暂无待办', d: '各模块数据齐备。' });

    // 院校总表
    var names = {};
    FAC.forEach(function (p) { names[p.school] = 1; });
    ((DL && DL.summary) || []).forEach(function (s) { names[s.school] = 1; });
    var rows = Object.keys(names).filter(inTargets).map(function (nm) {
      var fp = FAC.filter(function (p) { return p.school === nm; })[0] || null;
      var ds = ((DL && DL.summary) || []).filter(function (s) { return s.school === nm; })[0] || null;
      var dlRows = DL_ROWS.filter(function (r) { return r.school === nm; });
      var open = dlRows.filter(function (r) { var d = dayDiff(parseDate(r.end)); return d !== null && d >= 0; }).length;
      var mailStatus = null;
      (OUT.batches || []).forEach(function (b) { if (matchName(b.school, nm) || matchName(nm, b.school)) mailStatus = b; });
      var appSchool = ACTIVE ? ACTIVE.schools.filter(function (s) { return matchName(s.name, nm) || matchName(nm, s.name); })[0] : null;
      return { nm: nm, fp: fp, ds: ds, dl: dlRows.length, open: open, batch: mailStatus, app: appSchool };
    });
    rows.sort(function (a, b) { return (b.fp ? b.fp.count : 0) - (a.fp ? a.fp.count : 0); });

    var tableRows = rows.map(function (r) {
      var facCell = r.fp && r.fp.count
        ? '<b class="num">' + num(r.fp.count) + '</b> 人<span class="sub2">重点 ' + r.fp.key + ' · 邮箱 ' + pct(r.fp.mail, r.fp.count) + '%</span>'
        : (r.fp ? pill('仅 Word', 'idle') : '<span style="color:var(--muted)">—</span>');
      var mailCell = r.batch
        ? pill((r.batch.counts.smtp_accepted || 0) + (r.batch.counts.sent || 0) + ' / ' + r.batch.total, 'ok')
        : (r.fp && r.fp.hint ? pill(r.fp.hint, r.fp.hint === '未发送' ? 'bad' : 'warn') : '<span style="color:var(--muted)">未开始</span>');
      var appCell = r.app ? r.app.apps.map(function (a) { return pill(a.status, 'info'); }).join(' ') : '<span style="color:var(--muted)">—</span>';
      var dlCell = r.dl ? (r.open ? pill(r.open + ' 项未截止', 'ok') : pill(r.dl + ' 项已截止', 'bad')) : '<span style="color:var(--muted)">未收录</span>';
      return '<tr><td class="name">' + esc(r.nm) + '</td><td>' + facCell + '</td><td class="nowrap">' + mailCell + '</td><td class="nowrap">' + appCell + '</td><td class="nowrap">' + dlCell + '</td></tr>';
    }).join('');

    var near = DL_ROWS.slice().sort(function (a, b) {
      var da = parseDate(a.end), db = parseDate(b.end);
      return (da ? da - 0 : 9e15) - (db ? db - 0 : 9e15);
    });
    var upcoming = near.filter(function (r) { var d = dayDiff(parseDate(r.end)); return d !== null && d >= 0; });
    var shown = (upcoming.length ? upcoming : near.slice().reverse()).slice(0, 7);

    var nearList = shown.map(function (r) {
      var d = parseDate(r.end), n = dayDiff(d);
      var kind = n >= 0 ? 'ok' : 'bad';
      return '<div class="li"><div class="when">' + shortDate(r.end) + '</div><div class="what">' +
        '<b>' + esc(r.school) + ' · ' + esc(r.college || r.title) + '</b>' +
        '<span>' + pill(dayText(d), kind) + ' ' + esc((r.tag || '').slice(0, 24)) + '</span></div></div>';
    }).join('');

    var todoHtml = todos.slice(0, 6).map(function (t) {
      return '<div class="todo"><div class="ic ' + t.p + '">' + (t.p === 'p1' ? '!' : t.p === 'p2' ? '·' : '·') + '</div>' +
        '<div><div class="tt">' + esc(t.t) + '</div><div class="dd">' + esc(t.d) + '</div></div></div>';
    }).join('');

    return topbar('总览', '四个技能的真实产出汇总：导师库、联系进度、报名截止、申报档案', personChip()) +
      suggestCard(suggestions()) +
      '<div class="grid g4 mt14">' +
      statCard('导师库', num(FAC_TOTAL), '人', FAC_TABLE.length + ' 所院校汇总表 · ' + FAC_DOCX.length + ' 所仅 Word') +
      statCard('重点联系', num(FAC_KEY), '人', '占导师库 ' + pct(FAC_KEY, FAC_TOTAL) + '% · 邮箱覆盖 ' + pct(FAC_MAIL, FAC_TOTAL) + '%') +
      statCard('邮件已投递', BATCH ? num(batchOk) : '0', BATCH ? '/ ' + BATCH.total : '封', BATCH ? '批次 ' + BATCH.id : '尚无发送批次') +
      statCard('报名截止', num(DL_ROWS.length), '条', DL_SCHOOL_N + ' 所院校 · 当前未截止 ' + DL_OPEN + ' 条') +
      '</div>' +

      '<div class="card mt14"><div class="card-hd"><h2>申请流程</h2><span class="hint">检索 → 联系 → 填报 → 截止，四段可各自独立推进</span></div>' +
      '<div class="card-bd"><div class="flow">' +
      flowStep(1, '检索导师', 'faculty-match', FAC_TABLE.length + ' 所院校 / ' + num(FAC_TOTAL) + ' 位教师') +
      flowStep(2, '准备与发送', 'faculty-outreach-mailer', BATCH ? BATCH.total + ' 封清单 · ' + batchOk + ' 封已发出' : '尚无批次') +
      flowStep(3, '系统填报', 'graduate-application-autofill', APP_SCHOOL_N + ' 校 / ' + APP_COUNT + ' 个申请') +
      flowStep(4, '截止追踪', 'pre-recommendation-deadline-tracker', DL_SCHOOL_N + ' 所院校 / ' + DL_ROWS.length + ' 条通知') +
      '</div></div></div>' +

      '<div class="grid g23 mt14">' +
      '<div class="card"><div class="card-hd"><h2>' + (upcoming.length ? '最近截止' : '截止时间（最近记录）') + '</h2><span class="hint">按报名截止时间排序</span>' +
      '<button class="btn ghost sm" data-copy="' + esc('用 $pre-recommendation-deadline-tracker 更新 2026 预推免截止时间工作簿') + '" style="margin-left:auto">复制更新指令</button></div>' +
      '<div class="card-bd">' + (nearList || empty('没有截止记录')) + '</div></div>' +
      '<div class="card"><div class="card-hd"><h2>待处理</h2><span class="hint">依据数据现状自动生成</span></div>' +
      '<div class="card-bd">' + todoHtml + '</div></div>' +
      '</div>' +

      '<div class="card mt14"><div class="card-hd"><h2>院校总表</h2><span class="hint">' + rows.length + ' 所院校在四个模块中的覆盖情况</span></div>' +
      '<div class="tw"><table><thead><tr><th>学校 / 单位</th><th>导师库</th><th>邮件</th><th>系统填报</th><th>截止</th></tr></thead><tbody>' + tableRows + '</tbody></table></div></div>';
  }

  function statCard(k, v, unit, foot) {
    return '<div class="card stat"><div class="k">' + esc(k) + '</div><div class="v num">' + esc(v) + '<small>' + esc(unit) + '</small></div><div class="f">' + foot + '</div></div>';
  }
  function flowStep(i, t, skill, meta) {
    return '<div class="flow-step"><div class="idx num">' + i + '</div><div class="t">' + esc(t) + '</div>' +
      '<div class="d mono">' + esc(skill) + '</div><div class="m">' + esc(meta) + '</div></div>';
  }

  /* ------------------------------------------------ 导师匹配 */
  var fs = { school: '', schoolQ: '', college: '', dir: '', ver: 'all', q: '', keyOnly: false, mailOnly: false, page: 0, size: 60 };

  /* 院校搜索：校名、材料范围、以及包内学院名都可命中（输“计算机”能找到所有有计算机学院的学校） */
  function schoolUnits(p) {
    if (p._units) return p._units;
    var seen = {}, out = [];
    (p.people || []).forEach(function (x) {
      var u = String(x.u || x.s || '').trim();
      if (u && !seen[u]) { seen[u] = 1; out.push(u); }
    });
    p._units = out;
    return out;
  }
  function schoolUnitsHit(p, q) {
    if (!q) return [];
    var lq = q.toLowerCase();
    return schoolUnits(p).filter(function (u) { return u.toLowerCase().indexOf(lq) >= 0; });
  }
  function schoolHit(p, q) {
    if (!q) return true;
    var lq = q.toLowerCase();
    if (String(p.school || '').toLowerCase().indexOf(lq) >= 0) return true;
    if (String(p.scope || '').toLowerCase().indexOf(lq) >= 0) return true;
    return schoolUnitsHit(p, q).length > 0;
  }
  function hl(s, q) {
    var t = esc(s == null ? '' : s);
    if (!q) return t;
    var eq = esc(q).replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    try { return t.replace(new RegExp('(' + eq + ')', 'gi'), '<mark>$1</mark>'); } catch (e) { return t; }
  }
  function schoolRailHtml() {
    var q = String(fs.schoolQ || '').trim();
    var list = q ? FAC.filter(function (p) { return schoolHit(p, q); }) : FAC;
    var shown = list.reduce(function (s, p) { return s + (p.count || 0); }, 0);
    var allRow = '<div class="school-row' + (fs.school ? '' : ' on') + '" data-school="" title="不限学校">' +
      '<div><div class="nm">全部院校</div><div class="meta">' +
      (q ? '匹配 ' + list.length + ' 所 · 全库 ' + FAC.length + ' 所' : '合计 ' + num(FAC_TOTAL) + ' 位教师') +
      '</div></div><div class="cnt num">' + num(q ? shown : FAC_TOTAL) + '</div></div>';
    var rail = list.map(function (p) {
      var meta = p.count ? (p.key + ' 重点 · 邮箱 ' + pct(p.mail, p.count) + '%') : (p.docxCount + ' 份 Word 材料');
      var units = schoolUnitsHit(p, q);
      var byUnit = units.length && String(p.school || '').toLowerCase().indexOf(q.toLowerCase()) < 0;
      var metaHtml;
      if (byUnit) {
        metaHtml = '命中 ' + hl(units[0], q) + (units.length > 1 ? ' 等 ' + units.length + ' 个学院' : '') +
          '<span style="color:var(--muted)"> · ' + esc(meta) + '</span>';
      } else {
        metaHtml = hl(meta, q);
      }
      return '<div class="school-row' + (fs.school === p.school ? ' on' : '') + '" data-school="' + esc(p.school) + '"' +
        (units.length ? ' title="' + esc(p.school + '：' + units.join('、')) + '"' : '') + '>' +
        '<div><div class="nm">' + hl(p.school, q) + '</div><div class="meta">' + metaHtml + '</div></div>' +
        '<div class="cnt num">' + (p.count ? num(p.count) : '—') + '</div></div>';
    }).join('');
    if (!list.length) {
      rail = '<div style="padding:18px 14px;color:var(--muted);font-size:12.3px;line-height:1.7">没有匹配「' + esc(q) + '」的院校或学院。<br>试试只输两个字，如「计算机」「电气」，或点上方「全部院校」。</div>';
    }
    return allRow + rail;
  }
  function refreshSchoolRail() {
    var box = document.querySelector('.school-list');
    if (!box) return;
    box.innerHTML = schoolRailHtml();
    box.scrollTop = 0;
    var q = String(fs.schoolQ || '').trim();
    var list = q ? FAC.filter(function (p) { return schoolHit(p, q); }) : FAC;
    var hint = document.getElementById('facSchoolCount');
    if (hint) hint.textContent = q ? (list.length + ' / ' + FAC.length + ' 个') : (FAC.length + ' 个');
    var bar = box.parentNode.querySelector('.school-filter');
    if (bar) { if (q) bar.classList.add('has-q'); else bar.classList.remove('has-q'); }
  }

  /* 心意方向：支持顿号/逗号/斜杠/空格分隔的多个关键词。
     与原来的整串精确匹配不同，这里逐个命中并计分，用于排序，不用于剔除老师。 */
  function dirKeys(s) {
    return String(s || '').split(/[、,，;；\/]+|\s+/).map(function (k) { return k.trim(); })
      .filter(function (k) { return k.length >= 2; });
  }
  function matchInfo(x, keys) {
    var hay = String(x.d || '') + ' ' + String(x.u || '') + ' ' + String(x.s || '') + ' ' +
      String(x.t || '') + ' ' + String(x.r || '');
    var low = hay.toLowerCase(), hits = [];
    keys.forEach(function (k) { if (low.indexOf(k.toLowerCase()) >= 0) hits.push(k); });
    return { n: hits.length, hits: hits };
  }
  function collegeOptions() {
    var seen = {}, out = [];
    FAC.forEach(function (p) {
      if (fs.school && p.school !== fs.school) return;
      (p.people || []).forEach(function (x) {
        var c = String(x.u || '').trim();
        if (c && !seen[c]) { seen[c] = 1; out.push(c); }
      });
    });
    return out.sort();
  }
  function facRows() {
    var out = [];
    var t = T();
    var keys = dirKeys(fs.dir || t.direction);
    FAC.forEach(function (p) {
      if (fs.school && p.school !== fs.school) return;
      if (!inTargets(p.school)) return;
      if (fs.ver !== 'all' && (p.resume || '未标注') !== fs.ver) return;
      p.people.forEach(function (x) {
        if ((fs.keyOnly || t.keyOnly) && !x.k) return;
        if ((fs.mailOnly || t.mailOnly) && !x.e) return;
        if (fs.college) {
          var place = String(x.u || '') + ' ' + String(x.s || '');
          if (place.toLowerCase().indexOf(fs.college.toLowerCase()) < 0) return;
        }
        if (t.degree) {
          var hayD = (x.t + ' ' + x.d + ' ' + x.u).toLowerCase();
          if (hayD.indexOf(String(t.degree).toLowerCase()) < 0) return;
        }
        if (fs.q) {
          var hay = (x.n + ' ' + x.u + ' ' + x.s + ' ' + x.d + ' ' + x.t + ' ' + x.e).toLowerCase();
          if (hay.indexOf(fs.q.toLowerCase()) < 0) return;
        }
        out.push(x._p = { x: x, p: p, mi: matchInfo(x, keys) });
      });
    });
    if (keys.length) out.sort(function (a, b) {
      return (b.mi.n - a.mi.n) || ((b.x.k ? 1 : 0) - (a.x.k ? 1 : 0));
    });
    return out;
  }

  /* ---- 技能输出目录：按各 skill 的契约展示实际文件 ---- */
  function relPath(p) {
    var root = (CFG.paths && CFG.paths.personalRoot) || '';
    if (root && String(p).indexOf(root) === 0) {
      return String(p).slice(root.length).replace(/^[\\\/]/, '').replace(/\\/g, '/') + '/';
    }
    return String(p || '').replace(/\\/g, '/');
  }
  function baseName(p) { return String(p || '').split(/[\\\/]/).pop(); }
  function treeCard(title, hint, lines, checks) {
    return '<div class="card mt14"><div class="card-hd"><h2>' + esc(title) + '</h2>' +
      '<span class="hint" style="margin-left:auto">' + esc(hint) + '</span></div><div class="card-bd">' +
      '<pre class="tree">' + lines.join('\n') + '</pre>' +
      (checks && checks.length ? '<div class="checks">' + checks.map(function (c) {
        return pill(c.t, c.ok ? 'ok' : 'warn');
      }).join('') + '</div>' : '') + '</div></div>';
  }

  function facultyTreeCard() {
    var vers = FTREE.versions || [];
    var legacy = FTREE.legacy || [];
    var root = relPath((CFG.paths || {}).personalRoot || '个人/');
    var lines = ['<b>' + esc(root || '输出根目录') + '</b>  <i>← 技能输出根</i>'];
    vers.forEach(function (v, vi) {
      var vLast = vi === vers.length - 1;
      lines.push((vLast ? '└─ ' : '├─ ') + '<b>' + esc(v.version) + '</b>/');
      var vPre = vLast ? '   ' : '│  ';
      v.schools.forEach(function (s, si) {
        var sLast = si === v.schools.length - 1;
        lines.push(vPre + (sLast ? '└─ ' : '├─ ') + esc(s.school) + '/  <i>' + s.unitCount + ' 个学院 · ' + num(s.people) + ' 人</i>');
        var sPre = vPre + (sLast ? '   ' : '│  ');
        s.units.forEach(function (u) {
          lines.push(sPre + '├─ ' + esc(u.unit) + '/  <i>' + num(u.count) + ' 人</i>');
          var pair = [];
          if (u.xlsx) pair.push(esc(baseName(u.xlsx)));
          else pair.push('<i>缺 导师汇总.xlsx</i>');
          if (u.docx) pair.push(esc(baseName(u.docx)));
          else if (u.xlsx) pair.push('<i>缺 导师联系材料.docx</i>');
          lines.push(sPre + '│  └─ ' + pair.join(' + '));
        });
        var sm = s.summary;
        lines.push(sPre + '└─ <b>zz_总体汇总</b>/  ' + (sm
          ? '<i>' + num(sm.count) + ' 人 · 覆盖 ' + s.unitCount + ' 个学院</i>'
          : '<i>缺失：该校还没有总体汇总</i>'));
        if (sm) lines.push(sPre + '   └─ ' + esc(baseName(sm.xlsx)));
      });
    });
    if (!vers.length) lines.push('└─ <i>还没有材料按「第N版简历/大学/学院」组织</i>');
    if (legacy.length) {
      lines.push('');
      lines.push('<i>另有 ' + legacy.length + ' 个材料包仍在旧目录（口语目录名、未分层），见下方“待迁移到新契约”</i>');
    }
    lines.push('');
    lines.push('<b>技能约定</b>：根目录/第N版简历/大学名称/学院名称/{导师联系材料,导师汇总}；每校内部另设 zz_总体汇总，不按学院拆汇总文件，不生成跨校汇总');
    if (ST.ok) {
      lines.push('');
      lines.push('<i>技能登记</i>：第' + (ST.currentVersion || 1) + '版简历 = ' + esc(ST.resumeFile || '—') +
        (ST.resumeSha ? '（sha ' + esc(ST.resumeSha) + '）' : '') + ' · 布局 ' + esc(ST.layout || '—'));
      lines.push('<i>登记根目录</i>：' + esc(relPath(ST.outputRoot || '')) + (ST.summaryFolder ? ' · 汇总目录 ' + esc(ST.summaryFolder) : ''));
      if (ST.legacyQueue) lines.push('<i>技能自带遗留队列</i>：' + ST.legacyQueue + ' 份旧材料仍待分类导入');
    } else {
      lines.push('');
      lines.push('<i>未读到技能登记 state.json：版本号按文件名推断，可能滞后</i>');
    }

    var totalUnits = 0, okUnits = 0, schools = 0, covered = 0, gapPeople = 0;
    vers.forEach(function (v) {
      v.schools.forEach(function (s) {
        schools++;
        if (!s.summaryMissing) covered++;
        gapPeople += s.summaryGap || 0;
        s.units.forEach(function (u) { totalUnits++; if (u.pass === u.total) okUnits++; });
      });
    });
    var noVer = FAC_ALL.filter(function (x) { return x.contract && !x.contract.versionLayer; }).length;
    var noDocx = FAC_ALL.filter(function (x) { return x.contract && !x.contract.paired; }).length;
    var noDate = FAC_ALL.filter(function (x) { return x.contract && !x.contract.dateInName; }).length;
    return treeCard('输出目录 · 导师检索', '契约：第N版简历 / 大学 / 学院 + 每校 zz_总体汇总', lines, [
      { t: '按契约分层 ' + (FAC_ALL.length - noVer) + '/' + FAC_ALL.length, ok: FAC_ALL.length > 0 && noVer === 0 },
      { t: '学院包合规 ' + okUnits + '/' + totalUnits, ok: totalUnits > 0 && okUnits === totalUnits },
      { t: '总体汇总 ' + covered + '/' + schools + ' 校', ok: schools > 0 && covered === schools },
      { t: '汇总人数缺口 ' + num(gapPeople), ok: gapPeople === 0 },
      { t: '缺 Word ' + noDocx, ok: !noDocx },
      { t: '文件名缺日期 ' + noDate, ok: !noDate }
    ]);
  }

  /* 多学院汇总：每校各学院人数与汇总覆盖 */
  function unitRollupCard() {
    var targets = fs.school ? FAC.filter(function (p) { return p.school === fs.school; }) : FAC.filter(function (p) {
      var s = {};
      p.people.forEach(function (x) { s[x.u || '未标学院'] = 1; });
      return Object.keys(s).length > 1;
    }).slice(0, 8);
    if (!targets.length) return '';
    var blocks = targets.map(function (p) {
      var cnt = {}, keyc = {}, mailc = {};
      p.people.forEach(function (x) {
        var u = x.u || '未标学院';
        cnt[u] = (cnt[u] || 0) + 1;
        keyc[u] = (keyc[u] || 0) + (x.k ? 1 : 0);
        mailc[u] = (mailc[u] || 0) + (x.e ? 1 : 0);
      });
      var us = Object.keys(cnt).sort(function (a, b) { return cnt[b] - cnt[a]; });
      var sum = treeSummaryFor(p.school);
      var rowsHtml = us.map(function (u) {
        return '<tr><td>' + esc(u) + '</td>' +
          '<td class="n">' + num(cnt[u]) + '</td>' +
          '<td class="n">' + num(keyc[u]) + '</td>' +
          '<td class="n">' + pct(mailc[u], cnt[u]) + '%</td></tr>';
      }).join('');
      return '<div style="margin-bottom:14px">' +
        '<div style="display:flex;align-items:baseline;gap:10px;margin:0 0 6px">' +
        '<b>' + esc(p.school) + '</b><span class="hint">' + us.length + ' 个学院 · ' + num(p.count) + ' 人</span>' +
        '<span style="margin-left:auto">' + (sum === null
          ? pill('无 zz_总体汇总', 'warn')
          : pill('总体汇总 ' + num(sum) + ' 人 · 缺口 ' + num(Math.max(0, p.count - sum)), p.count - sum > 0 ? 'warn' : 'ok')) + '</span>' +
        '</div>' +
        '<table class="mini-table"><thead><tr><th>学院 / 系所</th><th class="n">人数</th><th class="n">重点</th><th class="n">邮箱可核实</th></tr></thead><tbody>' +
        rowsHtml + '</tbody></table></div>';
    }).join('');
    return '<div class="card mt14"><div class="card-hd"><h2>学院分布与汇总覆盖</h2>' +
      '<span class="hint" style="margin-left:auto">' + (fs.school ? esc(fs.school) : '多学院院校') + ' · 学院各一份，另出 zz_总体汇总 合并去重</span></div>' +
      '<div class="card-bd"><div style="max-height:420px;overflow:auto">' + blocks + '</div>' +
      '<div class="note"><b>口径：</b>技能要求每个「学院」各出一份 Word + Excel，另在该校目录内生成 <b>zz_总体汇总</b>，把各学院教师合并去重、保留学院列。汇总人数小于学院人数之和即为缺口，需要重跑该校汇总。</div></div></div>';
  }

  /* 从契约树里取某校 zz_总体汇总人数；没有则返回 null */
  function treeSummaryFor(school) {
    var vers = FTREE.versions || [];
    for (var i = 0; i < vers.length; i++) {
      var ss = vers[i].schools || [];
      for (var k = 0; k < ss.length; k++) {
        if (ss[k].school === school && !ss[k].summaryMissing) return ss[k].summaryCount;
      }
    }
    return null;
  }

  /* 旧目录待迁移清单：不改文件，只提示应落到哪个层级 */
  function legacyCard() {
    var lg = FTREE.legacy || [];
    if (!lg.length) return '';
    var rows = lg.slice(0, 12).map(function (x) {
      return '<tr><td><b>' + esc(x.school) + '</b></td>' +
        '<td class="mono" style="font-size:11px">' + esc(relPath(x.dir)) + '</td>' +
        '<td class="n">' + num(x.count) + '</td>' +
        '<td class="mono" style="font-size:11px">第N版简历/' + esc(x.school) + '/&lt;学院名&gt;/</td></tr>';
    }).join('');
    return '<div class="card mt14"><div class="card-hd"><h2>待迁移到新契约</h2>' +
      '<span class="hint" style="margin-left:auto">' + lg.length + ' 个包 · 只提示，不移动文件</span></div>' +
      '<div class="card-bd" style="padding:0 0 4px"><div class="tw" style="max-height:240px"><table class="mini-table">' +
      '<thead><tr><th>学校</th><th>当前目录</th><th class="n">人数</th><th>应迁移到</th></tr></thead><tbody>' + rows +
      '</tbody></table></div>' +
      (lg.length > 12 ? '<div class="note">仅列前 12 条，其余 ' + (lg.length - 12) + ' 条属同类情况。</div>' : '') +
      '<div class="note"><b>说明：</b>新契约要求「第N版简历/大学/学院」，旧目录是历史口语命名。工作台不会自动搬动文件；需要迁移时按学校逐批处理，并先备份原件。</div></div></div>';
  }

  function resumeMatrixCard() {
    var vers = (FMAT.versions || []).slice();
    if (!vers.length) return '';
    var rows = FMAT.rows || [];
    var head = '<tr><th>学校</th>' + vers.map(function (v) {
      return '<th>' + esc(v === '未标注' ? '未标注' : v) + '</th>';
    }).join('') + '<th>版本差距</th></tr>';
    var body = rows.map(function (r) {
      var tds = vers.map(function (v) {
        var c = r.cells[v];
        if (!c) return '<td style="color:var(--muted)">—</td>';
        return '<td><b class="num">' + num(c.count) + '</b> 人 · 合规 ' + c.pass + '/' + c.total +
          '<div style="font-size:11px;color:var(--muted)">' + esc(c.date || '') + '</div></td>';
      }).join('');
      var gap = r.missing.length ? '<span style="color:var(--warn-fg)">缺 ' + esc(r.missing.map(function (v) { return v === '未标注' ? '未标注' : v; }).join('、')) + '</span>'
        : '<span style="color:var(--ok-fg)">齐全</span>';
      return '<tr><td><b>' + esc(r.school) + '</b></td>' + tds + '<td>' + gap + '</td></tr>';
    }).join('');
    var v1 = RESUMES.filter(function (x) { return x.v1; })[0];
    return '<div class="card mt14"><div class="card-hd"><h2>简历版本 × 学校材料</h2>' +
      '<span class="hint" style="margin-left:auto">V1 = ' + esc(v1 ? v1.file : (META.resumeV1 || '—')) + (v1 && v1.sha8 ? ' · ' + esc(v1.sha8) : '') + '</span></div>' +
      '<div class="card-bd" style="padding:0 0 4px"><div class="tw" style="max-height:340px"><table class="mini-table"><thead>' + head + '</thead><tbody>' + body + '</tbody></table></div>' +
      '<div class="note" style="margin:10px 16px 14px"><b>口径：</b>技能只记录简历哈希，不记“第几版”；这里按路径/文件名里的“第N版简历”归到 V1，其余归“未标注”。换简历后旧批次不可复用，需要新批次。</div></div></div>';
  }

  function resumeListCard() {
    if (!RESUMES.length) return '';
    var body = RESUMES.map(function (r) {
      return '<tr' + (r.v1 ? ' class="on"' : '') + '><td>' + (r.v1 ? pill('V1', 'ok') + ' ' : '') + esc(r.file) +
        '<div style="font-size:11px;color:var(--muted)">' + esc(r.note || '') + '</div></td>' +
        '<td class="mono">' + esc(r.sha8 || '—') + '</td>' +
        '<td class="n">' + esc(r.date || '') + '</td>' +
        '<td class="n">' + num(r.kb) + ' KB</td></tr>';
    }).join('');
    return '<div class="card mt14"><div class="card-hd"><h2>简历版本登记</h2>' +
      '<span class="hint" style="margin-left:auto">' + RESUMES.length + ' 份 · 按哈希区分，不覆盖旧版</span></div>' +
      '<div class="card-bd" style="padding:0 0 4px"><div class="tw" style="max-height:260px"><table class="mini-table">' +
      '<thead><tr><th>文件</th><th>SHA-256 前 8 位</th><th>修改日期</th><th>大小</th></tr></thead><tbody>' + body + '</tbody></table></div>' +
      '<div class="note" style="margin:10px 16px 14px"><b>口径：</b>技能只认哈希，不认文件名里的“最终版”。只有 V1 是用户明确指定；其余保持未编号，避免把别人的简历或旧稿误当成新版本。</div></div></div>';
  }

  function outreachTreeCard() {
    var root = BATCH && BATCH.dir ? BATCH.dir.replace(/[\\\/]batches[\\\/][^\\\/]+$/, '') : '~/.codex/faculty-outreach-mailer-data';
    var lines = ['<b>' + esc(root) + '</b>',
      '├─ sender-state.json  <i>只存邮箱，不存凭据</i>',
      '├─ batch-registry/  <i>按 batch_id 哈希</i>',
      '└─ batches/'];
    var bs = OUT.batches || [];
    bs.slice(0, 3).forEach(function (b, i) {
      var last = i === Math.min(bs.length, 3) - 1;
      lines.push((last ? '   └─ ' : '   ├─ ') + esc(b.id) + '/');
      var pre = last ? '      ' : '   │  ';
      lines.push(pre + '├─ manifest.json  <i>不可覆盖</i>');
      lines.push(pre + '├─ progress.jsonl  <i>' + b.lines + ' 条，仅追加</i>');
      lines.push(pre + '└─ prepared/  <i>' + b.prepared + ' 封 .eml 预览</i>');
    });
    if (!bs.length) lines.push('   └─ <i>尚无批次</i>');
    var checks = [
      { t: '批次 ' + bs.length + ' 个', ok: bs.length > 0 },
      { t: 'manifest + progress 齐全', ok: bs.every(function (b) { return b.contract.hasProgress; }) },
      { t: '已生成 EML 预览', ok: bs.every(function (b) { return b.contract.hasPrepared; }) },
      { t: '发件账号已绑定', ok: bs.every(function (b) { return b.contract.senderAccount; }) },
      { t: '简历哈希已记录', ok: bs.every(function (b) { return b.contract.attachmentSha; }) }
    ];
    return treeCard('输出目录 · 邮件外联', 'manifest 一旦生成即不可覆盖，续发必须开新批次', lines, checks);
  }

  function deadlineTreeCard() {
    var d = DL || {};
    var lines = ['<b>' + esc(relPath(d.dir || '')) + '</b>',
      '├─ build.mjs  <i>单一生成器</i>',
      '├─ previews/  <i>渲染预览</i>',
      '└─ ' + esc(baseName(d.xlsx || '2026预推免报名截止时间汇总.xlsx')) + '  <i>' + ((d.sheets || []).length) + ' 张工作表</i>'];
    (d.sheets || []).forEach(function (s, i) {
      lines.push('   ' + (i === d.sheets.length - 1 ? '└─ ' : '├─ ') + esc(s));
    });
    var c = d.contract || {};
    return treeCard('输出目录 · 截止追踪', '只允许一份成品工作簿，禁止生成多个版本', lines, [
      { t: '目录内仅 1 份 xlsx', ok: !!c.singleXlsx },
      { t: '工作表 ≥ 5 张', ok: !!c.sheets5 },
      { t: '必需表齐全', ok: !!c.requiredSheets },
      { t: '统计日=' + (d.statDate || '—'), ok: !!c.statDateToday }
    ]);
  }

  function applyTreeCard() {
    if (!ACTIVE) return '';
    var t = ACTIVE.tree || {};
    var lines = ['<b>' + esc(relPath((APP.root || '') + '/')) + '</b>',
      '├─ registry.json  <i>人员索引</i>',
      '└─ people/' + esc(ACTIVE.id) + '/',
      '   ├─ profile.json  <i>字段与检索目录</i>',
      '   ├─ materials/index.json  <i>' + (t.materialHashes || 0) + ' 个哈希副本</i>',
      '   ├─ history/  <i>' + (t.history || 0) + ' 份快照</i>',
      '   └─ schools/'];
    var ss = ACTIVE.schools || [];
    ss.forEach(function (s, i) {
      var last = i === ss.length - 1;
      lines.push('      ' + (last ? '└─ ' : '├─ ') + esc(s.id) + '/  <i>' + esc(s.name) + '</i>');
      var pre = last ? '         ' : '      │  ';
      lines.push(pre + '├─ school.json');
      lines.push(pre + '├─ 填写记录.md' + (s.contract && s.contract.recordMd ? '' : '  <i>缺失</i>'));
      lines.push(pre + (s.contract && s.contract.files ? '├─ files/<hash>/' : '├─ <i>无 files/</i>'));
      lines.push(pre + '└─ ' + (s.contract && s.contract.evidence ? 'evidence/' : '<i>无 evidence/</i>'));
    });
    var okMd = ss.every(function (s) { return s.contract && s.contract.recordMd; });
    var okFiles = ss.every(function (s) { return s.contract && s.contract.files; });
    return treeCard('输出目录 · 系统填报', '按人员隔离、按学校归档，材料按哈希保留旧版本', lines, [
      { t: '人员 ' + (APP.people || []).length + ' 人', ok: (APP.people || []).length > 0 },
      { t: '学校 ' + ss.length + ' 所', ok: ss.length > 0 },
      { t: '填写记录.md 齐全', ok: okMd },
      { t: 'files/ 已归档', ok: okFiles },
      { t: '材料 ' + (t.materialHashes || 0) + ' 个哈希', ok: (t.materialHashes || 0) > 0 }
    ]);
  }

  function exportFaculty() {
    var rows = facRows();
    if (!rows.length) { toast('当前没有可导出的记录'); return; }
    var head = ['学校', '姓名', '学院', '系所', '职称', '官网研究方向', '个人邮箱', '命中方向数', '命中关键词', '重点联系', '方向匹配', '简历匹配', '官网来源', '核验日期'];
    var lines = [head.join(',')];
    rows.forEach(function (r) {
      var x = r.x, p = r.p;
      var cells = [p.school, x.n, x.u, x.s, x.t, x.d, x.e, r.mi.n, r.mi.hits.join('、'), x.k ? '是' : '', x.f, x.r, x.l, x.dt];
      lines.push(cells.map(function (v) {
        var s = String(v == null ? '' : v).replace(/"/g, '""');
        return '"' + s + '"';
      }).join(','));
    });
    var blob = new Blob(['\ufeff' + lines.join('\r\n')], { type: 'text/csv;charset=utf-8' });
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = '导师汇总_' + (fs.dir || '全部方向') + '_' + (fs.ver === 'all' ? '' : fs.ver + '_') + NOW.toISOString().slice(0, 10) + '.csv';
    document.body.appendChild(a); a.click(); document.body.removeChild(a);
    setTimeout(function () { URL.revokeObjectURL(a.href); }, 2000);
    toast('已导出 ' + rows.length + ' 条到 CSV');
  }

  function viewFaculty() {
    var rows = facRows();
    var pages = Math.max(1, Math.ceil(rows.length / fs.size));
    if (fs.page >= pages) fs.page = 0;
    var pageRows = rows.slice(fs.page * fs.size, fs.page * fs.size + fs.size);

    var body = pageRows.map(function (r) {
      var x = r.x, p = r.p;
      var hitTip = r.mi && r.mi.hits.length ? '<span class="chip" style="border-color:#bcd9d9;background:var(--teal-soft);margin-left:4px" title="命中心意方向：' + esc(r.mi.hits.join('、')) + '">方向 ' + r.mi.n + '</span>' : '';
      return '<tr class="' + (x.k ? 'k' : '') + '">' +
        '<td class="name"><span class="ell">' + (x.k ? '<span class="star">★</span> ' : '') + esc(x.n) + '</span></td>' +
        '<td><span class="ell" title="' + esc(p.school + ' ' + x.u) + '">' + esc(x.u || '—') + '</span>' +
        (x.s && x.s !== x.u ? '<span class="sub2 ell" title="' + esc(x.s) + '">' + esc(x.s) + '</span>' : '') + '</td>' +
        '<td><span class="ell">' + esc(shortTitle(x.t)) + '</span></td>' +
        '<td><span class="ell" title="' + esc(x.d) + '">' + esc(x.d || '—') + '</span></td>' +
        '<td class="mono"><span class="ell" title="' + esc(x.e) + '">' + (x.e ? esc(x.e) : '<span style="color:var(--muted)">未公开</span>') + '</span></td>' +
        '<td class="nowrap">' + (x.f ? pill(x.f, x.f === '高' ? 'ok' : x.f === '中' ? 'warn' : 'idle') : '<span style="color:var(--muted)">—</span>') +
        hitTip + (x.r ? '<span class="sub2 ell" title="' + esc(x.r) + '">' + esc(x.r) + '</span>' : '') + '</td>' +
        '<td>' + (x.l ? extLink(x.l, '↗', x.n + ' 官网主页\n' + safeUrl(x.l)) : '') + '</td>' +
        '</tr>';
    }).join('');

    var pkg = fs.school ? FAC.filter(function (p) { return p.school === fs.school; })[0] : null;
    var pkgCard = '';
    if (pkg) {
      var alt = (pkg.alternates || []).map(function (a) {
        return '<div class="li"><div class="when">' + a.count + ' 人</div><div class="what"><b>' + esc(a.scope || a.label) + '</b>' +
          '<span>' + esc(a.dir) + '</span><button class="btn ghost sm" data-copy="' + esc(a.xlsx) + '">复制路径</button></div></div>';
      }).join('');
      pkgCard = '<div class="card"><div class="card-hd"><h2>' + esc(pkg.school) + '</h2><span class="hint">' + esc(pkg.scope || '') + '</span>' +
        '<div style="margin-left:auto;display:flex;gap:6px">' +
        (pkg.xlsx ? '<button class="btn sm" data-copy="' + esc(pkg.xlsx) + '">复制 Excel 路径</button>' : '') +
        (pkg.docx ? '<button class="btn sm" data-copy="' + esc(pkg.docx) + '">复制 Word 路径</button>' : '') +
        '</div></div><div class="card-bd">' +
        '<div class="grid g4">' +
        statMini('收录教师', num(pkg.count), '人') + statMini('重点联系', num(pkg.key), '人') +
        statMini('邮箱可核实', num(pkg.mail), pct(pkg.mail, pkg.count) + '%') + statMini('Word 材料', num(pkg.docxCount || 0), '份') +
        '</div>' + (alt ? '<div style="margin-top:12px"><div class="hint" style="font-size:11.5px;color:var(--muted);margin-bottom:4px">同校其他版本材料</div>' + alt + '</div>' : '') +
        '</div></div>';
    }

    return topbar('导师匹配', 'faculty-match 产出的院校名单：全量收录、官网邮箱、方向与简历匹配', personChip()) +
      facultyTreeCard() +
      unitRollupCard() +
      resumeMatrixCard() +
      legacyCard() +
      resumeListCard() +
      '<div class="grid mt14 fac-grid">' +
      '<div class="card"><div class="card-hd"><h2>院校材料包</h2><span class="hint" id="facSchoolCount">' +
      (fs.schoolQ ? FAC.filter(function (p) { return schoolHit(p, fs.schoolQ); }).length + ' / ' + FAC.length + ' 个' : FAC.length + ' 个') +
      '</span></div>' +
      '<div class="school-filter' + (fs.schoolQ ? ' has-q' : '') + '"><input class="search" type="text" id="fschool" placeholder="搜院校 / 学院，如 计算机、电气" value="' + esc(fs.schoolQ) + '">' +
      '<button class="sf-x" data-clear-schoolq title="清空搜索">✕</button></div>' +
      '<div class="school-list">' + schoolRailHtml() + '</div></div>' +

      '<div style="min-width:0">' + (pkgCard ? pkgCard + '<div class="mt14"></div>' : '') +
      '<div class="card"><div class="toolbar">' +
      '<input class="search" type="text" id="fq" placeholder="搜索姓名 / 学院 / 方向 / 邮箱" value="' + esc(fs.q) + '">' +
      '<select id="fcollege" style="width:150px" title="按学院 / 系所筛选"><option value="">全部学院</option>' +
      collegeOptions().map(function (c) { return '<option value="' + esc(c) + '"' + (fs.college === c ? ' selected' : '') + '>' + esc(c) + '</option>'; }).join('') + '</select>' +
      '<input class="search" type="text" id="fdir" style="width:180px" placeholder="心意方向，多个用顿号分隔" value="' + esc(fs.dir) + '" title="多关键词命中排序，不剔除老师；留空则用设置里的目标方向">' +
      '<select id="fver" style="width:126px" title="按简历版本筛选"><option value="all">全部简历版本</option>' +
      (FMAT.versions || []).map(function (v) { return '<option value="' + esc(v) + '"' + (fs.ver === v ? ' selected' : '') + '>' + esc(v) + '</option>'; }).join('') + '</select>' +
      '<label class="check"><input type="checkbox" id="fkey"' + (fs.keyOnly ? ' checked' : '') + '> 只看重点联系</label>' +
      '<label class="check"><input type="checkbox" id="fmail"' + (fs.mailOnly ? ' checked' : '') + '> 仅含个人邮箱</label>' +
      '<button class="btn sm" data-faculty-export>导出当前结果</button>' +
      '<span class="pager sp" style="padding:0;border:0">共 <b class="num">' + num(rows.length) + '</b> 人</span>' +
      filterChip() +
      '</div>' +
      '<div class="tw" style="max-height:640px"><table class="fixed"><colgroup><col style="width:96px"><col style="width:156px"><col style="width:84px"><col><col style="width:192px"><col style="width:92px"><col style="width:48px"></colgroup><thead><tr><th>姓名</th><th>学院 / 系所</th><th>职称</th><th>官网研究方向</th><th>个人邮箱</th><th>匹配</th><th></th></tr></thead><tbody>' +
      (body || '<tr><td colspan="7">' + empty('没有符合条件的人选') + '</td></tr>') + '</tbody></table></div>' +
      pagerHtml(rows.length, fs.page, fs.size, 'fpage') + '</div></div></div>' +
      cmdCard([
        { label: '检索新院校导师', text: '用 $faculty-match 检索' + (fs.school || '【学校】') + '【学院/方向】，全量收录该范围教师，按「第N版简历/大学名称/学院名称」输出，每学院各一份 Word 和 Excel，并生成该校 zz_总体汇总。' },
        { label: '导出重点联系名单', text: '用 $faculty-match 整理' + (fs.school || '【学校】') + ' 的重点联系教师名单，给出姓名、邮箱与方向匹配依据。' }
      ]);
  }

  function statMini(k, v, f) {
    return '<div><div style="font-size:11.5px;color:var(--muted)">' + esc(k) + '</div><div style="font-size:19px;font-weight:700;color:var(--brand)" class="num">' + esc(v) + '<span style="font-size:12px;color:var(--muted);font-weight:500"> ' + esc(f) + '</span></div></div>';
  }

  function pagerHtml(total, page, size, id) {
    var pages = Math.max(1, Math.ceil(total / size));
    return '<div class="pager">第 ' + (page + 1) + ' / ' + pages + ' 页<span class="sp"></span>' +
      '<button class="btn sm" data-page="' + id + '" data-to="' + (page - 1) + '"' + (page <= 0 ? ' disabled' : '') + '>上一页</button>' +
      '<button class="btn sm" data-page="' + id + '" data-to="' + (page + 1) + '"' + (page >= pages - 1 ? ' disabled' : '') + '>下一页</button></div>';
  }

  function cmdCard(items) {
    return '<div class="card mt14"><div class="card-hd"><h2>执行指令</h2><span class="hint">复制后在对话中发出，即可调用对应技能</span></div>' +
      '<div class="card-bd" style="display:flex;flex-direction:column;gap:8px">' +
      items.map(function (i) {
        return '<div style="display:flex;gap:10px;align-items:center;justify-content:space-between;background:var(--surface-2);border:1px solid var(--line-2);border-radius:9px;padding:9px 12px">' +
          '<div style="min-width:0"><div style="font-size:12px;color:var(--muted)">' + esc(i.label) + '</div>' +
          '<div class="mono" style="font-size:12px;color:var(--ink-2);overflow:hidden;text-overflow:ellipsis;white-space:nowrap">' + esc(i.text) + '</div></div>' +
          '<button class="btn sm" data-copy="' + esc(i.text) + '">复制</button></div>';
      }).join('') + '</div></div>';
  }

  /* ------------------------------------------------ 技能中心（填参 → 生成指令 → 汇总执行） */
  var SKILLS = [
    {
      id: 'faculty-match', label: '检索导师', icon: 'users',
      desc: '按学校 + 研究方向全量收录教师，核验官网邮箱，标注匹配依据，生成 Word / Excel 联系材料。',
      fields: [
        { k: 'school', label: '目标学校（可多个）', type: 'text', ph: '如 中国科学技术大学、浙江大学', def: function () { return targetSchools()[0] || ''; } },
        { k: 'college', label: '学院 / 系所', type: 'text', ph: '如 人工智能学院；留空=全校范围', def: function () { return ''; } },
        { k: 'dir', label: '心意研究方向', type: 'text', ph: '多个用顿号，如 智能感知、目标检测', def: function (u) { return T().direction || ''; } },
        { k: 'scope', label: '收录范围', type: 'select', options: ['全量收录', '仅重点联系', '仅匹配导师'], def: function () { return '全量收录'; } },
        { k: 'ver', label: '简历版本', type: 'text', ph: '如 第1版简历', def: function () { return '第1版简历'; } },
        { k: 'out', label: '输出目录', type: 'text', ph: '留空用配置里的个人根目录', def: function () { return CFG.paths.personalRoot || ''; } }
      ]
    },
    {
      id: 'faculty-outreach-mailer', label: '导师联系邮件', icon: 'mail',
      desc: '把汇总表转成逐封任务，准备与发送分离；结果不明不重发，支持断点续发。',
      fields: [
        { k: 'school', label: '目标学校', type: 'text', ph: '如 中国科学技术大学', def: function () { return targetSchools()[0] || (BATCH ? BATCH.school : ''); } },
        { k: 'sender', label: '发件账号（当前人员）', type: 'select', opts: function (u) {
            var list = userSenders(u);
            if (!list.length) return [{ v: '', l: '未配置发件账号（请到「用户与设置」添加）' }];
            return list.map(function (s) { return { v: s.email, l: (s.label ? s.label + ' · ' : '') + s.email + (s.def ? '（默认）' : '') }; });
          }, def: function (u) { return defaultSender(u).email || ''; } },
        { k: 'resume', label: '简历附件路径', type: 'text', ph: '留空则用最近一份简历', def: function (u) { return u.resume || ''; } },
        { k: 'marker', label: '联系标记', type: 'text', ph: '如 重点联系', def: function () { return '重点联系'; } },
        { k: 'mode', label: '执行方式', type: 'select', options: ['先出预览，不要发送', '只准备清单，不发送', '预览确认后发送'], def: function () { return '先出预览，不要发送'; } }
      ]
    },
    {
      id: 'pre-recommendation-deadline-tracker', label: '报名截止追踪', icon: 'clock',
      desc: '以通知大全为统一检索源，官网补缺，按学校/学院更新 Excel 工作簿与变更记录。',
      fields: [
        { k: 'book', label: '工作簿路径', type: 'text', ph: '留空用配置里的默认路径', def: function () { return CFG.paths.deadlineXlsx || ''; } },
        { k: 'asof', label: '统计日期', type: 'text', ph: 'YYYY-MM-DD', def: function () { return NOW.toISOString().slice(0, 10); } },
        { k: 'schools', label: '学校范围', type: 'text', ph: '留空 = 已登记学校全量', def: function () { return targetSchools().join('、'); } },
        { k: 'action', label: '动作', type: 'select', options: ['全量更新', '增加学校后全量更新'], def: function () { return '全量更新'; } }
      ]
    },
    {
      id: 'graduate-application-autofill', label: '系统填报', icon: 'edit',
      desc: '按人员隔离、按学校保存档案；从登记的检索目录取数，只写草稿，冲突值进候选区。',
      fields: [
        { k: 'person', label: '申请人', type: 'select', opts: function () {
            return Object.keys(CFG.users).map(function (k) { return { v: k, l: (CFG.users[k].name || k) + '（' + k + '）' }; });
          }, def: function () { return CFG.activeUserId; } },
        { k: 'school', label: '目标学校', type: 'text', ph: '如 山东大学', def: function () { return targetSchools()[0] || ''; } },
        { k: 'roots', label: '材料检索目录', type: 'text', ph: '多个目录用顿号分隔', def: function (u) { return (u.searchRoots || []).join('、'); } },
        { k: 'root', label: '数据根目录', type: 'text', ph: '留空用当前人员的档案根', def: function (u) { return u.appRoot || ''; } },
        { k: 'mode', label: '执行方式', type: 'select', options: ['只存草稿并读回', '更新资料库，冲突待确认', '填写并提交前复核'], def: function () { return '只存草稿并读回'; } }
      ]
    }
  ];

  var TASKS_KEY = 'baoyan-workbench-tasks-v1';
  function loadTasks() {
    try { var x = JSON.parse(localStorage.getItem(TASKS_KEY) || '[]'); return Array.isArray(x) ? x : []; }
    catch (e) { return []; }
  }
  function saveTasks(t) { try { localStorage.setItem(TASKS_KEY, JSON.stringify(t)); } catch (e) { } }
  function formVal(form, k) {
    var el = form.querySelector('[data-f="' + k + '"]');
    if (!el) return '';
    return el.type === 'checkbox' ? !!el.checked : String(el.value || '').trim();
  }
  function genCmdCore(id, form) {
    var u = USER(), t = T(), v = function (k) { return formVal(form, k); };
    if (id === 'faculty-match') {
      return '用 $faculty-match 检索' + (v('school') || '【学校】') +
        (v('college') ? '的' + v('college') : '') + (v('dir') ? '，心意研究方向：' + v('dir') : '') + '，' +
        (v('scope') === '仅重点联系' ? '只收录重点联系教师' : v('scope') === '仅匹配导师' ? '只收录与简历匹配的导师' : '全量收录该范围教师，按心意方向命中数排序、命中的标重点，不剔除未命中的老师') +
        '，逐位核验官网邮箱与研究方向，按' + (u.goal || '电子信息') + '标注匹配依据，输出到' + (v('out') || '【输出目录】') +
        '。目录固定为「输出根目录/' + (v('ver') || '第N版简历') + '/大学名称/学院名称/」，每个学院各一份 导师联系材料.docx 和 导师汇总.xlsx；' +
        '每所大学目录内另建 zz_总体汇总，把该校各学院教师合并去重出一份 Word 和一份 Excel，不按学院拆汇总文件，也不生成跨校汇总。';
    }
    if (id === 'faculty-outreach-mailer') {
      return '用 $faculty-outreach-mailer 为' + (u.name || u.id) + '（' + u.id + '）的' + (v('school') || '【学校】') + '准备联系邮件，指定发件账号' + (v('sender') || '【发件账号】') +
        (v('resume') ? '，附件用 ' + v('resume') : '，附件用最近一份简历') +
        '，标记「' + (v('marker') || '重点联系') + '」，' + (v('mode') || '先出预览，不要发送') +
        '；先核验已有批次与重复收件人，结果不明的不要重发。';
    }
    if (id === 'pre-recommendation-deadline-tracker') {
      return '用 $pre-recommendation-deadline-tracker ' + (v('action') || '全量更新') +
        '，工作簿用' + (v('book') || '【工作簿路径】') + '，统计日取 ' + (v('asof') || '今天') +
        '，范围：' + (v('schools') || '已登记学校全量') +
        '；通知大全查不到时转官网，保留原有五张表结构并给出变更记录。';
    }
    return '用 $graduate-application-autofill 为' + ((CFG.users[v('person')] || u).name || '【申请人】') +
      '填写' + (v('school') || '【学校】') + '申请，人员 ID ' + (v('person') || u.id) +
      '，检索目录限定为' + (v('roots') || '【材料目录】') +
      (v('root') ? '，数据根目录 ' + v('root') : '') +
      '，网页信息与档案不一致时暂停，' + (v('mode') || '只存草稿并读回') + '。';
  }
  function taskLabel(id, form) {
    var g = function (k) { return formVal(form, k); };
    if (id === 'faculty-match') return g('school') + (g('dir') ? '-' + g('dir') : '');
    if (id === 'faculty-outreach-mailer') return g('school') + '-邮件';
    if (id === 'pre-recommendation-deadline-tracker') return '截止-' + (g('asof') || '今日');
    return g('school') + '-填报';
  }
  function genCmd(id, form) {
    var u = USER(), task = cmdQ(taskLabel(id, form)) || '默认任务', uid = cmdQ(u.id || '');
    return genCmdCore(id, form) +
      '\n[开始登记] python tools/log_run.py --phase start --skill ' + id + ' --user ' + uid +
      ' --task "' + task + '" --note "开始执行"' +
      '\n[运行后登记] python tools/log_run.py --phase end --skill ' + id + ' --user ' + uid +
      ' --task "' + task + '" --status done --note "本次结果摘要"';
  }

  function formField(sk, f, u) {
    var key = 'sk:' + CFG.activeUserId + ':' + sk.id + ':' + f.k;
    var saved = localStorage.getItem(key);
    var val = saved !== null ? saved : (f.def ? f.def(u) : '');
    if (f.type === 'check') {
      return '<label class="check"><input type="checkbox" data-f="' + f.k + '" data-skill="' + sk.id + '"' + (val === 'true' || val === true ? ' checked' : '') + '> ' + esc(f.label) + '</label>';
    }
    if (f.type === 'select') {
      var opts = f.opts ? f.opts(u) : (f.options || []);
      return '<div class="field"><label>' + esc(f.label) + '</label><select data-f="' + f.k + '" data-skill="' + sk.id + '">' +
        opts.map(function (o) {
          var vv = typeof o === 'string' ? o : o.v, ll = typeof o === 'string' ? o : o.l;
          return '<option value="' + esc(vv) + '"' + (String(val) === String(vv) ? ' selected' : '') + '>' + esc(ll) + '</option>';
        }).join('') + '</select></div>';
    }
    return '<div class="field"><label>' + esc(f.label) + '</label><input type="text" data-f="' + f.k + '" data-skill="' + sk.id +
      '" value="' + esc(val) + '" placeholder="' + esc(f.ph || '') + '"></div>';
  }

  function taskAreaHtml() {
    var tasks = loadTasks();
    var taskHtml = tasks.length ? tasks.map(function (x, i) {
      return '<div class="task-row"><span class="no num">' + (i + 1) + '</span>' +
        '<div class="task-body"><b class="mono">' + esc(x.skill) + '</b><span>' + esc(x.cmd) + '</span></div>' +
        '<button class="btn ghost sm" data-del-task="' + i + '">移除</button></div>';
    }).join('') : empty('还没有生成的指令。在上面填好基本信息，点「生成指令」即可加入这里。');
    return '<div class="card mt14" id="taskArea"><div class="card-hd"><h2>待执行指令</h2>' +
      '<span class="hint">' + tasks.length + ' 条 · 顺序即执行顺序</span>' +
      '<div style="margin-left:auto;display:flex;gap:6px">' +
      (tasks.length ? '<button class="btn primary sm" data-copy="' + esc(tasks.map(function (x, i) { return (i + 1) + '. ' + x.cmd; }).join('\n\n')) + '">复制全部</button>' +
        '<button class="btn sm" data-clear-tasks>清空</button>' : '') + '</div></div>' +
      '<div class="card-bd" style="padding:6px 18px 12px">' + taskHtml + '</div></div>';
  }

  function refreshTaskArea() {
    var host = document.getElementById('taskArea');
    if (host) host.outerHTML = taskAreaHtml();
  }

  function viewSkills() {
    var u = USER(), sug = suggestions();
    var cards = SKILLS.map(function (sk) {
      var s = sug.filter(function (x) { return x.skill === sk.id; })[0];
      return '<div class="card skill" data-card="' + sk.id + '"><div class="card-hd">' + icon(sk.icon) +
        '<h2>' + esc(sk.label) + '</h2>' + (s ? pill('建议优先', 'warn') : pill('可用', 'idle')) +
        '<span class="hint mono" style="margin-left:auto">' + esc(sk.id) + '</span></div>' +
        '<div class="card-bd"><div class="skill-desc">' + esc(sk.desc) + '</div>' +
        (s ? '<div class="skill-why"><b>建议：</b>' + esc(s.title) + ' — ' + esc(s.why) + '</div>' : '') +
        '<div class="form-grid">' + sk.fields.map(function (f) { return formField(sk, f, u); }).join('') + '</div>' +
        '<div class="skill-actions"><button class="btn primary sm" data-gen="' + sk.id + '">生成指令</button>' +
        '<button class="btn sm" data-copy-gen="' + sk.id + '">复制这条</button>' +
        '<span class="hint" style="margin-left:auto">输入自动保存</span></div>' +
        '<textarea class="cmd-out" data-out="' + sk.id + '" rows="3" placeholder="点「生成指令」后显示完整指令，可复制粘贴到对话执行"></textarea>' +
        '</div></div>';
    }).join('');

    return topbar('技能中心', '填基本信息 → 生成指令 → 复制回对话执行（当前：' + esc(u.name) + '）', personChip()) +
      '<div class="note info"><b>怎么用：</b>这是离线页面，不能自己启动技能。在下面填好参数（会自动保存），点「生成指令」，' +
      '再到底部「待执行指令」一键复制全部，粘贴到 WorkBuddy 对话发给我，我就按指令调用对应技能工作。</div>' +
      '<div class="grid g2">' + cards + '</div>' + taskAreaHtml();
  }

  /* ------------------------------------------------ 导师联系 */
  var os = { batch: 0 };

  function viewOutreach() {
    var batches = OUT.batches || [];
    if (!batches.length) return topbar('导师联系', 'faculty-outreach-mailer 批次与进度', personChip()) + '<div class="card"><div class="card-bd">' + empty('尚无发送批次') + '</div></div>';
    var b = batches[Math.min(os.batch, batches.length - 1)];
    var c = b.counts || {};
    var okCount = (c.smtp_accepted || 0) + (c.sent || 0);
    var pend = (c.pending || 0) + (c.sending || 0) + (c.unknown || 0);

    var tabs = batches.map(function (x, i) {
      return '<button class="' + (i === os.batch ? 'on' : '') + '" data-batch="' + i + '">批次 ' + (i + 1) + ' · ' + x.total + ' 封</button>';
    }).join('');

    var body = b.records.map(function (r) {
      var map = { smtp_accepted: ['SMTP 已接收', 'ok'], sent: ['已发送', 'ok'], pending: ['待发送', 'idle'], sending: ['发送中（未落盘）', 'warn'], unknown: ['结果未知', 'warn'], failed: ['失败', 'bad'], skipped: ['已跳过', 'idle'] };
      var st = map[r.state] || [r.state, 'idle'];
      return '<tr><td class="num nowrap">' + esc(r.no) + '</td><td class="name nowrap">' + esc(r.name) + '</td>' +
        '<td class="nowrap">' + esc(r.unit || '—') + '</td>' +
        '<td class="mono nowrap">' + esc(r.email) + '</td>' +
        '<td class="nowrap">' + pill(st[0], st[1]) + '</td>' +
        '<td class="nowrap" style="color:var(--muted)">' + esc(r.time || '—') + '</td></tr>';
    }).join('');

    var headStats = '<div class="grid g4">' +
      statCard('清单人数', num(b.total), '封', '匹配总数 ' + num(b.matchingTotal || b.total) + ' · 可发送 ' + num(b.sendable)) +
      statCard('已发出', num(okCount), '封', 'SMTP 接收即视为已投递，不代表老师已读') +
      statCard(b.lines ? '未决' : '待发送', num(pend), '封', b.lines ? (pend ? '需先核验再决定是否续发' : '无未决项') : '该批次尚无发送记录') +
      statCard('跳过', num(b.skipped || 0), '封', '无效邮箱或正文缺失者不入清单') +
      '</div>';

    var authLine = b.resend ? pill('用户已授权重发', 'warn') : pill('未授权重发', 'idle');

    return topbar('导师联系', '逐封发送任务：准备与发送分离，结果不明绝不重发', personChip()) +
      outreachTreeCard() +
      headStats +
      (function () {
        var su = USER(), list = userSenders(su);
        return '<div class="note mt14"><b>当前人员（' + esc(su.name || su.id) + '）的账号：</b>' +
          (list.length ? list.map(function (s) {
            return esc(s.email) + (s.def ? '（默认）' : '') + (s.label ? ' · ' + esc(s.label) : '');
          }).join('；') : '未配置') +
          '<span>批次里的账号是历史快照；要发送时请在「技能中心」选择本次使用的账号，工作台不会自动轮换账号。</span></div>';
      })() +
      '<div class="card mt14"><div class="card-hd"><h2>批次</h2><div class="seg">' + tabs + '</div>' +
      '<span class="hint" style="margin-left:auto">' + authLine + '</span></div>' +
      '<div class="card-bd"><div class="grid g4">' +
      statMini('批次发件账号', b.sender, '') + statMini('目标院校', b.school, '') +
      statMini('正文日期', b.date, '') + statMini('附件', b.attachment, '') +
      '</div>' +
      '<div style="margin-top:12px;display:flex;gap:8px;flex-wrap:wrap">' +
      '<span class="chip">主题：' + esc(b.subject) + '</span>' +
      '<span class="chip">范围：' + esc(b.scope || '—') + '</span>' +
      '<span class="chip">标记：' + esc(b.marker || '—') + '</span>' +
      '<button class="btn sm" data-copy="' + esc(b.source) + '">复制来源文档路径</button>' +
      '</div>' +
      '<div style="margin-top:14px"><div class="bar"><i style="width:' + pct(okCount, b.total) + '%"></i></div>' +
      '<div style="font-size:11.5px;color:var(--muted);margin-top:5px">已发出 ' + okCount + ' / ' + b.total + '（' + pct(okCount, b.total) + '%）</div></div>' +
      '</div></div>' +
      (pend ? '<div class="note mt14"><b>断点提醒：</b>' + pend + ' 封处于未决状态（pending / sending / unknown）。按技能规则，未落盘的发送意图不能直接重发；先核验页面或已发送记录，确认后才从未尝试项继续。</div>' : '') +
      '<div class="card mt14"><div class="card-hd"><h2>收件人清单</h2><span class="hint">' + b.id + '</span></div>' +
      '<div class="tw"><table><thead><tr><th>序号</th><th>姓名</th><th>单位</th><th>邮箱</th><th>状态</th><th>记录时间</th></tr></thead><tbody>' + body + '</tbody></table></div></div>' +
      cmdCard([
        { label: '续发（仅未尝试项）', text: '用 $faculty-outreach-mailer 继续发送' + b.school + '批次「' + b.id + '」，先核验未决项，只对无尝试记录者续发。' },
        { label: '新建批次', text: '用 $faculty-outreach-mailer 为' + b.school + '准备新的发送批次，使用当前简历附件，先出预览不要发送。' }
      ]);
  }

  /* ------------------------------------------------ 报名截止 */
  var ds = { school: '', status: 'all', q: '', page: 0, size: 80 };

  function deadlineRows() {
    var t = T();
    return DL_ROWS.filter(function (r) {
      var d = dayDiff(parseDate(r.end));
      if (ds.school && r.school !== ds.school) return false;
      if (!inTargets(r.school)) return false;
      if (t.onlyOpen && !(d !== null && d >= 0)) return false;
      if (ds.status === 'open' && !(d !== null && d >= 0)) return false;
      if (ds.status === 'closed' && !(d !== null && d < 0)) return false;
      if (ds.q) {
        var hay = (r.school + ' ' + r.college + ' ' + r.title + ' ' + r.tag).toLowerCase();
        if (hay.indexOf(ds.q.toLowerCase()) < 0) return false;
      }
      return true;
    }).sort(function (a, b) {
      var da = parseDate(a.end), db = parseDate(b.end);
      return (db ? db - 0 : 0) - (da ? da - 0 : 0);
    });
  }

  function viewDeadlines() {
    if (!DL) return topbar('报名截止', 'pre-recommendation-deadline-tracker', personChip()) + '<div class="card"><div class="card-bd">' + empty('未找到截止时间工作簿') + '</div></div>';
    var rows = deadlineRows();
    var pages = Math.max(1, Math.ceil(rows.length / ds.size));
    if (ds.page >= pages) ds.page = 0;

    var schools = Object.keys(DL_SCHOOLS).sort();
    var summary = ((DL && DL.summary) || []).slice().sort(function (a, b) {
      return (+b.open || 0) - (+a.open || 0);
    });
    var cards = summary.map(function (s) {
      var dlRows = DL_ROWS.filter(function (r) { return r.school === s.school; });
      var open = dlRows.filter(function (r) { var d = dayDiff(parseDate(r.end)); return d !== null && d >= 0; }).length;
      var total = +s.total || dlRows.length;
      var earliest = dlRows.map(function (r) { return parseDate(r.end); }).filter(Boolean).sort(function (a, b) { return a - b; })[0];
      var badge = !total ? pill('未收录', 'idle') : open ? pill('有未截止', 'ok') : pill('全部截止', 'bad');
      return '<div class="card" style="padding:13px 15px;cursor:pointer" data-school="' + esc(s.school) + '">' +
        '<div style="display:flex;align-items:center;gap:8px"><b style="font-size:13px;color:var(--ink)" class="ell">' + esc(s.school) + '</b>' +
        badge + '</div>' +
        '<div style="display:flex;flex-wrap:wrap;gap:3px 13px;margin-top:8px;font-size:11.8px;color:var(--ink-2)">' +
        '<span style="white-space:nowrap">通知 <b class="num">' + total + '</b></span>' +
        '<span style="white-space:nowrap">未截止 <b class="num">' + open + '</b></span>' +
        '<span style="white-space:nowrap">' + (earliest ? '最早 ' + shortDate(earliest) : '未检索到') + '</span></div></div>';
    }).join('');

    var tbody = rows.slice(ds.page * ds.size, ds.page * ds.size + ds.size).map(function (r) {
      var d = parseDate(r.end), n = dayDiff(d);
      var kind = n === null ? 'idle' : n >= 0 ? 'ok' : 'bad';
      return '<tr><td class="name">' + esc(r.school) + '</td>' +
        '<td><span class="truncate" title="' + esc(r.college) + '">' + esc(r.college || '—') + '</span></td>' +
        '<td class="nowrap num">' + esc(shortDate(r.end)) + '</td>' +
        '<td class="nowrap">' + pill(dayText(d), kind) + '</td>' +
        '<td class="nowrap">' + esc((r.tag || '').slice(0, 18)) + '</td>' +
        '<td class="nowrap">' + extLink(r.link, '通知', r.school + (r.college ? ' · ' + r.college : '') + ' 通知原文\n' + safeUrl(r.link)) +
        extLink(r.entry, '报名', '报名系统\n' + safeUrl(r.entry)) +
        extLink(siteRoot(r.link), '官网', hostOf(r.link) + ' 首页') + '</td></tr>';
    }).join('');

    var banner = DL_STAT_DIFF !== null && DL_STAT_DIFF < -3
      ? '<div class="note"><b>数据统计日为 ' + esc((DL && DL.statDate) || '—') + '（距今 ' + (-DL_STAT_DIFF) + ' 天）。</b>“截止状态”列为原表口径；本页“剩 N 天 / 已截止 N 天”按读取当天日期实时计算，过期数据请先重跑更新。</div>'
      : '';

    return topbar('报名截止', '以“通知大全”为统一检索源，按学校/学院展开的预推免截止清单', personChip()) +
      deadlineTreeCard() +
      banner +
      '<div class="grid g4">' +
      statCard('通知条目', num(DL_ROWS.length), '条', DL_SCHOOL_N + ' 所院校 / 单位') +
      statCard('当前未截止', num(DL_OPEN), '条', '按实时日期计算') +
      statCard('统计日期', esc((DL && DL.statDate) || '—'), '', '工作簿口径：' + esc((DL && DL.mtime) || '')) +
      statCard('最快到期', (function () {
        var fut = DL_ROWS.map(function (r) { return { r: r, d: dayDiff(parseDate(r.end)) }; }).filter(function (x) { return x.d !== null && x.d >= 0; }).sort(function (a, b) { return a.d - b.d; })[0];
        return fut ? (fut.d === 0 ? '今天' : fut.d + ' 天') : '已全部截止';
      })(), '', '最近的未截止项目') +
      '</div>' +
      '<div class="card mt14"><div class="card-hd"><h2>学校汇总</h2><span class="hint">点击卡片可筛选下方清单</span></div>' +
      '<div class="card-bd"><div class="grid g4" style="gap:10px">' + (cards || empty('无汇总数据')) + '</div></div></div>' +
      '<div class="card mt14"><div class="toolbar">' +
      '<select id="dschool"><option value="">全部院校</option>' + schools.map(function (s) {
        return '<option value="' + esc(s) + '"' + (ds.school === s ? ' selected' : '') + '>' + esc(s) + '</option>';
      }).join('') + '</select>' +
      '<div class="seg"><button data-status="all" class="' + (ds.status === 'all' ? 'on' : '') + '">全部</button>' +
      '<button data-status="open" class="' + (ds.status === 'open' ? 'on' : '') + '">未截止</button>' +
      '<button data-status="closed" class="' + (ds.status === 'closed' ? 'on' : '') + '">已截止</button></div>' +
      '<input class="search" type="text" id="dq" placeholder="搜索学院 / 通知标题" value="' + esc(ds.q) + '">' +
      '<span class="pager sp" style="padding:0;border:0">共 <b class="num">' + num(rows.length) + '</b> 条</span>' + filterChip() + '</div>' +
      '<div class="tw" style="max-height:600px"><table><thead><tr><th>学校</th><th>学院 / 研究所</th><th>报名截止</th><th>状态</th><th>批次</th><th title="通知＝原文，报名＝报名系统，官网＝该学院/学校站点首页">链接</th></tr></thead><tbody>' +
      (tbody || '<tr><td colspan="6">' + empty('没有符合条件的记录') + '</td></tr>') + '</tbody></table></div>' +
      pagerHtml(rows.length, ds.page, ds.size, 'dpage') +
      '<div class="note" style="padding:8px 16px 12px">链接点一次即自动复制；新标签被拦或显示空白时，直接粘贴到地址栏即可打开。「官网」按通知所在域名跳到该学院 / 学校站点首页。</div></div>' +
      cmdCard([
        { label: '更新截止时间', text: '用 $pre-recommendation-deadline-tracker 更新截止时间工作簿，统计日取今天，保留原有五张表结构。' },
        { label: '增加学校', text: '用 $pre-recommendation-deadline-tracker 加上【学校】并全量更新。' }
      ]);
  }

  /* ------------------------------------------------ 系统填报 */
  var APP_STATUS = {
    historical_import: '历史导入', source_archived: '来源归档', draft: '草稿',
    '草稿': '草稿', '已提交': '已提交', '未提交': '未提交'
  };
  function appStatus(s) { return APP_STATUS[s] || s || '未知'; }

  function viewApply() {
    if (!ACTIVE) return topbar('系统填报', 'graduate-application-autofill', personChip()) + '<div class="card"><div class="card-bd">' + empty('未找到人员档案') + '</div></div>';
    var schools = ACTIVE.schools.map(function (s) {
      var apps = s.apps.map(function (a) {
        var pending = a.pending.length ? '<div class="note" style="margin:8px 0 0"><b>未解决：</b>' + esc(a.pending[0]) + '</div>' : '';
        var title = a.college || (a.id.indexOf('shared') >= 0 ? '共享参考资料' : a.id);
        return '<div style="border:1px solid var(--line-2);border-radius:10px;padding:12px 14px;margin-bottom:10px;background:var(--surface-2)">' +
          '<div style="display:flex;align-items:center;gap:8px;flex-wrap:wrap">' +
          '<b style="font-size:13px">' + esc(title) + '</b>' +
          pill(appStatus(a.status), 'info') +
          (a.web === 'not_checked' ? pill('未在线复核', 'warn') : pill('已复核', 'ok')) +
          '<span style="margin-left:auto;font-size:11.5px;color:var(--muted)" class="mono">' + esc(a.id) + '</span></div>' +
          '<div style="display:flex;gap:16px;margin-top:7px;font-size:12px;color:var(--ink-2);flex-wrap:wrap">' +
          '<span>专业：' + esc(a.major || '—') + '</span>' +
          '<span>层次：' + esc(a.degree || '未注明') + '</span>' +
          '<span>报名号：' + esc(a.reg || '—') + '</span>' +
          '<span>字段 ' + a.fields + ' · 记录 ' + a.records + '</span>' +
          (a.batch ? '<span>批次：' + esc(a.batch) + '</span>' : '') +
          '</div>' + pending + '</div>';
      }).join('');
      return '<div class="card"><div class="card-hd"><h2>' + esc(s.name) + '</h2>' +
        '<span class="hint">' + s.apps.length + ' 个申请 · 附件 ' + s.attachments + ' · 待检查 ' + s.pendingReviews + '</span></div>' +
        '<div class="card-bd">' + apps + '</div></div>';
    }).join('');

    var roots = (ACTIVE.searchRoots || []);
    var fieldRate = pct(ACTIVE.fieldsFilled, ACTIVE.fieldsTotal);

    return topbar('系统填报', '按人员隔离、按学校保存的申请档案：字段来源、草稿状态与待同步项', personChip()) +
      applyTreeCard() +
      '<div class="grid g4">' +
      statCard('申请人', ACTIVE.name, '', (roots.length ? '检索目录 ' + roots.length + ' 个' : '检索目录未设置')) +
      statCard('个人字段库', num(ACTIVE.fieldsTotal), '项', '已填 ' + ACTIVE.fieldsFilled + ' · 已确认 ' + ACTIVE.fieldsConfirmed) +
      statCard('申请院校', num(APP_SCHOOL_N), '所', APP_COUNT + ' 个申请记录') +
      statCard('字段完整度', fieldRate + '%', '', '历史导入值需在线复核后才算确认') +
      '</div>' +
      (roots.length ? '' : '<div class="note mt14"><b>检索目录未设置：</b>首次为 ' + esc(ACTIVE.name) + ' 建库前需指定材料目录，否则无法从本地材料取数补全字段。</div>') +
      '<div class="grid mt14" style="grid-template-columns:minmax(0,1fr) 330px;align-items:start">' +
      '<div class="grid" style="gap:14px">' + schools + '</div>' +
      '<div class="card"><div class="card-hd"><h2>人员与档案</h2></div><div class="card-bd" style="padding:6px 18px 16px">' +
      kv('人员 ID', '<b class="mono">' + esc(ACTIVE.id) + '</b><span>' + esc(ACTIVE.name) + '</span>') +
      kv('数据根目录', '<b class="mono" style="font-size:11.5px;word-break:break-all;white-space:normal;line-height:1.5">' + esc(APP.root) + '</b>' +
        '<button class="btn ghost sm" style="padding-left:0" data-copy="' + esc(APP.root) + '">复制路径</button>') +
      kv('检索目录', '<b style="font-size:12px">' + (roots.length ? esc(roots.join('、')) : '未设置') + '</b><span>仅这些目录允许检索材料</span>') +
      kv('字段来源', '<b style="font-size:12px">历史导入 ' + ACTIVE.fieldsFilled + ' 项</b><span>全部标记 historical，需在线复核</span>') +
      '</div></div></div>' +
      cmdCard([
        { label: '填写新申请（只存草稿）', text: '用 $graduate-application-autofill 为' + ACTIVE.name + '填写【学校】申请，材料目录用已登记的检索目录，只保存草稿并读回复核。' },
        { label: '更新资料库', text: '用 $graduate-application-autofill 按这份新材料更新' + ACTIVE.name + '的资料库，冲突值放候选区等我确认。' }
      ]);
  }

  function kv(k, v) {
    return '<div class="kv"><div class="kv-k">' + esc(k) + '</div>' +
      '<div class="kv-v">' + v + '</div></div>';
  }

  /* ------------------------------------------------ 用户与设置 */
  function cinput(id, label, val, ph) {
    return '<div class="field"><label>' + esc(label) + '</label><input type="text" id="' + id +
      '" value="' + esc(val || '') + '" placeholder="' + esc(ph || '') + '"></div>';
  }
  function cfgVal(id) {
    var el = document.getElementById(id);
    return el ? String(el.value || '').trim() : null;
  }
  function cfgChecked(id) {
    var el = document.getElementById(id);
    return !!(el && el.checked);
  }
  function splitList(s) {
    return String(s || '').split(/[,，、;；\n]/).map(function (x) { return x.trim(); }).filter(Boolean);
  }
  function saveSettingsFromDom() {
    if (!document.getElementById('cfg-name')) return;
    var u = CFG.users[CFG.activeUserId];
    if (!u) return;
    u.name = cfgVal('cfg-name') || u.name;
    u.appRoot = cfgVal('cfg-appRoot') || '';
    u.searchRoots = splitList(cfgVal('cfg-roots'));
    u.sender = defaultSender(u).email || '';
    u.resume = cfgVal('cfg-resume') || '';
    u.goal = cfgVal('cfg-goal') || '';
    u.targets = {
      schools: splitList(cfgVal('cfg-target-schools')),
      direction: cfgVal('cfg-target-direction') || '',
      degree: cfgVal('cfg-target-degree') || '',
      keyOnly: cfgChecked('cfg-target-key'),
      mailOnly: cfgChecked('cfg-target-mail'),
      onlyOpen: cfgChecked('cfg-target-open')
    };
    ['personalRoot', 'appRoot', 'outreachRoot', 'deadlineXlsx'].forEach(function (k) {
      var v = cfgVal('cfg-p-' + k);
      if (v !== null) CFG.paths[k] = v;
    });
    saveCfg();
  }
  function exportCfgText() {
    var c = Object.assign({ schema_version: 1, note: '由工作台「用户与设置」导出；覆盖项目根目录 config.json 后，更新数据.bat 按此路径取数。' }, CFG);
    return JSON.stringify(c, null, 2);
  }

  function senderRowsHtml(u) {
    var list = userSenders(u);
    if (!list.length) return '<div class="hint">还没有发件账号。先在下面添加一个邮箱。</div>';
    return list.map(function (s, i) {
      return '<div class="li"><div class="when">' + (s.def ? pill('默认', 'ok') : pill('备用', 'idle')) + '</div>' +
        '<div class="what" style="flex:1"><b class="mono">' + esc(s.email) + '</b>' +
        '<span>' + esc(s.label || '未备注') + '</span></div>' +
        '<div style="display:flex;gap:6px;flex:none">' +
        (s.def ? '' : '<button class="btn ghost sm" data-sender-def="' + i + '">设为默认</button>') +
        '<button class="btn ghost sm" data-sender-del="' + i + '">删除</button></div></div>';
    }).join('');
  }

  function viewSettings() {
    var u = USER(), ids = Object.keys(CFG.users);
    var userOpts = ids.map(function (k) {
      return '<option value="' + esc(k) + '"' + (k === CFG.activeUserId ? ' selected' : '') + '>' +
        esc(CFG.users[k].name || k) + '（' + esc(k) + '）</option>';
    }).join('');
    var p = CFG.paths, t = u.targets || {};

    return topbar('用户与设置', '切换人员、改存储位置、填该人员的信息与目标筛选条件', personChip()) +
      '<div class="note info"><b>配置放在哪：</b>页面里的改动保存在本机浏览器，立即生效。点「导出 config.json」把内容复制到项目根目录的同名文件，' +
      '下次双击「更新数据.bat」就会按新路径取数。切换人员只会改变筛选与指令里的信息，不会改写任何技能原文件。</div>' +

      '<div class="card"><div class="card-hd"><h2>当前人员</h2>' +
      '<select id="userSwitch" style="margin-left:auto;min-width:240px">' + userOpts + '</select></div>' +
      '<div class="card-bd"><div class="form-grid g3">' +
      cinput('cfg-name', '姓名', u.name, '用于生成指令') +
      cinput('cfg-appRoot', '申报数据根目录', u.appRoot, 'D:/…/申请系统自动填写') +
      cinput('cfg-goal', '目标 / 方向概述', u.goal, '2027 推免 · 电子信息') +
      cinput('cfg-roots', '材料检索目录', (u.searchRoots || []).join('、'), '多个目录用顿号分隔；留空表示未设置') +
      cinput('cfg-resume', '简历附件路径', u.resume, '留空则指令里写「最近一份简历」') +
      '</div><div class="hint mt14">人员 ID：<b class="mono">' + esc(CFG.activeUserId) + '</b>；新增人员请先填下方的 ID 再点「新增人员」。</div></div></div>' +

      '<div class="card mt14"><div class="card-hd"><h2>发件账号（当前人员）</h2>' +
      '<span class="hint">' + userSenders(u).length + ' 个 · 默认：' + esc(defaultSender(u).email || '未设置') + '</span></div>' +
      '<div class="card-bd">' + senderRowsHtml(u) +
      '<div class="form-grid g3 mt14">' +
      cinput('cfg-new-sender', '新增邮箱', '', '如 186…@163.com') +
      cinput('cfg-new-sender-label', '账号备注', '', '如 目标院校联系 / 备用') +
      '</div>' +
      '<div style="display:flex;gap:8px;margin-top:10px;flex-wrap:wrap">' +
      '<button class="btn primary sm" data-add-sender>添加账号</button>' +
      '</div>' +
      '<div class="note mt14" style="margin-top:12px"><b>说明：</b>账号按人员隔离，切换人员后会显示各自账号。技能中心生成指令时会让你明确选择其中一个账号；' +
      '工作台不会自动轮换账号，认证失败或受限时应停止，不换号规避。</div>' +
      '</div></div>' +

      '<div class="card mt14"><div class="card-hd"><h2>目标筛选</h2><span class="hint">影响导师匹配、报名截止、总览与生成指令；不修改源数据</span></div>' +
      '<div class="card-bd"><div class="form-grid g3">' +
      cinput('cfg-target-schools', '目标学校', (t.schools || []).join('、'), '留空 = 全部；多校用顿号分隔') +
      cinput('cfg-target-direction', '目标方向 / 关键词', t.direction, '如 电子信息、控制、人工智能') +
      cinput('cfg-target-degree', '层次关键词', t.degree, '如 博士 / 硕士') +
      '</div><div style="display:flex;gap:18px;margin-top:12px;flex-wrap:wrap">' +
      '<label class="check"><input type="checkbox" id="cfg-target-key"' + (t.keyOnly ? ' checked' : '') + '> 导师只看重点联系</label>' +
      '<label class="check"><input type="checkbox" id="cfg-target-mail"' + (t.mailOnly ? ' checked' : '') + '> 导师仅已有邮箱</label>' +
      '<label class="check"><input type="checkbox" id="cfg-target-open"' + (t.onlyOpen ? ' checked' : '') + '> 截止只看未截止</label>' +
      '</div></div></div>' +

      '<div class="card mt14"><div class="card-hd"><h2>四个技能的数据路径</h2><span class="hint">导出到 config.json 后供「更新数据.bat」读取</span></div>' +
      '<div class="card-bd"><div class="form-grid g2">' +
      cinput('cfg-p-personalRoot', '导师材料根目录', p.personalRoot, 'D:/导师材料/第1版简历') +
      cinput('cfg-p-appRoot', '申报档案根目录', p.appRoot, 'D:/…/申请系统自动填写') +
      cinput('cfg-p-outreachRoot', '邮件数据目录', p.outreachRoot, '~/.codex/faculty-outreach-mailer-data') +
      cinput('cfg-p-deadlineXlsx', '截止时间工作簿', p.deadlineXlsx, '…/2026预推免报名截止时间汇总.xlsx') +
      '</div></div></div>' +

      '<div class="card mt14"><div class="card-hd"><h2>应用配置</h2></div><div class="card-bd">' +
      '<div style="display:flex;gap:8px;flex-wrap:wrap">' +
      '<button class="btn primary sm" data-save-cfg>保存设置</button>' +
      '<button class="btn sm" data-export-cfg>导出 config.json</button>' +
      '<button class="btn sm" data-add-user>新增人员</button>' +
      '<button class="btn sm" data-del-user>删除当前人员</button>' +
      '<button class="btn sm" data-reset-cfg>恢复默认</button>' +
      '<input type="text" id="cfg-new-id" placeholder="新人员 ID，如 zhang-san" style="width:180px">' +
      '</div><textarea class="cmd-out mt14" id="cfg-export" rows="10" placeholder="点「导出 config.json」后显示完整内容，复制并覆盖项目根目录 config.json"></textarea>' +
      '<div class="hint" style="margin-top:8px">最近保存：' + esc(CFG.updatedAt || '尚未修改') + '</div>' +
      '</div></div>' +

      '<div class="card mt14"><div class="card-hd"><h2>截止时间多久更新一次？</h2></div><div class="card-bd">' +
      '<div class="li"><div class="when">打开页面</div><div class="what"><b>只重算天数，不抓取新数据</b>' +
      '<span>页面里的「剩 N 天 / 已截止 N 天」按当天日期实时算；底层 446 条记录仍是工作簿里的快照。</span></div></div>' +
      '<div class="li"><div class="when">更新数据.bat</div><div class="what"><b>重新读取本地文件</b>' +
      '<span>把导师表、邮件进度、截止工作簿、申报档案重新抽成 workbench-data.js；不会上网检索。</span></div></div>' +
      '<div class="li"><div class="when">真正更新截止</div><div class="what"><b>运行 pre-recommendation-deadline-tracker</b>' +
      '<span>到通知大全与官网重查，写入新的工作簿，再同步数据，页面才会显示新通知。当前统计日：' + esc((DL && DL.statDate) || '—') + '</span></div></div>' +
      '<div class="li"><div class="when">启动工作台.bat</div><div class="what"><b>在线模式：一键同步 + 运行留痕</b>' +
      '<span>双击后浏览器自动打开 127.0.0.1:8765，顶部出现同步条；源数据有变动会提示，点「立即同步数据」即刻重建；每次 skill 运行也会写入「运行记录」。</span></div></div>' +
      '</div></div>';
  }

  /* ------------------------------------------------ 运行记录 */
  var runsFilter = { user: '', skill: '', status: '' };
  var RUN_STATUS = {
    done: ['完成', 'ok'], partial: ['部分完成', 'warn'],
    failed: ['失败', 'bad'], started: ['已开始', 'info']
  };
  function todayStr() {
    var p = function (n) { return (n < 10 ? '0' : '') + n; };
    return NOW.getFullYear() + '-' + p(NOW.getMonth() + 1) + '-' + p(NOW.getDate());
  }
  function viewRuns() {
    var runs = D.runs || [];
    var users = {}, skills = {};
    runs.forEach(function (r) { if (r.user) users[r.user] = 1; if (r.skill) skills[r.skill] = 1; });
    var filtered = runs.filter(function (r) {
      if (runsFilter.user && r.user !== runsFilter.user) return false;
      if (runsFilter.skill && r.skill !== runsFilter.skill) return false;
      if (runsFilter.status && r.status !== runsFilter.status) return false;
      return true;
    });
    var today = runs.filter(function (r) { return String(r.at || '').indexOf(todayStr()) === 0; }).length;
    var ok = runs.filter(function (r) { return r.status === 'done'; }).length;
    var bad = runs.filter(function (r) { return r.status === 'failed' || r.status === 'partial'; }).length;
    var list = filtered.map(function (r) {
      var s = RUN_STATUS[r.status] || [r.status || '未知', 'idle'];
      return '<div class="run-row"><div class="rt">' + esc(r.at) + '</div>' +
        '<div class="rb"><b class="mono">' + esc(r.skill) + '</b> ' + pill(s[0], s[1]) + ' ' +
        '<span style="font-size:11.5px;color:var(--muted)">' + esc(r.user || '未指定人员') + '</span>' +
        (r.note ? '<span class="rnote">' + esc(r.note) + '</span>' : '') +
        (r.cmd ? '<span class="rcmd" title="' + esc(r.cmd) + '">' + esc(r.cmd) + '</span>' : '') +
        '</div></div>';
    }).join('');

    var skillOpts = Object.keys(skills).sort().map(function (s) {
      return '<option value="' + esc(s) + '"' + (runsFilter.skill === s ? ' selected' : '') + '>' + esc(s) + '</option>';
    }).join('');
    var userOpts = Object.keys(users).sort().map(function (s) {
      return '<option value="' + esc(s) + '"' + (runsFilter.user === s ? ' selected' : '') + '>' + esc(s) + '</option>';
    }).join('');

    var logSkillOpts = SKILLS.map(function (s) {
      return '<option value="' + esc(s.id) + '">' + esc(s.label) + ' · ' + esc(s.id) + '</option>';
    }).join('');

    return topbar('运行记录', '每次调用技能都会留痕：时间、人员、技能、状态与结果摘要', personChip()) +
      '<div class="note info"><b>记录怎么来：</b>技能中心生成的指令末尾自带一条登记命令；技能完成后执行它，' +
      '或在本页底部手动补记。记录写入 <b>data/skill-runs.jsonl</b>，重新同步后即可在这里看到。</div>' +
      '<div class="grid g4">' +
      statCard('累计运行', num(runs.length), '次', '来自 data/skill-runs.jsonl') +
      statCard('今日运行', num(today), '次', todayStr()) +
      statCard('完成', num(ok), '次', '状态 done') +
      statCard('异常', num(bad), '次', '部分完成或失败需复核') +
      '</div>' +
      '<div class="card mt14"><div class="card-hd"><h2>明细</h2><span class="hint">' + filtered.length + ' 条</span></div>' +
      '<div class="toolbar">' +
      '<select id="runUser"><option value="">全部人员</option>' + userOpts + '</select>' +
      '<select id="runSkill"><option value="">全部技能</option>' + skillOpts + '</select>' +
      '<div class="seg"><button data-rstatus="" class="' + (runsFilter.status ? '' : 'on') + '">全部</button>' +
      '<button data-rstatus="done" class="' + (runsFilter.status === 'done' ? 'on' : '') + '">完成</button>' +
      '<button data-rstatus="partial" class="' + (runsFilter.status === 'partial' ? 'on' : '') + '">部分</button>' +
      '<button data-rstatus="failed" class="' + (runsFilter.status === 'failed' ? 'on' : '') + '">失败</button></div></div>' +
      '<div class="card-bd" style="padding:6px 18px 12px">' + (list || empty('还没有运行记录')) + '</div></div>' +
      '<div class="card mt14"><div class="card-hd"><h2>补记一次运行</h2>' +
      '<span class="hint">' + (MODE === 'online' ? '在线模式：登记后自动同步到看板' : '离线模式：可复制命令行到终端执行') + '</span></div>' +
      '<div class="card-bd"><div class="form-grid g3">' +
      '<div class="field"><label>技能</label><select id="logSkill">' + skillOpts + '</select></div>' +
      '<div class="field"><label>状态</label><select id="logStatus">' +
      '<option value="done">完成</option><option value="partial">部分完成</option>' +
      '<option value="failed">失败</option><option value="started">已开始</option></select></div>' +
      cinput('logNote', '结果摘要', '', '如：某校材料已生成') +
      '</div><div style="display:flex;gap:8px;margin-top:12px"><button class="btn primary sm" data-log-run>登记并同步</button>' +
      '<button class="btn sm" data-copy="python tools/log_run.py --skill faculty-match --user ' + esc(CFG.activeUserId) + ' --status done --note &quot;本次结果摘要&quot;">复制命令行</button></div>' +
      '</div></div>';
  }

  /* ------------------------------------------------ 数据源 */
  function viewSources() {
    var src = META.sources || [];
    var groups = {};
    src.forEach(function (s) { (groups[s.group] = groups[s.group] || []).push(s); });
    var html = Object.keys(groups).map(function (g) {
      return '<div class="card mt14"><div class="card-hd"><h2>' + esc(g) + '</h2><span class="hint">' + groups[g].length + ' 个文件</span></div>' +
        '<div class="tw" style="max-height:420px"><table><thead><tr><th style="width:80px">类型</th><th>路径</th><th style="width:80px"></th></tr></thead><tbody>' +
        groups[g].map(function (s) {
          return '<tr><td>' + pill(s.kind, s.kind === 'Excel' ? 'ok' : s.kind === 'Word' ? 'info' : 'idle') + '</td>' +
            '<td class="mono" style="word-break:break-all">' + esc(s.path) + '</td>' +
            '<td><button class="btn ghost sm" data-copy="' + esc(s.path) + '">复制</button></td></tr>';
        }).join('') + '</tbody></table></div></div>';
    }).join('');

    return topbar('数据源', '工作台直接读取这四个技能的本地产出，不复制、不改写', personChip()) +
      '<div class="note info"><b>读取方式：</b>由 tools/build_data.py 解析 Excel / JSON / JSONL 后生成 data/workbench-data.js，页面完全离线运行；数据不会回写任何文件。刷新数据请重新运行脚本或双击「更新数据.bat」。</div>' +
      '<div class="grid g4">' +
      statCard('导师材料包', num(FAC.length), '个', FAC_TABLE.length + ' 份汇总表 + ' + FAC_DOCX.length + ' 所仅 Word') +
      statCard('邮件批次', num((OUT.batches || []).length), '个', '发件账号 ' + (OUT.sender || '—')) +
      statCard('截止清单', num(DL_ROWS.length), '条', '统计日 ' + ((DL && DL.statDate) || '—')) +
      statCard('数据构建时间', esc((META.builtAt || '').slice(5)), '', '共 ' + src.length + ' 个文件') +
      '</div>' + html;
  }

  /* ------------------------------------------------ 事件 */
  document.addEventListener('click', function (e) {
    var t = e.target;

    var cp = t.closest('[data-copy]');
    if (cp) { copy(cp.getAttribute('data-copy')); return; }

    if (t.closest('[data-faculty-export]')) { exportFaculty(); return; }
    if (t.closest('[data-sync-now]')) { doSync(); return; }
    if (t.closest('[data-monitor-refresh]')) { monitorTick(); return; }
    if (t.closest('[data-monitor-sync]')) { doSync(); return; }
    var mc = t.closest('[data-monitor-close]');
    if (mc) {
      var body = {
        skill: mc.getAttribute('data-skill'), user: mc.getAttribute('data-user'),
        task: mc.getAttribute('data-task'), status: mc.getAttribute('data-monitor-close'),
        note: '监控页手动调整'
      };
      fetch('/api/monitor/close', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) })
        .then(function (r) { return r.json(); })
        .then(function (j) { if (j.ok) { toast('已结束该任务'); monitorTick(); } else toast('操作失败'); })
        .catch(function () { toast('操作失败，请检查服务窗口'); });
      return;
    }
    var rs = t.closest('[data-rstatus]');
    if (rs) { runsFilter.status = rs.getAttribute('data-rstatus'); paint(); return; }
    if (t.closest('[data-log-run]')) {
      if (MODE !== 'online') { toast('离线模式请用「复制命令行」登记'); return; }
      var se = document.getElementById('logSkill'), ss = document.getElementById('logStatus'), nt = document.getElementById('logNote');
      var body = {
        skill: se ? se.value : '', status: ss ? ss.value : 'done',
        note: nt ? nt.value : '', user: CFG.activeUserId
      };
      fetch('/api/runs', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) })
        .then(function (r) { return r.json(); })
        .then(function (j) { if (j.ok) { toast('已登记，正在同步'); doSync(); } else toast('登记失败'); })
        .catch(function () { toast('登记失败，请检查服务窗口'); });
      return;
    }

    var gn = t.closest('[data-gen]');
    if (gn) {
      var sid = gn.getAttribute('data-gen'), card = gn.closest('.skill');
      var cmd = genCmd(sid, card), out = card.querySelector('[data-out]');
      if (out) out.value = cmd;
      var ts = loadTasks().filter(function (x) { return x.cmd !== cmd; });
      ts.push({ skill: sid, cmd: cmd });
      saveTasks(ts);
      refreshTaskArea();
      toast('指令已生成并加入待执行列表');
      return;
    }
    var cg = t.closest('[data-copy-gen]');
    if (cg) {
      var c2 = cg.closest('.skill'), o2 = c2 && c2.querySelector('[data-out]');
      if (o2 && o2.value.trim()) copy(o2.value.trim());
      else toast('请先点「生成指令」');
      return;
    }
    var dt = t.closest('[data-del-task]');
    if (dt) { var ts2 = loadTasks(); ts2.splice(+dt.getAttribute('data-del-task'), 1); saveTasks(ts2); refreshTaskArea(); return; }
    if (t.closest('[data-clear-tasks]')) { saveTasks([]); refreshTaskArea(); return; }
    if (t.closest('[data-save-cfg]')) { saveSettingsFromDom(); toast('设置已保存到本机浏览器'); return; }
    if (t.closest('[data-export-cfg]')) {
      saveSettingsFromDom();
      var txt = exportCfgText(), ta = document.getElementById('cfg-export');
      if (ta) ta.value = txt;
      copy(txt, 'config.json 内容'); return;
    }
    if (t.closest('[data-add-sender]')) {
      var em = cfgVal('cfg-new-sender');
      if (!em || em.indexOf('@') < 0) { toast('请填写有效邮箱地址'); return; }
      saveSettingsFromDom();
      var ua = CFG.users[CFG.activeUserId];
      if (!ua.senders) ua.senders = [];
      if (ua.senders.some(function (s) { return s.email.toLowerCase() === em.toLowerCase(); })) {
        toast('该账号已存在'); return;
      }
      ua.senders.push({ id: 'acct' + Date.now(), email: em, label: cfgVal('cfg-new-sender-label') || '', def: ua.senders.length === 0 });
      ua.sender = defaultSender(ua).email || '';
      saveCfg(); paint(); toast('已添加发件账号'); return;
    }
    var sd = t.closest('[data-sender-def]');
    if (sd) {
      saveSettingsFromDom();
      var ud = CFG.users[CFG.activeUserId];
      userSenders(ud).forEach(function (s, i) { s.def = i === +sd.getAttribute('data-sender-def'); });
      ud.sender = defaultSender(ud).email || '';
      saveCfg(); paint(); toast('已设为默认账号'); return;
    }
    var sdel = t.closest('[data-sender-del]');
    if (sdel) {
      saveSettingsFromDom();
      var ux = CFG.users[CFG.activeUserId];
      ux.senders.splice(+sdel.getAttribute('data-sender-del'), 1);
      if (ux.senders.length && !ux.senders.some(function (s) { return s.def; })) ux.senders[0].def = true;
      ux.sender = defaultSender(ux).email || '';
      saveCfg(); paint(); toast('已删除发件账号'); return;
    }
    if (t.closest('[data-add-user]')) {
      var nid = cfgVal('cfg-new-id');
      if (!nid) { toast('请先填写新人员 ID'); return; }
      if (CFG.users[nid]) { toast('该 ID 已存在'); return; }
      saveSettingsFromDom();
      CFG.users[nid] = normalizeUser({ name: nid, appRoot: CFG.paths.appRoot, goal: '2027 推免' }, nid);
      CFG.activeUserId = nid; saveCfg(); paint(); toast('已新增人员 ' + nid); return;
    }
    if (t.closest('[data-del-user]')) {
      if (Object.keys(CFG.users).length <= 1) { toast('至少保留一个人员'); return; }
      var del = CFG.activeUserId;
      delete CFG.users[del];
      CFG.activeUserId = Object.keys(CFG.users)[0];
      saveCfg(); paint(); toast('已删除 ' + del); return;
    }
    if (t.closest('[data-reset-cfg]')) {
      try { localStorage.removeItem(CFG_KEY); } catch (e) { }
      Object.keys(localStorage).filter(function (k) { return k.indexOf('sk:') === 0; }).forEach(function (k) {
        try { localStorage.removeItem(k); } catch (e) { }
      });
      CFG = defaultCfg(); paint(); toast('已恢复默认配置'); return;
    }

    var np = t.closest('[data-page]');
    if (np && !np.disabled) {
      var to = +np.getAttribute('data-to');
      if (np.getAttribute('data-page') === 'fpage') { fs.page = to; paint(); }
      if (np.getAttribute('data-page') === 'dpage') { ds.page = to; paint(); }
      return;
    }
  });

  function keepForm(el) {
    if (!el || !el.dataset || !el.dataset.skill || !el.dataset.f) return false;
    var k = 'sk:' + CFG.activeUserId + ':' + el.dataset.skill + ':' + el.dataset.f;
    try { localStorage.setItem(k, el.type === 'checkbox' ? String(el.checked) : el.value); } catch (e) { }
    return true;
  }

  document.addEventListener('change', function (e) {
    var t = e.target;
    if (keepForm(t)) return;
    if (t.id === 'fkey') { fs.keyOnly = t.checked; fs.page = 0; paint(); }
    if (t.id === 'fmail') { fs.mailOnly = t.checked; fs.page = 0; paint(); }
    if (t.id === 'fcollege') { fs.college = t.value; fs.page = 0; paint(); }
    if (t.id === 'fver') { fs.ver = t.value; fs.page = 0; paint(); }
    if (t.id === 'dschool') { ds.school = t.value; ds.page = 0; paint(); }
    if (t.id === 'userSwitch') {
      saveSettingsFromDom();
      CFG.activeUserId = t.value; saveCfg(); paint(); toast('已切换到 ' + USER().name);
      return;
    }
    if (t.id === 'autoSync') {
      try { localStorage.setItem(AUTO_KEY, t.checked ? '1' : '0'); } catch (e) { }
      toast(t.checked ? '已开启自动同步' : '已关闭自动同步');
      return;
    }
    if (t.id === 'runUser') { runsFilter.user = t.value; paint(); return; }
    if (t.id === 'runSkill') { runsFilter.skill = t.value; paint(); return; }
    if (t.id === 'monitorInterval') {
      try { localStorage.setItem(MONITOR_KEY, t.value); } catch (e) { }
      startMonitor(); toast('刷新间隔已更新'); return;
    }
  });

  document.addEventListener('input', function (e) {
    var t = e.target;
    if (keepForm(t)) return;
    if (t.id === 'fq') { fs.q = t.value; fs.page = 0; paintKeepFocus('fq'); }
    if (t.id === 'fdir') { fs.dir = t.value; fs.page = 0; paintKeepFocus('fdir'); }
    if (t.id === 'fschool') { fs.schoolQ = t.value; refreshSchoolRail(); return; }
    if (t.id === 'dq') { ds.q = t.value; ds.page = 0; paintKeepFocus('dq'); }
  });

  var focusId = null;
  function paintKeepFocus(id) { focusId = id; paint(true); }

  document.addEventListener('click', function (e) {
    var ext = e.target.closest('a[data-ext]');
    if (ext) {
      // 不拦默认行为：独立浏览器用原生 target=_blank 打开；
      // 同时把地址复制进剪贴板，预览面板等禁止弹窗的环境里也能粘贴打开。
      var url = ext.getAttribute('data-ext');
      var framed = false;
      try { framed = window.self !== window.top; } catch (err) { framed = true; }
      copy(url, framed ? '预览里可能弹不出窗口，链接已复制' : '链接已复制，没弹出就粘贴打开');
      return;
    }
    var xq = e.target.closest('[data-clear-schoolq]');
    if (xq) {
      fs.schoolQ = '';
      refreshSchoolRail();
      var si = document.getElementById('fschool');
      if (si) { si.value = ''; si.focus(); }
      return;
    }
    var row = e.target.closest('.school-row[data-school]');
    if (row) {
      // 选学校时保持左侧列表的滚动位置，并让被点的那一行停在视口同一高度
      var box = document.querySelector('.school-list');
      var railTop = box ? box.scrollTop : 0;
      var rowTop = row.getBoundingClientRect().top;
      fs.school = row.getAttribute('data-school'); fs.page = 0;
      paint(true);
      var nb = document.querySelector('.school-list');
      if (nb) {
        nb.scrollTop = railTop;
        var target = null;
        Array.prototype.forEach.call(nb.children, function (el) {
          if (el.getAttribute('data-school') === fs.school) target = el;
        });
        if (target) {
          var d = target.getBoundingClientRect().top - rowTop;
          if (Math.abs(d) > 1) window.scrollBy(0, d);
        }
      }
      return;
    }
    var card = e.target.closest('.card[data-school]');
    if (card && location.hash.indexOf('deadlines') >= 0) { ds.school = card.getAttribute('data-school'); ds.page = 0; paint(); return; }
    var status = e.target.closest('[data-status]');
    if (status) { ds.status = status.getAttribute('data-status'); ds.page = 0; paint(); return; }
    var bt = e.target.closest('[data-batch]');
    if (bt) { os.batch = +bt.getAttribute('data-batch'); paint(); return; }
  });

  function paint(keepScroll) {
    var hash = (location.hash || '#overview').slice(1);
    var view = VIEWS.filter(function (v) { return v.id === hash; })[0] || VIEWS[0];
    renderNav();
    var host = document.getElementById('view');
    var html = '';
    if (view.id === 'overview') html = viewOverview();
    else if (view.id === 'faculty') html = viewFaculty();
    else if (view.id === 'outreach') html = viewOutreach();
    else if (view.id === 'deadlines') html = viewDeadlines();
    else if (view.id === 'apply') html = viewApply();
    else if (view.id === 'skills') html = viewSkills();
    else if (view.id === 'monitor') html = viewMonitor();
    else if (view.id === 'settings') html = viewSettings();
    else if (view.id === 'runs') html = viewRuns();
    else if (view.id === 'sources') html = viewSources();
    host.innerHTML = html;
    if (view.id === 'monitor') startMonitor(); else stopMonitor();

    if (focusId) {
      var el = document.getElementById(focusId);
      if (el) { el.focus(); try { el.setSelectionRange(el.value.length, el.value.length); } catch (err) { } }
      focusId = null;
    }
    if (!keepScroll) window.scrollTo(0, 0);
  }

  window.addEventListener('hashchange', function () { fs.page = 0; ds.page = 0; paint(); });

  // 侧栏底部信息
  var foot = document.getElementById('sideFoot');
  if (foot) {
    foot.innerHTML = '当前 <b>' + esc(USER().name || '未指定') + '</b> · 截止统计日 <b>' + esc((DL && DL.statDate) || '—') + '</b><br>' +
      '数据构建 <b>' + esc(META.builtAt || '') + '</b><br>' + esc(META.facultyPackages || 0) + ' 个材料包 · ' + num(FAC_TOTAL) + ' 位教师';
  }

  if (!window.WB) {
    document.getElementById('view').innerHTML = '<div class="card"><div class="card-bd">' + empty('未找到 data/workbench-data.js，请先运行 tools/build_data.py 或双击「更新数据.bat」。') + '</div></div>';
    return;
  }
  paint();
  checkApi();
})();
