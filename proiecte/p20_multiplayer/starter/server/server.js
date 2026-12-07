#!/usr/bin/env node
// Proiect 20 - serverul jocului (cod de baza).
//
// WebSocket scris de mana (RFC 6455) peste modulul http din Node: fara nicio dependenta (nu e nevoie de npm).
// Partea de retea (handshake-ul, cadrele, ping / pong, inchiderea) e gata. Ramane logica jocului: intrarea in
// camera, pozitiile primite de la jucatori, instantaneele (snapshot) trimise tuturor de 20 de ori pe secunda si
// anuntul la iesire (TODO cerinta 1). Proiectilele, scorul si lobby-ul cu mai multe camere sunt extinderi.
//
// Rulare (din folderul proiectului):
//   node starter/server/server.js                         # ws://localhost:8080
//   node starter/server/server.js --port 9000
//   node starter/server/server.js --static build/web/bin  # serveste si paginile: http://<ip>:8080/p20_multiplayer.html
//
// Protocolul (text, campuri separate prin spatiu, un mesaj pe cadru WebSocket):
//   client -> server   Q (lista camerelor)  |  J nume camera spectator  |  P x y z yaw pitch  |  T timp (ping)
//   server -> client   Y camera n ...  |  W id culoare x z timp  |  N id culoare spectator nume  |  L id
//                      S timp n [id x y z yaw pitch viata scor]...  |  M text  |  T timp
//   (extinderi: F x y z dx dy dz -> B, X, H, K, R; C text -> C id text)
'use strict';

const http = require('http');
const crypto = require('crypto');
const fs = require('fs');
const path = require('path');

const args = process.argv.slice(2);
function option(name, fallback) {
    const i = args.indexOf(name);
    return i >= 0 && i + 1 < args.length ? args[i + 1] : fallback;
}
const PORT = Number(option('--port', process.env.PORT || 8080));
const STATIC_DIR = option('--static', null);

const TICK = 1 / 30;           // pasul buclei serverului
const SNAPSHOT = 1 / 20;       // instantaneele
const MAX_PLAYERS = 4;

const start = process.hrtime.bigint();
const now = () => Number(process.hrtime.bigint() - start) / 1e9;

// ---------------------------------------------------------------------------------------------
// Harta (aceeasi ca la client)

function loadArena(file) {
    const arena = { half: 22, boxes: [], spawns: [] };
    for (const line of fs.readFileSync(file, 'utf8').split('\n')) {
        const p = line.trim().split(/\s+/);
        if (p[0] === 'marime') arena.half = Number(p[1]);
        else if (p[0] === 'box') arena.boxes.push({ x: +p[1], z: +p[2], hx: +p[3] / 2, hz: +p[4] / 2, h: +p[5] });
        else if (p[0] === 'spawn') arena.spawns.push({ x: +p[1], z: +p[2] });
    }
    return arena;
}
const arena = loadArena(path.join(__dirname, '..', '..', 'assets', 'arena.txt'));


// ---------------------------------------------------------------------------------------------
// WebSocket (RFC 6455): handshake-ul HTTP si cadrele

const GUID = '258EAFA5-E914-47DA-95CA-C5AB0DC85B11';

// Un cadru: FIN + opcode, MASK + lungimea (7 biti, 16 sau 64), cheia de mascare (4 octeti, doar de la client), datele.
function parseFrame(buf) {
    if (buf.length < 2) return null;
    const fin = (buf[0] & 0x80) !== 0;
    const opcode = buf[0] & 0x0f;
    const masked = (buf[1] & 0x80) !== 0;
    let length = buf[1] & 0x7f;
    let offset = 2;
    if (length === 126) {
        if (buf.length < 4) return null;
        length = buf.readUInt16BE(2);
        offset = 4;
    } else if (length === 127) {
        if (buf.length < 10) return null;
        length = Number(buf.readBigUInt64BE(2));
        offset = 10;
    }
    const maskAt = offset;
    if (masked) offset += 4;
    if (buf.length < offset + length) return null; // cadrul nu a sosit inca in intregime
    const payload = Buffer.from(buf.subarray(offset, offset + length));
    if (masked) for (let i = 0; i < length; i++) payload[i] ^= buf[maskAt + (i & 3)];
    return { fin, opcode, payload, size: offset + length };
}

function sendFrame(socket, opcode, payload) {
    if (socket.destroyed) return;
    const n = payload.length;
    let header;
    if (n < 126) {
        header = Buffer.from([0x80 | opcode, n]);
    } else if (n < 65536) {
        header = Buffer.alloc(4);
        header[0] = 0x80 | opcode;
        header[1] = 126;
        header.writeUInt16BE(n, 2);
    } else {
        header = Buffer.alloc(10);
        header[0] = 0x80 | opcode;
        header[1] = 127;
        header.writeBigUInt64BE(BigInt(n), 2);
    }
    socket.write(Buffer.concat([header, payload]));
}

// ---------------------------------------------------------------------------------------------
// Jucatorii si camerele

let nextId = 1;
const rooms = new Map(); // nume -> { name, clients: Map(id -> Client) }

class Client {
    constructor(socket) {
        this.socket = socket;
        this.id = nextId++;
        this.room = null;
        this.name = '';
        this.color = 0;
        this.spectator = false;
        this.x = 0; this.y = 0; this.z = 0; this.yaw = 0; this.pitch = 0;
        this.hp = 100;
        this.score = 0;
        this.dead = 0;
        this.fragments = [];
    }
    send(text) { sendFrame(this.socket, 1, Buffer.from(text, 'utf8')); }
}

function broadcast(room, text) {
    for (const c of room.clients.values()) c.send(text);
}

function players(room) {
    return [...room.clients.values()].filter((c) => !c.spectator);
}

function roomList() {
    let text = 'Y';
    for (const r of rooms.values()) text += ` ${r.name} ${players(r).length}`;
    return text;
}

function clean(s, fallback, max) {
    const t = String(s || '').replace(/[^A-Za-z0-9_-]/g, '_').slice(0, max);
    return t.length ? t : fallback;
}

// Punctul de aparitie cel mai departat de ceilalti jucatori.
function spawnPoint(room, self) {
    let best = arena.spawns[0];
    let bestDist = -1;
    for (const s of arena.spawns) {
        let d = 1e9;
        for (const c of players(room)) {
            if (c !== self && c.dead === 0) d = Math.min(d, Math.hypot(c.x - s.x, c.z - s.z));
        }
        if (d > bestDist) { bestDist = d; best = s; }
    }
    return best;
}

function join(c, name, roomName, spectator) {
    if (c.room) return;
    roomName = clean(roomName, 'arena', 16);
    let room = rooms.get(roomName);
    if (!room) {
        room = { name: roomName, clients: new Map() };
        rooms.set(roomName, room);
    }
    if (!spectator && players(room).length >= MAX_PLAYERS) {
        c.send(`M Camera ${roomName} este plina (${MAX_PLAYERS} jucatori). Intrati ca spectator sau alegeti alta.`);
        return;
    }
    c.room = room;
    c.name = clean(name, 'Jucator' + c.id, 16);
    c.spectator = spectator;
    const used = new Set(players(room).map((p) => p.color));
    c.color = spectator ? -1 : [0, 1, 2, 3].find((k) => !used.has(k));
    const s = spawnPoint(room, c);
    c.x = s.x; c.z = s.z; c.y = 0; c.hp = 100; c.dead = 0; c.score = 0;
    room.clients.set(c.id, c);
    // TODO (cerinta 1): anuntati intrarea.
    //  - noului venit: `W id culoare x z timp` (timp = now().toFixed(3): clientul isi sincronizeaza ceasul);
    //  - noului venit, cate un `N id culoare spectator nume` pentru fiecare client care era deja in camera;
    //  - tuturor (inclusiv lui): `N ...` despre noul venit si un mesaj `M <nume> a intrat in arena`.
    console.log(`${c.name} (#${c.id}) -> ${room.name}${spectator ? ' (spectator)' : ''}`);
}

function leave(c) {
    const room = c.room;
    if (!room) return;
    c.room = null;
    room.clients.delete(c.id);
    // TODO (cerinta 1): spuneti celorlalti ca a iesit: `L id` (clientii il sterg din scena) si `M <nume> a iesit`.
    if (room.clients.size === 0) rooms.delete(room.name);
    console.log(`${c.name} (#${c.id}) a iesit`);
}

function onMessage(c, text) {
    const p = text.trim().split(' ');
    switch (p[0]) {
    case 'Q': c.send(roomList()); break;
    case 'J': join(c, p[1], p[2], p[3] === '1'); break;
    case 'P':
        // TODO (cerinta 1): pozitia jucatorului (`P x y z yaw pitch`): verificati ca e in camera, nu e spectator si
        // ca valorile sunt numere (Number.isFinite), limitati x si z la arena (arena.half), apoi salvati-le in c.
        break;
    case 'T': c.send(`T ${p[1]}`); break;
    default: break;
    }
}

function onFrame(c, frame) {
    if (frame.opcode === 8) { // inchidere
        sendFrame(c.socket, 8, Buffer.alloc(0));
        c.socket.end();
        return;
    }
    if (frame.opcode === 9) { sendFrame(c.socket, 10, frame.payload); return; } // ping -> pong
    if (frame.opcode === 1 || frame.opcode === 0) { // text (si continuarea unui mesaj fragmentat)
        c.fragments.push(frame.payload);
        if (frame.fin) {
            const text = Buffer.concat(c.fragments).toString('utf8');
            c.fragments = [];
            onMessage(c, text);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Instantaneele

// Starea camerei, trimisa tuturor clientilor din ea: `S timp n` urmat, pentru fiecare jucator (fara spectatori),
// de `id x y z yaw pitch viata scor`.
function snapshot(room) {
    // TODO (cerinta 1): construiti mesajul (pozitiile cu 2 zecimale, unghiurile cu 3) si trimiteti-l cu broadcast.
}

let snapshotTimer = 0;
let last = now();
setInterval(() => {
    const t = now();
    const dt = Math.min(0.1, t - last);
    last = t;
    snapshotTimer += dt;
    if (snapshotTimer >= SNAPSHOT) {
        snapshotTimer -= SNAPSHOT;
        for (const room of rooms.values()) snapshot(room);
    }
}, TICK * 1000);

// ---------------------------------------------------------------------------------------------
// HTTP: paginile jocului (optional, --static) si upgrade-ul la WebSocket

const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.data': 'application/octet-stream' };

const server = http.createServer((req, res) => {
    if (STATIC_DIR) {
        const name = decodeURIComponent(new URL(req.url, 'http://x').pathname).replace(/^\/+/, '') || 'index.html';
        const file = path.resolve(STATIC_DIR, name);
        if (file.startsWith(path.resolve(STATIC_DIR)) && fs.existsSync(file) && fs.statSync(file).isFile()) {
            res.writeHead(200, { 'Content-Type': TYPES[path.extname(file)] || 'application/octet-stream' });
            fs.createReadStream(file).pipe(res);
            return;
        }
    }
    res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
    res.end(`Serverul Proiectului 20 (WebSocket pe portul ${PORT}). Camere: ${rooms.size}\n`);
});

server.on('upgrade', (req, socket) => {
    const key = req.headers['sec-websocket-key'];
    if ((req.headers.upgrade || '').toLowerCase() !== 'websocket' || !key) {
        socket.destroy();
        return;
    }
    const accept = crypto.createHash('sha1').update(key + GUID).digest('base64');
    socket.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n' +
                 `Sec-WebSocket-Accept: ${accept}\r\n\r\n`);
    socket.setNoDelay(true); // mesajele mici pleaca imediat (fara algoritmul lui Nagle)
    const client = new Client(socket);
    let pending = Buffer.alloc(0);
    socket.on('data', (data) => {
        pending = Buffer.concat([pending, data]);
        let frame;
        while ((frame = parseFrame(pending))) {
            pending = pending.subarray(frame.size);
            onFrame(client, frame);
        }
    });
    socket.on('close', () => leave(client));
    socket.on('error', () => leave(client));
});

server.listen(PORT, () => {
    console.log(`Server pornit: ws://localhost:${PORT}` + (STATIC_DIR ? `  (paginile din ${STATIC_DIR})` : ''));
});
