/* 1MB Arcade — character lab prototype
 * Base art: Eris Esra's Character Template 4.2 (16x32).
 * This file is a renderer/prototype, not the final game.
 */

const PALETTES = {
  sunny: {
    name: "Sunny",
    skin: "#f6d7b0", skinShadow: "#e8b98a", outline: "#2a2020",
    pants: "#4a6fa5", blush: "#f08a8a",
    hair: "#ffd166", hairShadow: "#c99a3e",
    outfit: "#ff6b6b", outfitShadow: "#b84a55",
    eye: "#fff6e8",
  },
  rusty: {
    name: "Rusty",
    skin: "#d9a066", skinShadow: "#b87a4b", outline: "#241a14",
    pants: "#4a3f35", blush: "#c97b63",
    hair: "#6b4f3a", hairShadow: "#4a3526",
    outfit: "#7a8b99", outfitShadow: "#4f5d68",
    eye: "#fff0d8",
  },
  nia: {
    name: "Nia",
    skin: "#e8c4a0", skinShadow: "#c99a7a", outline: "#241e33",
    pants: "#3a4a6b", blush: "#e88ba0",
    hair: "#2e2a4a", hairShadow: "#1b1830",
    outfit: "#5bc0be", outfitShadow: "#2f8f8c",
    eye: "#f8f4ff",
  },
};

const PERSONALITIES = {
  sunny: {
    name: "Sunny", palette: "sunny", hair: "short", outfit: "tee", face: "happy",
    bob: 1.8, bobSpeed: 4.0, slouch: 0, jitter: 0,
    idleSpeed: 1.0, walkSpeed: 1.05, runSpeed: 1.06, punchSpeed: 1.0,
    quips: ["Let's go!", "Easy!", "Oops!", "Nice one.", "Watch this!"],
  },
  rusty: {
    name: "Rusty", palette: "rusty", hair: "bob", outfit: "hoodie", face: "angry",
    bob: 0.7, bobSpeed: 2.0, slouch: 1, jitter: 0,
    idleSpeed: 0.75, walkSpeed: 0.92, runSpeed: 0.94, punchSpeed: 1.15,
    quips: ["Fine.", "Typical.", "Really?", "Not again.", "Hmph."],
  },
  nia: {
    name: "Nia", palette: "nia", hair: "ponytail", outfit: "overalls", face: "surprised",
    bob: 1.0, bobSpeed: 7.5, slouch: 0, jitter: 1,
    idleSpeed: 1.3, walkSpeed: 1.1, runSpeed: 1.12, punchSpeed: 0.9,
    quips: ["Okay okay okay.", "We're fine.", "Nope!", "What was that?", "Breathe."],
  },
};

const HAIRS = {
  short: { name: "Short", file: "hair_short.png", code: "SHT" },
  bob: { name: "Bob", file: "hair_bob.png", code: "BOB" },
  ponytail: { name: "Ponytail", file: "hair_ponytail.png", code: "PON" },
};

const OUTFITS = {
  tee: { name: "Tee", file: "outfit_tee.png", code: "TEE" },
  hoodie: { name: "Hoodie", file: "outfit_hoodie.png", code: "HOD" },
  overalls: { name: "Overalls", file: "outfit_overalls.png", code: "OVR" },
};

const FACES = {
  neutral: { name: "Neutral", file: "face_neutral.png", code: "NEU" },
  happy: { name: "Happy", file: "face_happy.png", code: "HAP" },
  angry: { name: "Angry", file: "face_angry.png", code: "ANG" },
  surprised: { name: "Surprised", file: "face_surprised.png", code: "SUR" },
};

// 0 down, 1 down-left, 2 left, 3 up-left, 4 up,
// 5 up-right (mirror 3), 6 right (mirror 2), 7 down-right (mirror 1)
const DIRS = [
  { row: 0, mirror: false, name: "Down" },
  { row: 1, mirror: false, name: "Down-left" },
  { row: 2, mirror: false, name: "Left" },
  { row: 3, mirror: false, name: "Up-left" },
  { row: 4, mirror: false, name: "Up" },
  { row: 3, mirror: true, name: "Up-right" },
  { row: 2, mirror: true, name: "Right" },
  { row: 1, mirror: true, name: "Down-right" },
];

const state = {
  personality: "sunny",
  hair: "short",
  outfit: "tee",
  face: "happy",
  action: "idle",
  dir: 0,
  scale: 5,
  lineupScale: 3,
};

const anim = { frame: 0, t: 0 };
let meta = null;
let elapsed = 0;
let last = 0;
let nextIdleQuip = 4;
let quipTimeout = 0;

const IMG = {};
const cache = { atlas: new Map(), overlay: new Map() };

const stage = document.getElementById("stage");
const ctx = stage.getContext("2d");
ctx.imageSmoothingEnabled = false;

const quipEl = document.getElementById("quip");
const codeEl = document.getElementById("code");
const sizeEl = document.getElementById("size");
const lineupEl = document.getElementById("lineup");

const ASSET_SIZES = {
  base: 15112,
  meta: 11692,
  hair: 349 + 389 + 414,
  outfit: 322 + 534 + 421,
  face: 294 + 264 + 277 + 317,
};

function readHash() {
  const raw = location.hash.replace(/^#/, "");
  if (!raw) return;
  const [p, h, o, f, a, d, s] = raw.split(".");
  if (PERSONALITIES[p]) state.personality = p;
  if (HAIRS[h]) state.hair = h;
  if (OUTFITS[o]) state.outfit = o;
  if (FACES[f]) state.face = f;
  if (meta && meta.actions[a]) state.action = a;
  if (Number.isInteger(Number(d)) && DIRS[Number(d)]) state.dir = Number(d);
  if ([2, 3, 5].includes(Number(s))) state.scale = Number(s);
}

function writeHash() {
  const parts = [
    state.personality, state.hair, state.outfit, state.face,
    state.action, state.dir, state.scale,
  ];
  history.replaceState(null, "", "#" + parts.join("."));
}

function hexToRgb(hex) {
  const h = hex.replace("#", "");
  return [
    parseInt(h.slice(0, 2), 16),
    parseInt(h.slice(2, 4), 16),
    parseInt(h.slice(4, 6), 16),
  ];
}

function loadImage(src) {
  return new Promise((resolve, reject) => {
    const img = new Image();
    img.onload = () => resolve(img);
    img.onerror = () => reject(new Error("failed to load " + src));
    img.src = src;
  });
}

async function init() {
  try {
    meta = await fetch("assets/base_atlas.json").then((r) => r.json());
    IMG.base = await loadImage("assets/base_atlas.png");
    const files = [
      ...Object.values(HAIRS).map((h) => h.file),
      ...Object.values(OUTFITS).map((o) => o.file),
      ...Object.values(FACES).map((f) => f.file),
    ];
    await Promise.all(files.map(async (file) => { IMG[file] = await loadImage("assets/" + file); }));

    readHash();
    bindUI();
    updateActive();
    updateCode();
    updateSize();
    renderLineup();
    writeHash();
    showQuip(randomQuip());
    window.addEventListener("hashchange", () => {
      readHash();
      updateActive();
      updateCode();
    });
    requestAnimationFrame(loop);
  } catch (err) {
    console.error(err);
    sizeEl.textContent = "Asset load failed. Run a local server from prototype/ and open /web/.";
  }
}

/* ---------------------------------------------------------------- caches */

function mapPixels(img, map) {
  const c = document.createElement("canvas");
  c.width = img.width;
  c.height = img.height;
  const g = c.getContext("2d");
  g.imageSmoothingEnabled = false;
  g.drawImage(img, 0, 0);
  const data = g.getImageData(0, 0, c.width, c.height);
  const px = data.data;
  for (let i = 0; i < px.length; i += 4) {
    if (px[i + 3] === 0) continue;
    const key = px[i] + "," + px[i + 1] + "," + px[i + 2];
    const v = map[key];
    if (v) {
      px[i] = v[0];
      px[i + 1] = v[1];
      px[i + 2] = v[2];
    }
  }
  g.putImageData(data, 0, 0);
  return c;
}

function getAtlas(paletteName) {
  if (cache.atlas.has(paletteName)) return cache.atlas.get(paletteName);
  const p = PALETTES[paletteName];
  const map = {
    "250,243,232": hexToRgb(p.skin),
    "47,37,34": hexToRgb(p.outline),
    "185,179,161": hexToRgb(p.skinShadow),
    "209,157,167": hexToRgb(p.blush),
    "231,213,198": hexToRgb(p.skinShadow),
  };
  const c = mapPixels(IMG.base, map);
  cache.atlas.set(paletteName, c);
  return c;
}

function getOverlay(file, kind, paletteName) {
  const key = file + "|" + kind + "|" + paletteName;
  if (cache.overlay.has(key)) return cache.overlay.get(key);
  const p = PALETTES[paletteName];
  let map;
  if (kind === "hair") {
    map = {
      "0,0,0": hexToRgb(p.outline),
      "255,255,255": hexToRgb(p.hair),
      "128,128,128": hexToRgb(p.hairShadow),
    };
  } else if (kind === "outfit") {
    map = {
      "0,0,0": hexToRgb(p.outline),
      "255,255,255": hexToRgb(p.outfit),
      "128,128,128": hexToRgb(p.outfitShadow),
    };
  } else {
    map = {
      "255,0,255": hexToRgb(p.skin),
      "255,128,192": hexToRgb(p.blush),
      "245,240,230": hexToRgb(p.eye),
      "47,37,34": hexToRgb(p.outline),
    };
  }
  const c = mapPixels(IMG[file], map);
  cache.overlay.set(key, c);
  return c;
}

/* ---------------------------------------------------------------- drawing */

const ROTATE_MAP = [
  { row: 0, mirror: false },
  { row: 1, mirror: false },
  { row: 2, mirror: false },
  { row: 3, mirror: false },
  { row: 4, mirror: false },
  { row: 3, mirror: true },
  { row: 2, mirror: true },
  { row: 1, mirror: true },
];

function drawCharacter(g, cellX, cellY, scale, opt) {
  const d = DIRS[opt.dir];
  const action = opt.action;
  const frame = opt.frame;

  let f, row, mirror;
  if (action === "rotate") {
    f = meta.frames.rotate[0][frame];
    const m = ROTATE_MAP[frame];
    row = m.row;
    mirror = m.mirror;
  } else {
    row = d.row;
    mirror = d.mirror;
    f = meta.frames[action][row][frame];
  }

  const idle = meta.frames.idle[row][0];
  const dx = (f.bx + f.w / 2) - (idle.bx + idle.w / 2);
  const dy = f.by - idle.by;

  g.save();
  g.translate(cellX, cellY);
  g.scale(scale, scale);
  if (mirror) {
    g.translate(48, 0);
    g.scale(-1, 1);
  }

  g.drawImage(getAtlas(opt.palette), f.x, f.y, f.w, f.h, f.bx, f.by, f.w, f.h);

  const outfit = getOverlay(OUTFITS[opt.outfit].file, "outfit", opt.palette);
  g.drawImage(outfit, row * 48, 0, 48, 48, dx, dy, 48, 48);

  const hair = getOverlay(HAIRS[opt.hair].file, "hair", opt.palette);
  g.drawImage(hair, row * 48, 0, 48, 48, dx, dy, 48, 48);

  if (row <= 2) {
    const face = getOverlay(FACES[opt.face].file, "face", opt.palette);
    g.drawImage(face, row * 48, 0, 48, 48, dx, dy, 48, 48);
  }

  g.restore();
}

function drawBackdrop(g) {
  const sky = g.createLinearGradient(0, 0, 0, 270);
  sky.addColorStop(0, "#1c2033");
  sky.addColorStop(0.55, "#121522");
  sky.addColorStop(1, "#090a10");
  g.fillStyle = sky;
  g.fillRect(0, 0, 480, 270);

  const glow = g.createRadialGradient(240, 145, 10, 240, 145, 170);
  glow.addColorStop(0, "rgba(255, 209, 102, 0.13)");
  glow.addColorStop(0.55, "rgba(255, 209, 102, 0.04)");
  glow.addColorStop(1, "rgba(255, 209, 102, 0)");
  g.fillStyle = glow;
  g.fillRect(0, 0, 480, 270);

  // distant skyline blocks
  g.fillStyle = "#111420";
  for (let i = 0; i < 18; i++) {
    const x = i * 30 - 8;
    const h = 24 + ((i * 37) % 46);
    g.fillRect(x, 170 - h, 22, h);
  }
  g.fillStyle = "#0d1019";
  for (let i = 0; i < 18; i++) {
    const x = i * 30 - 8;
    const h = 14 + ((i * 53) % 28);
    g.fillRect(x + 8, 186 - h, 18, h);
  }

  // floor
  g.fillStyle = "#0b0d14";
  g.fillRect(0, 208, 480, 62);
  g.strokeStyle = "#1e2434";
  g.lineWidth = 1;
  for (let i = 0; i <= 12; i++) {
    const x = i * 44 - 12;
    g.beginPath();
    g.moveTo(240 + (x - 240) * 0.18, 208);
    g.lineTo(240 + (x - 240) * 1.45, 270);
    g.stroke();
  }
  g.strokeStyle = "#252c40";
  g.beginPath();
  g.moveTo(0, 208.5);
  g.lineTo(480, 208.5);
  g.stroke();

  // dust
  g.fillStyle = "rgba(255, 246, 232, 0.22)";
  for (let i = 0; i < 26; i++) {
    const x = (i * 73 + 19) % 480;
    const y = 90 + ((i * 41) % 100);
    const s = i % 3 === 0 ? 1 : 0.5;
    g.fillRect(x, y, s, s);
  }
}

function drawStage() {
  ctx.imageSmoothingEnabled = false;
  drawBackdrop(ctx);

  const pers = PERSONALITIES[state.personality];
  const action = state.action;
  let bob = 0;
  let jitter = 0;
  if (action === "idle" || action === "walk" || action === "run") {
    bob = Math.sin(elapsed * pers.bobSpeed) * pers.bob + pers.slouch;
    if (pers.jitter) jitter = (Math.floor(elapsed * 14) % 3 - 1) * 0.6;
  }

  const scale = state.scale;
  const baseline = 208;
  const cx = 240 + jitter * scale;

  ctx.save();
  ctx.globalAlpha = 0.42;
  ctx.fillStyle = "#000";
  ctx.beginPath();
  ctx.ellipse(cx, baseline + 2, 10 * scale, 3 * scale, 0, 0, Math.PI * 2);
  ctx.fill();
  ctx.restore();

  ctx.save();
  ctx.translate(cx, baseline + bob * scale);
  ctx.scale(scale, scale);
  ctx.translate(-24, -48);
  drawCharacter(ctx, 0, 0, 1, {
    action,
    dir: state.dir,
    frame: anim.frame,
    palette: pers.palette,
    hair: state.hair,
    outfit: state.outfit,
    face: state.face,
  });
  ctx.restore();
}

function drawLineupCard(canvas, personalityId, outfitId, scale) {
  const g = canvas.getContext("2d");
  const w = 120, h = 160;
  canvas.width = w;
  canvas.height = h;
  g.imageSmoothingEnabled = false;

  const bg = g.createLinearGradient(0, 0, 0, h);
  bg.addColorStop(0, "#181b28");
  bg.addColorStop(1, "#0d0f17");
  g.fillStyle = bg;
  g.fillRect(0, 0, w, h);

  g.fillStyle = "#111522";
  g.fillRect(0, 126, w, 34);
  g.strokeStyle = "#252b3d";
  g.beginPath();
  g.moveTo(0, 126.5);
  g.lineTo(w, 126.5);
  g.stroke();

  const pers = PERSONALITIES[personalityId];
  const baseline = 124;
  g.save();
  g.globalAlpha = 0.4;
  g.fillStyle = "#000";
  g.beginPath();
  g.ellipse(w / 2, baseline + 1, 10 * scale, 3 * scale, 0, 0, Math.PI * 2);
  g.fill();
  g.restore();

  g.save();
  g.translate(w / 2, baseline);
  g.scale(scale, scale);
  g.translate(-24, -48);
  drawCharacter(g, 0, 0, 1, {
    action: "idle",
    dir: 0,
    frame: 0,
    palette: pers.palette,
    hair: pers.hair,
    outfit: outfitId,
    face: pers.face,
  });
  g.restore();
}

/* ---------------------------------------------------------------- animation */

function frameCount(action, dir) {
  if (action === "rotate") return meta.actions.rotate.frames[0];
  return meta.actions[action].frames[DIRS[dir].row];
}

function frameDuration(action, dir, frame) {
  if (action === "rotate") return meta.frames.rotate[0][frame].dur;
  return meta.frames[action][DIRS[dir].row][frame].dur;
}

function speedFor(action) {
  const p = PERSONALITIES[state.personality];
  if (action === "idle") return p.idleSpeed;
  if (action === "walk") return p.walkSpeed;
  if (action === "run") return p.runSpeed;
  if (action === "punch") return p.punchSpeed;
  return 1;
}

function tickAnim(dt) {
  const action = state.action;
  const count = frameCount(action, state.dir);
  const speed = speedFor(action);
  anim.t += dt * speed * 1000;
  const dur = frameDuration(action, state.dir, anim.frame);
  if (anim.t >= dur) {
    anim.t -= dur;
    anim.frame++;
    if (anim.frame >= count) {
      if (meta.actions[action].loop) {
        anim.frame = 0;
      } else {
        anim.frame = 0;
        setAction("idle", false);
      }
    }
  }
}

function loop(t) {
  const now = t / 1000;
  const dt = last ? Math.min(now - last, 0.05) : 0.016;
  last = now;
  elapsed += dt;
  tickAnim(dt);

  if (state.action === "idle" && elapsed > nextIdleQuip) {
    showQuip(randomQuip());
    nextIdleQuip = elapsed + 7 + Math.random() * 5;
  }

  drawStage();
  requestAnimationFrame(loop);
}

/* ---------------------------------------------------------------- UI */

function randomQuip() {
  const q = PERSONALITIES[state.personality].quips;
  return q[Math.floor(Math.random() * q.length)];
}

function showQuip(text) {
  quipEl.textContent = text;
  quipEl.classList.add("show");
  clearTimeout(quipTimeout);
  quipTimeout = setTimeout(() => quipEl.classList.remove("show"), 2300);
}

function setPersonality(id) {
  const p = PERSONALITIES[id];
  state.personality = id;
  state.hair = p.hair;
  state.outfit = p.outfit;
  state.face = p.face;
  state.action = "idle";
  anim.frame = 0;
  anim.t = 0;
  updateActive();
  updateCode();
  writeHash();
  showQuip(randomQuip());
}

function setHair(id) {
  state.hair = id;
  updateActive();
  updateCode();
  writeHash();
}

function setOutfit(id) {
  state.outfit = id;
  updateActive();
  updateCode();
  writeHash();
}

function setFace(id) {
  state.face = id;
  updateActive();
  updateCode();
  writeHash();
}

function setAction(id, announce = true) {
  state.action = id;
  anim.frame = 0;
  anim.t = 0;
  if (announce) {
    if (id === "punch") showQuip(randomQuip());
    if (id === "jump") nextIdleQuip = elapsed + 5;
  }
  updateActive();
  writeHash();
}

function setDir(id) {
  state.dir = id;
  updateActive();
  writeHash();
}

function setScale(n) {
  state.scale = n;
  updateActive();
  writeHash();
}

function setLineupScale(n) {
  state.lineupScale = n;
  updateActive();
  renderLineup();
}

function randomize() {
  const pIds = Object.keys(PERSONALITIES);
  const hIds = Object.keys(HAIRS);
  const oIds = Object.keys(OUTFITS);
  const fIds = Object.keys(FACES);
  state.personality = pIds[Math.floor(Math.random() * pIds.length)];
  state.hair = hIds[Math.floor(Math.random() * hIds.length)];
  state.outfit = oIds[Math.floor(Math.random() * oIds.length)];
  state.face = fIds[Math.floor(Math.random() * fIds.length)];
  state.action = "idle";
  anim.frame = 0;
  anim.t = 0;
  updateActive();
  updateCode();
  writeHash();
  showQuip(randomQuip());
}

function updateCode() {
  const p = state.personality.slice(0, 3).toUpperCase();
  codeEl.textContent = [
    p,
    HAIRS[state.hair].code,
    OUTFITS[state.outfit].code,
    FACES[state.face].code,
  ].join("-");
}

function updateActive() {
  document.querySelectorAll("[data-personality]").forEach((b) => {
    b.classList.toggle("active", b.dataset.personality === state.personality);
  });
  document.querySelectorAll("[data-hair]").forEach((b) => {
    b.classList.toggle("active", b.dataset.hair === state.hair);
  });
  document.querySelectorAll("[data-outfit]").forEach((b) => {
    b.classList.toggle("active", b.dataset.outfit === state.outfit);
  });
  document.querySelectorAll("[data-face]").forEach((b) => {
    b.classList.toggle("active", b.dataset.face === state.face);
  });
  document.querySelectorAll("[data-action]").forEach((b) => {
    b.classList.toggle("active", b.dataset.action === state.action);
  });
  document.querySelectorAll("[data-dir]").forEach((b) => {
    b.classList.toggle("active", Number(b.dataset.dir) === state.dir);
  });
  document.querySelectorAll("[data-scale]").forEach((b) => {
    b.classList.toggle("active", Number(b.dataset.scale) === state.scale);
  });
  document.querySelectorAll("[data-lineup-scale]").forEach((b) => {
    b.classList.toggle("active", Number(b.dataset.lineupScale) === state.lineupScale);
  });
}

function bindUI() {
  document.querySelectorAll("[data-personality]").forEach((b) => {
    b.addEventListener("click", () => setPersonality(b.dataset.personality));
  });
  document.querySelectorAll("[data-hair]").forEach((b) => {
    b.addEventListener("click", () => setHair(b.dataset.hair));
  });
  document.querySelectorAll("[data-outfit]").forEach((b) => {
    b.addEventListener("click", () => setOutfit(b.dataset.outfit));
  });
  document.querySelectorAll("[data-face]").forEach((b) => {
    b.addEventListener("click", () => setFace(b.dataset.face));
  });
  document.querySelectorAll("[data-action]").forEach((b) => {
    b.addEventListener("click", () => setAction(b.dataset.action));
  });
  document.querySelectorAll("[data-dir]").forEach((b) => {
    b.addEventListener("click", () => setDir(Number(b.dataset.dir)));
  });
  document.querySelectorAll("[data-scale]").forEach((b) => {
    b.addEventListener("click", () => setScale(Number(b.dataset.scale)));
  });
  document.querySelectorAll("[data-lineup-scale]").forEach((b) => {
    b.addEventListener("click", () => setLineupScale(Number(b.dataset.lineupScale)));
  });
  document.getElementById("randomize").addEventListener("click", randomize);
}

function renderLineup() {
  const rows = [
    { p: "sunny", o: "tee" },
    { p: "sunny", o: "hoodie" },
    { p: "sunny", o: "overalls" },
    { p: "rusty", o: "tee" },
    { p: "rusty", o: "hoodie" },
    { p: "rusty", o: "overalls" },
    { p: "nia", o: "tee" },
    { p: "nia", o: "hoodie" },
    { p: "nia", o: "overalls" },
  ];
  lineupEl.innerHTML = "";
  for (const item of rows) {
    const pers = PERSONALITIES[item.p];
    const card = document.createElement("div");
    card.className = "lineup-card";
    const canvas = document.createElement("canvas");
    drawLineupCard(canvas, item.p, item.o, state.lineupScale);
    const label = document.createElement("div");
    label.className = "lineup-label";
    label.innerHTML = `<strong>${pers.name}</strong> · ${HAIRS[pers.hair].name} · ${OUTFITS[item.o].name}`;
    card.appendChild(canvas);
    card.appendChild(label);
    lineupEl.appendChild(card);
  }
}

function updateSize() {
  const total = ASSET_SIZES.base + ASSET_SIZES.meta + ASSET_SIZES.hair + ASSET_SIZES.outfit + ASSET_SIZES.face;
  const kb = (n) => (n / 1024).toFixed(1) + " KB";
  sizeEl.textContent =
    `prototype payload ${kb(total)} · base ${kb(ASSET_SIZES.base)} · ` +
    `overlays ${kb(ASSET_SIZES.hair + ASSET_SIZES.outfit + ASSET_SIZES.face)} · ` +
    `metadata ${kb(ASSET_SIZES.meta)} (JSON; final game uses a compact binary)`;
}

init();
