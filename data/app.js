const $ = (s, r = document) => r.querySelector(s);
const $$ = (s, r = document) => [...r.querySelectorAll(s)];

const PRESETS = ['#ff2d55', '#ff9500', '#ffcc00', '#34c759', '#00c7be', '#0a84ff', '#af52de', '#ffffff'];
const MODE_LABELS = { scene: 'Scene', text: 'Text', emoji: 'Emoji', paint: 'Paint' };

let state = null;
let emojis = [];
let paintPixels = new Array(256).fill('#000000');
let paintStyle = 'solid';

// --- API ---
const api = {
    get(path) {
        return fetch(path).then(r => r.ok ? r.json() : Promise.reject(r));
    },
    post(path, body) {
        return fetch(path, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(body),
        });
    },
};

const debounce = (fn, ms) => {
    let t;
    return (...args) => {
        clearTimeout(t);
        t = setTimeout(() => fn(...args), ms);
    };
};

// --- Init ---
async function init() {
    bindTabs();
    bindBrightness();
    bindScenes();
    bindText();
    bindEmoji();
    bindPaint();
    buildPresets();

    try {
        state = await api.get('/api/state');
        applyStateToUI(state);
    } catch (e) {
        console.error('load state failed', e);
    }

    try {
        emojis = await api.get('/api/emojis');
        renderEmojiGrid();
    } catch (e) {
        console.error('load emojis failed', e);
        $('#emoji-hint').textContent = 'Emoji 列表加载失败';
    }
}

function applyStateToUI(s) {
    $('#brightness').value = s.brightness;
    $('#brightness-val').textContent = s.brightness;
    $$('.card.scene').forEach(b => b.classList.toggle('active', b.dataset.scene === s.scene));

    $('#text-input').value = s.text || '';
    $('#text-color').value = s.text_color;
    $('#text-bg').value = s.text_bg;
    $('#text-speed').value = s.text_speed;
    $('#text-speed-val').textContent = s.text_speed;

    $('#emoji-speed').value = s.emoji_speed;
    $('#emoji-speed-val').textContent = s.emoji_speed;

    paintPixels = s.pixels.slice();
    paintStyle = s.paint_style;
    $('#paint-speed').value = s.paint_speed;
    $('#paint-speed-val').textContent = s.paint_speed;
    $$('.style-row button').forEach(b => b.classList.toggle('active', b.dataset.style === s.paint_style));
    renderPaintGrid();

    $('#mode-chip').textContent = MODE_LABELS[s.mode] || 'Scene';
    activateTab(s.mode === 'scene' ? 'effects' : s.mode);
}

// --- Tabs ---
function bindTabs() {
    $$('.tabs button').forEach(b => b.addEventListener('click', () => activateTab(b.dataset.tab)));
}
function activateTab(name) {
    $$('.tabs button').forEach(b => b.classList.toggle('active', b.dataset.tab === name));
    $$('.panel').forEach(p => p.classList.toggle('active', p.id === 'sec-' + name));
}

// --- Brightness ---
function bindBrightness() {
    const r = $('#brightness'), v = $('#brightness-val');
    const send = debounce(() => api.post('/api/mode', { brightness: +r.value }), 120);
    r.addEventListener('input', () => {
        v.textContent = r.value;
        send();
    });
}

// --- Scenes ---
function bindScenes() {
    $$('.card.scene').forEach(b => b.addEventListener('click', () => {
        $$('.card.scene').forEach(x => x.classList.remove('active'));
        b.classList.add('active');
        api.post('/api/scene', { scene: b.dataset.scene });
        $('#mode-chip').textContent = 'Scene';
    }));
}

// --- Text ---
function bindText() {
    const speed = $('#text-speed'), speedVal = $('#text-speed-val');
    speed.addEventListener('input', () => speedVal.textContent = speed.value);
    $('#text-apply').addEventListener('click', () => {
        api.post('/api/text', {
            text: $('#text-input').value,
            color: $('#text-color').value,
            bg: $('#text-bg').value,
            speed: +speed.value,
        });
        $('#mode-chip').textContent = 'Text';
    });
}

// --- Emoji ---
function bindEmoji() {
    const speed = $('#emoji-speed'), speedVal = $('#emoji-speed-val');
    const sendSpeed = debounce(() => api.post('/api/emoji', {
        id: getActiveEmojiId(),
        speed: +speed.value,
    }), 150);
    speed.addEventListener('input', () => {
        speedVal.textContent = speed.value;
        sendSpeed();
    });
}

function getActiveEmojiId() {
    const el = $('.emoji-card.active');
    return el ? +el.dataset.id : 0;
}

function renderEmojiGrid() {
    const grid = $('#emoji-grid');
    grid.innerHTML = '';
    $('#emoji-hint').style.display = 'none';
    emojis.forEach(e => {
        const card = document.createElement('button');
        card.className = 'emoji-card';
        card.dataset.id = e.id;
        if (state && state.emoji_id === e.id) card.classList.add('active');

        const preview = document.createElement('div');
        preview.className = 'emoji-preview';
        e.preview.forEach(c => {
            const p = document.createElement('i');
            p.style.background = c === '#000000' ? '#0a0a0a' : c;
            preview.appendChild(p);
        });

        const name = document.createElement('div');
        name.className = 'emoji-name';
        name.textContent = e.name;

        card.append(preview, name);
        card.addEventListener('click', () => {
            $$('.emoji-card').forEach(x => x.classList.remove('active'));
            card.classList.add('active');
            api.post('/api/emoji', { id: e.id, speed: +$('#emoji-speed').value });
            $('#mode-chip').textContent = 'Emoji';
        });
        grid.appendChild(card);
    });
}

// --- Paint ---
function buildPresets() {
    const row = $('#preset-colors');
    PRESETS.forEach(c => {
        const b = document.createElement('button');
        b.style.background = c;
        b.addEventListener('click', () => {
            $('#paint-color').value = c;
            $$('.preset-colors button').forEach(x => x.classList.remove('active'));
            b.classList.add('active');
        });
        row.appendChild(b);
    });
}

function bindPaint() {
    const grid = $('#paint-grid');
    for (let i = 0; i < 256; ++i) {
        const cell = document.createElement('i');
        cell.dataset.idx = i;
        grid.appendChild(cell);
    }

    let painting = false;
    let mode = 'paint'; // 'paint' or 'erase'

    const paintAt = (target) => {
        if (!target || !target.dataset.idx) return;
        const idx = +target.dataset.idx;
        const color = mode === 'erase' ? '#000000' : $('#paint-color').value;
        paintPixels[idx] = color;
        target.style.background = (color === '#000000') ? '#0d0d0d' : color;
    };

    grid.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        grid.setPointerCapture(e.pointerId);
        painting = true;
        const idx = +e.target.dataset.idx;
        const current = paintPixels[idx];
        mode = (current.toLowerCase() === $('#paint-color').value.toLowerCase()) ? 'erase' : 'paint';
        paintAt(e.target);
    });
    grid.addEventListener('pointermove', (e) => {
        if (!painting) return;
        const el = document.elementFromPoint(e.clientX, e.clientY);
        if (el && el.parentElement === grid) paintAt(el);
    });
    const endDraw = () => { painting = false; };
    grid.addEventListener('pointerup', endDraw);
    grid.addEventListener('pointercancel', endDraw);

    $('#paint-clear').addEventListener('click', () => {
        paintPixels = new Array(256).fill('#000000');
        renderPaintGrid();
    });
    $('#paint-fill').addEventListener('click', () => {
        const c = $('#paint-color').value;
        paintPixels = new Array(256).fill(c);
        renderPaintGrid();
    });

    $$('#paint-styles button').forEach(b => b.addEventListener('click', () => {
        $$('#paint-styles button').forEach(x => x.classList.remove('active'));
        b.classList.add('active');
        paintStyle = b.dataset.style;
    }));

    const ps = $('#paint-speed'), psv = $('#paint-speed-val');
    ps.addEventListener('input', () => psv.textContent = ps.value);

    $('#paint-apply').addEventListener('click', () => {
        api.post('/api/paint', {
            pixels: paintPixels,
            style: paintStyle,
            speed: +$('#paint-speed').value,
        });
        $('#mode-chip').textContent = 'Paint';
    });
}

function renderPaintGrid() {
    const cells = $$('#paint-grid > i');
    cells.forEach((cell, i) => {
        const c = paintPixels[i];
        cell.style.background = (c === '#000000') ? '#0d0d0d' : c;
    });
}

document.addEventListener('DOMContentLoaded', init);
