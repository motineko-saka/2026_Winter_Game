// =============================================================
// つうしん 中継サーバー（通信交換・通信対戦）
//   ・Node.js だけで うごく（ほかの パッケージは いらない）
//   ・ゲームから HTTP（JSON）で よばれる。Render などの 無料クラウドに おける
//   ・サーバーは 中身を 見ない：モンスターや わざの データは ゲームどうしで やりとりする
//
//   POST /api/hello  { v }                       … サーバーが おきているか・バージョン
//   POST /api/match  { v, kind, code, name }     … あいてを さがす（kind: magictrade / trade / battle）
//   POST /api/poll   { sid, pid, after }         … じょうたいと あいてからの メッセージを うけとる
//   POST /api/send   { sid, pid, data }          … あいてへ メッセージを おくる
//   POST /api/leave  { sid, pid }                … やめる
// =============================================================
'use strict';

const http = require('http');
const crypto = require('crypto');

const PORT = Number(process.env.PORT) || 8080;
const PROTOCOL_VERSION = 1;                  // ゲーム側の NetConfig と あわせる

const KINDS = new Set(['magictrade', 'trade', 'battle']);
const MAX_BODY = 16 * 1024;                  // 1回の リクエストの 大きさ
const MAX_DATA = 8 * 1024;                   // 1メッセージの 大きさ
const MAX_MSGS = 1000;                       // 1セッションの メッセージ数
const MAX_SESSIONS = 5000;
const WAIT_TIMEOUT_MS = 20 * 1000;           // まっている人が poll しなく なったら けす
const PLAY_TIMEOUT_MS = 60 * 1000;           // あいてが いなく なったと みなす 時間
const CLOSED_KEEP_MS = 2 * 60 * 1000;        // おわった セッションを のこす 時間

const sessions = new Map();                  // sid → session
const waiting = new Map();                   // "kind|code" → sid（あいてを まっている セッション）

const ASCII_RE = /^[\x20-\x7e]*$/;           // ゲームからの 文字は 16進などの ASCII だけ

function newId() {
  return crypto.randomBytes(12).toString('hex');
}

function now() {
  return Date.now();
}

function closeSession(s, reason) {
  if (s.state !== 'closed') {
    s.state = 'closed';
    s.closedAt = now();
    s.reason = reason;
  }
  if (waiting.get(s.key) === s.id) {
    waiting.delete(s.key);
  }
}

function findPlayer(s, pid) {
  return s.players.findIndex((p) => p.pid === pid);
}

// ---------- API ----------

function apiHello(body) {
  return { ok: true, v: PROTOCOL_VERSION };
}

function apiMatch(body) {
  if (body.v !== PROTOCOL_VERSION) {
    return { ok: false, error: 'version' };
  }
  const kind = String(body.kind || '');
  const code = String(body.code || '');
  const name = String(body.name || '');
  if (!KINDS.has(kind) || code.length > 64 || name.length > 128 || !ASCII_RE.test(code) || !ASCII_RE.test(name)) {
    return { ok: false, error: 'bad_request' };
  }
  if (kind === 'trade' && code === '') {
    return { ok: false, error: 'need_code' };     // ふつうの 交換は あいことばが いる
  }
  if (kind === 'magictrade' && code !== '') {
    return { ok: false, error: 'bad_request' };
  }

  const key = kind + '|' + code;
  const pid = newId();

  // まっている 人が いれば つなぐ
  const waitSid = waiting.get(key);
  const waitSession = waitSid ? sessions.get(waitSid) : null;
  if (waitSession && waitSession.state === 'waiting' && now() - waitSession.players[0].lastSeen < WAIT_TIMEOUT_MS) {
    waiting.delete(key);
    waitSession.players.push({ pid, name, lastSeen: now() });
    waitSession.state = 'matched';
    waitSession.matchedAt = now();
    return { ok: true, sid: waitSession.id, pid, state: 'matched', side: 1 };
  }

  if (sessions.size >= MAX_SESSIONS) {
    return { ok: false, error: 'busy' };
  }
  const sid = newId();
  const s = {
    id: sid,
    key,
    kind,
    state: 'waiting',
    players: [{ pid, name, lastSeen: now() }],
    msgs: [],
    nextSeq: 1,
    seed: crypto.randomInt(1, 0x7fffffff),     // 対戦で 2人が おなじ らんすうを つかうための たね
    createdAt: now(),
  };
  sessions.set(sid, s);
  waiting.set(key, sid);
  return { ok: true, sid, pid, state: 'waiting', side: 0 };
}

function apiPoll(body) {
  const s = sessions.get(String(body.sid || ''));
  if (!s) {
    return { ok: true, state: 'closed', reason: 'gone' };
  }
  const me = findPlayer(s, String(body.pid || ''));
  if (me < 0) {
    return { ok: false, error: 'bad_player' };
  }
  s.players[me].lastSeen = now();

  const after = Number(body.after) || 0;
  const opp = s.players[1 - me];
  const msgs = s.msgs
    .filter((m) => m.from !== me && m.seq > after)
    .map((m) => m.seq + ':' + m.data)
    .join(';');
  return {
    ok: true,
    state: s.state,
    reason: s.reason || '',
    side: me,
    opp: opp ? opp.name : '',
    seed: s.seed,
    msgs,
  };
}

function apiSend(body) {
  const s = sessions.get(String(body.sid || ''));
  if (!s || s.state === 'closed') {
    return { ok: false, error: 'closed' };
  }
  const me = findPlayer(s, String(body.pid || ''));
  if (me < 0) {
    return { ok: false, error: 'bad_player' };
  }
  const data = String(body.data || '');
  if (data.length === 0 || data.length > MAX_DATA || !ASCII_RE.test(data) || data.includes(';')) {
    return { ok: false, error: 'bad_data' };
  }
  if (s.msgs.length >= MAX_MSGS) {
    return { ok: false, error: 'too_many' };
  }
  s.players[me].lastSeen = now();
  const seq = s.nextSeq++;
  s.msgs.push({ seq, from: me, data });
  return { ok: true, seq };
}

function apiLeave(body) {
  const s = sessions.get(String(body.sid || ''));
  if (s && findPlayer(s, String(body.pid || '')) >= 0) {
    closeSession(s, 'left');
  }
  return { ok: true };
}

const ROUTES = {
  '/api/hello': apiHello,
  '/api/match': apiMatch,
  '/api/poll': apiPoll,
  '/api/send': apiSend,
  '/api/leave': apiLeave,
};

// ---------- おそうじ（いなく なった 人の セッションを とじる・けす） ----------

setInterval(() => {
  const t = now();
  for (const [sid, s] of sessions) {
    if (s.state === 'waiting' && t - s.players[0].lastSeen > WAIT_TIMEOUT_MS) {
      closeSession(s, 'timeout');
    } else if (s.state === 'matched' && s.players.some((p) => t - p.lastSeen > PLAY_TIMEOUT_MS)) {
      closeSession(s, 'timeout');
    }
    if (s.state === 'closed' && t - s.closedAt > CLOSED_KEEP_MS) {
      sessions.delete(sid);
    }
  }
}, 5000).unref();

// ---------- HTTP ----------

function sendJson(res, status, obj) {
  const text = JSON.stringify(obj);
  res.writeHead(status, {
    'Content-Type': 'application/json',
    'Content-Length': Buffer.byteLength(text),
    'Cache-Control': 'no-store',
  });
  res.end(text);
}

const server = http.createServer((req, res) => {
  const url = (req.url || '/').split('?')[0];
  if (req.method === 'GET' && (url === '/' || url === '/healthz')) {
    sendJson(res, 200, { ok: true, v: PROTOCOL_VERSION, sessions: sessions.size });
    return;
  }
  const handler = ROUTES[url];
  if (req.method !== 'POST' || !handler) {
    sendJson(res, 404, { ok: false, error: 'not_found' });
    return;
  }

  let size = 0;
  const chunks = [];
  req.on('data', (c) => {
    size += c.length;
    if (size > MAX_BODY) {
      sendJson(res, 413, { ok: false, error: 'too_large' });
      req.destroy();
      return;
    }
    chunks.push(c);
  });
  req.on('end', () => {
    if (res.writableEnded) {
      return;
    }
    let body;
    try {
      body = JSON.parse(Buffer.concat(chunks).toString('utf8') || '{}');
    } catch (e) {
      sendJson(res, 400, { ok: false, error: 'bad_json' });
      return;
    }
    try {
      sendJson(res, 200, handler(body || {}));
    } catch (e) {
      console.error(e);
      sendJson(res, 500, { ok: false, error: 'server' });
    }
  });
});

server.listen(PORT, () => {
  console.log(`net relay server listening on ${PORT}`);
});
