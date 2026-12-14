(() => {
  const SCHOOLS = [
    { code: 'SG', name: 'Sacred Gate', color: 0x3b82f6, css: '#2563eb' },
    { code: 'MP', name: 'Mystic Peak', color: 0x10b981, css: '#059669' },
    { code: 'PH', name: 'Phoenix',     color: 0xef4444, css: '#dc2626' }
  ];

  function className(c) {
    if (c & 1 || c & 64) return 'Brawler';
    if (c & 2 || c & 128) return 'Swordsman';
    if (c & 4 || c & 256) return 'Archer';
    if (c & 8 || c & 512) return 'Shaman';
    if (c & 16 || c & 32) return 'Extreme';
    if (c & 1024 || c & 2048) return 'Gunner';
    if (c & 4096 || c & 8192) return 'Assassin';
    if (c & 16384 || c & 32768) return 'Magician';
    return 'Fighter';
  }

  let session = null;
  let selectedChar = null;
  let ws = null;
  let myNetId = null;

  // --- UI Helpers ---
  const $ = id => document.getElementById(id);
  function showScreen(id) {
    document.querySelectorAll('.screen').forEach(s => s.classList.remove('active'));
    $(id).classList.add('active');
  }

  async function refreshStatus() {
    try {
      const r = await fetch('/api/status');
      const d = await r.json();
      if (d.serverName) $('server-title').textContent = d.serverName;
      setPill('st-login', d.loginOnline);
      setPill('st-agent', d.agentOnline);
      setPill('st-field', d.fieldOnline);
      setPill('st-sql', d.sqlOnline);
    } catch {}
  }
  function setPill(id, ok) {
    const el = $(id);
    el.classList.remove('online', 'offline');
    el.classList.add(ok ? 'online' : 'offline');
  }
  refreshStatus();
  setInterval(refreshStatus, 8000);

  // --- Login ---
  async function doLogin(payload) {
    $('login-error').classList.add('hidden');
    try {
      const r = await fetch('/api/login', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload)
      });
      const d = await r.json();
      if (!d.ok) {
        $('login-error').textContent = d.error || 'เข้าสู่ระบบไม่สำเร็จ';
        $('login-error').classList.remove('hidden');
        return;
      }
      session = d;
      await loadCharacters();
      showScreen('screen-chars');
    } catch (err) {
      $('login-error').textContent = 'เชื่อมต่อ Web Server ไม่ได้: ' + err.message;
      $('login-error').classList.remove('hidden');
    }
  }

  $('login-form').addEventListener('submit', e => {
    e.preventDefault();
    doLogin({ userId: $('input-user').value.trim(), password: $('input-pass').value, demo: false });
  });
  $('btn-demo').addEventListener('click', () => {
    doLogin({ userId: $('input-user').value.trim() || 'GuestHero', demo: true });
  });
  $('btn-logout').addEventListener('click', () => {
    session = null; selectedChar = null;
    showScreen('screen-login');
  });

  async function loadCharacters() {
    $('account-info').textContent = `บัญชี: ${session.userId} ${session.isDemo ? '(Demo Mode)' : ''} • Points: ${Number(session.userPoint || 0).toLocaleString()}`;
    const r = await fetch('/api/characters?token=' + encodeURIComponent(session.token));
    const d = await r.json();
    const list = $('char-list');
    list.innerHTML = '';
    selectedChar = null;
    $('btn-enter-world').disabled = true;

    const chars = d.characters || [];
    if (chars.length === 0) {
      list.innerHTML = '<div style="color:#94a3b8;padding:20px;">ยังไม่มีตัวละครในบัญชีนี้ (สามารถสร้างตัวละครในเกมหลัก หรือลองเข้าโหมด Demo 3D ได้)</div>';
      return;
    }

    chars.forEach((c, idx) => {
      const sch = SCHOOLS[c.chaSchool % SCHOOLS.length] || SCHOOLS[0];
      const div = document.createElement('div');
      div.className = 'char-item';
      div.innerHTML = `
        <div class="char-item-name">${c.chaName}</div>
        <div class="char-item-meta">
          Lv.${c.chaLevel} • ${className(c.chaClass)}<br/>
          สถาบัน: <b style="color:${sch.css}">${sch.name}</b><br/>
          Gold: ${Number(c.chaMoney || 0).toLocaleString()}
        </div>`;
      div.addEventListener('click', () => {
        list.querySelectorAll('.char-item').forEach(x => x.classList.remove('selected'));
        div.classList.add('selected');
        selectedChar = c;
        $('btn-enter-world').disabled = false;
      });
      list.appendChild(div);
      if (idx === 0) div.click();
    });
  }

  $('btn-enter-world').addEventListener('click', () => {
    if (!selectedChar) return;
    showScreen('screen-world');
    startWorld(selectedChar);
  });

  $('btn-back-chars').addEventListener('click', () => {
    stopWorld();
    showScreen('screen-chars');
  });

  // =========================================================================
  // 3D WEBGL WORLD (THREE.JS)
  // =========================================================================
  let renderer, scene, camera, animId;
  let playerMesh, playerState;
  let moveTarget = null;
  let keys = {};
  let camYaw = 0.6, camPitch = 0.55, camDist = 16;
  let draggingRight = false, lastMouseX = 0, lastMouseY = 0;
  let remotePlayers = new Map();
  let monsters = [];
  let selectedMonster = null;
  let fxList = [];
  let lastNetSend = 0;

  function createHumanoidMesh(colorHex, scale = 1) {
    const group = new THREE.Group();
    const matBody = new THREE.MeshStandardMaterial({ color: colorHex, roughness: 0.45, metalness: 0.25 });
    const matSkin = new THREE.MeshStandardMaterial({ color: 0xf1c27d, roughness: 0.6 });
    const matDark = new THREE.MeshStandardMaterial({ color: 0x1e293b, roughness: 0.7 });

    const legs = new THREE.Mesh(new THREE.BoxGeometry(0.6, 0.85, 0.4), matDark);
    legs.position.y = 0.425; legs.castShadow = true; group.add(legs);

    const torso = new THREE.Mesh(new THREE.BoxGeometry(0.75, 0.95, 0.45), matBody);
    torso.position.y = 1.32; torso.castShadow = true; group.add(torso);

    const head = new THREE.Mesh(new THREE.SphereGeometry(0.32, 14, 14), matSkin);
    head.position.y = 2.08; head.castShadow = true; group.add(head);

    // Weapon glow blade
    const blade = new THREE.Mesh(
      new THREE.BoxGeometry(0.1, 1.35, 0.14),
      new THREE.MeshStandardMaterial({ color: 0x93c5fd, emissive: colorHex, emissiveIntensity: 0.45, metalness: 0.8, roughness: 0.2 })
    );
    blade.position.set(0.55, 1.35, 0.25);
    blade.rotation.x = 0.45;
    group.add(blade);
    group.userData.blade = blade;

    group.scale.setScalar(scale);
    return group;
  }

  function createMonsterMesh(name, x, z, maxHp, colorHex) {
    const group = new THREE.Group();
    const body = new THREE.Mesh(
      new THREE.DodecahedronGeometry(0.95, 0),
      new THREE.MeshStandardMaterial({ color: colorHex, roughness: 0.4, metalness: 0.3 })
    );
    body.position.y = 1.0; body.castShadow = true; group.add(body);
    const eyeMat = new THREE.MeshBasicMaterial({ color: 0xfef08a });
    const e1 = new THREE.Mesh(new THREE.SphereGeometry(0.12), eyeMat); e1.position.set(-0.28, 1.25, 0.75); group.add(e1);
    const e2 = new THREE.Mesh(new THREE.SphereGeometry(0.12), eyeMat); e2.position.set(0.28, 1.25, 0.75); group.add(e2);
    group.position.set(x, 0, z);
    scene.add(group);

    const tag = document.createElement('div');
    tag.className = 'float-tag';
    tag.style.color = '#fca5a5';
    tag.textContent = name;
    $('overlay-layer').appendChild(tag);

    return { name, mesh: group, homeX: x, homeZ: z, hp: maxHp, maxHp, alive: true, respawnAt: 0, tag };
  }

  function spawnFx(pos, colorHex, radius) {
    const ring = new THREE.Mesh(
      new THREE.RingGeometry(0.2, radius, 24),
      new THREE.MeshBasicMaterial({ color: colorHex, side: THREE.DoubleSide, transparent: true, opacity: 0.85 })
    );
    ring.rotation.x = -Math.PI / 2;
    ring.position.set(pos.x, 0.15, pos.z);
    scene.add(ring);
    fxList.push({ mesh: ring, born: performance.now(), life: 450 });
  }

  function floatDamage(worldPos, text, color = '#fbbf24') {
    const v = worldPos.clone(); v.y += 2.4; v.project(camera);
    const x = (v.x * 0.5 + 0.5) * window.innerWidth;
    const y = (-v.y * 0.5 + 0.5) * window.innerHeight;
    const el = document.createElement('div');
    el.className = 'float-dmg';
    el.style.left = x + 'px'; el.style.top = y + 'px'; el.style.color = color;
    el.textContent = text;
    $('overlay-layer').appendChild(el);
    setTimeout(() => el.remove(), 860);
  }

  function addChat(sender, text, isSys) {
    const box = $('chat-messages');
    const div = document.createElement('div');
    div.className = 'chat-line' + (isSys ? ' sys' : '');
    div.innerHTML = isSys ? `[${sender}] ${escapeHtml(text)}` : `<span class="sender">${escapeHtml(sender)}:</span> ${escapeHtml(text)}`;
    box.appendChild(div);
    box.scrollTop = box.scrollHeight;
  }
  function escapeHtml(s) {
    return String(s).replace(/[&<>"']/g, m => ({ '&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;' }[m]));
  }

  function updateHud() {
    const sch = SCHOOLS[playerState.chaSchool % SCHOOLS.length] || SCHOOLS[0];
    $('hud-school-badge').textContent = sch.code;
    $('hud-school-badge').style.background = sch.css;
    $('hud-name').textContent = playerState.chaName;
    $('hud-class-lv').textContent = `Lv.${playerState.chaLevel} • ${className(playerState.chaClass)}`;
    $('bar-hp').style.width = Math.max(0, Math.min(100, (playerState.hp / playerState.maxHp) * 100)) + '%';
    $('txt-hp').textContent = `HP ${playerState.hp} / ${playerState.maxHp}`;
    $('bar-mp').style.width = Math.max(0, Math.min(100, (playerState.mp / playerState.maxMp) * 100)) + '%';
    $('txt-mp').textContent = `MP ${playerState.mp} / ${playerState.maxMp}`;
    $('bar-sp').style.width = Math.max(0, Math.min(100, (playerState.sp / playerState.maxSp) * 100)) + '%';
    $('txt-sp').textContent = `SP ${playerState.sp} / ${playerState.maxSp}`;
    $('hud-gold').textContent = 'Gold: ' + Number(playerState.gold).toLocaleString();
    $('hud-online').textContent = 'Web Online: ' + (1 + remotePlayers.size);

    if (selectedMonster && selectedMonster.alive) {
      $('hud-target').classList.remove('hidden');
      $('target-name').textContent = selectedMonster.name;
      $('bar-target-hp').style.width = Math.max(0, (selectedMonster.hp / selectedMonster.maxHp) * 100) + '%';
      $('txt-target-hp').textContent = `${selectedMonster.hp} / ${selectedMonster.maxHp}`;
    } else {
      $('hud-target').classList.add('hidden');
    }
  }

  function castSkill(num) {
    if (!playerState) return;
    if (num === 4) {
      const heal = Math.round(playerState.maxHp * 0.3);
      playerState.hp = Math.min(playerState.maxHp, playerState.hp + heal);
      spawnFx(playerMesh.position, 0x22c55e, 2.2);
      floatDamage(playerMesh.position, '+' + heal + ' HP', '#4ade80');
      updateHud();
      return;
    }
    if (!selectedMonster || !selectedMonster.alive) {
      // Auto-select nearest alive monster within 16 units
      let best = null, bestD = 16;
      for (const m of monsters) {
        if (!m.alive) continue;
        const d = playerMesh.position.distanceTo(m.mesh.position);
        if (d < bestD) { bestD = d; best = m; }
      }
      if (!best) { addChat('ระบบ', 'ยังไม่มีเป้าหมายในระยะ (คลิกมอนสเตอร์ก่อน)', true); return; }
      selectedMonster = best;
    }
    const dist = playerMesh.position.distanceTo(selectedMonster.mesh.position);
    if (dist > 8.5) {
      moveTarget = selectedMonster.mesh.position.clone();
      addChat('ระบบ', 'กำลังเดินเข้าหาระยะโจมตี...', true);
      return;
    }
    const base = num === 1 ? 260 : num === 2 ? 520 : 880;
    const dmg = Math.round(base * (0.85 + Math.random() * 0.35) + playerState.chaLevel * 3);
    const fxColor = num === 1 ? 0x60a5fa : num === 2 ? 0xa855f7 : 0xf97316;
    spawnFx(selectedMonster.mesh.position, fxColor, num === 3 ? 3.5 : 2.0);
    selectedMonster.hp = Math.max(0, selectedMonster.hp - dmg);
    floatDamage(selectedMonster.mesh.position, '-' + dmg, num === 3 ? '#fb923c' : '#fbbf24');

    if (selectedMonster.hp <= 0) {
      selectedMonster.alive = false;
      selectedMonster.mesh.visible = false;
      selectedMonster.tag.style.display = 'none';
      selectedMonster.respawnAt = performance.now() + 8000;
      const dropGold = 1500 + Math.floor(Math.random() * 3500);
      playerState.gold += dropGold;
      addChat('ระบบ', `กำจัด ${selectedMonster.name} สำเร็จ! ได้รับ ${dropGold.toLocaleString()} Gold`, true);
      selectedMonster = null;
    }
    updateHud();
  }

  function startWorld(c) {
    stopWorld();
    $('overlay-layer').innerHTML = '';
    $('chat-messages').innerHTML = '';
    remotePlayers.clear();
    monsters = [];
    selectedMonster = null;
    fxList = [];

    const maxHp = Math.max(500, c.chaHP || 1500);
    const maxMp = Math.max(200, c.chaMP || 600);
    const maxSp = Math.max(200, c.chaSP || 400);
    playerState = {
      chaNum: c.chaNum, chaName: c.chaName, chaClass: c.chaClass,
      chaSchool: c.chaSchool, chaLevel: c.chaLevel,
      hp: maxHp, maxHp, mp: maxMp, maxMp, sp: maxSp, maxSp,
      gold: Number(c.chaMoney || 0)
    };

    const canvas = $('game-canvas');
    renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    renderer.setSize(window.innerWidth, window.innerHeight);
    renderer.shadowMap.enabled = true;

    scene = new THREE.Scene();
    scene.background = new THREE.Color(0x0c1424);
    scene.fog = new THREE.FogExp2(0x0c1424, 0.011);

    camera = new THREE.PerspectiveCamera(52, window.innerWidth / window.innerHeight, 0.1, 250);

    // Lighting
    scene.add(new THREE.AmbientLight(0x94a3b8, 0.75));
    const sun = new THREE.DirectionalLight(0xfff7ed, 1.15);
    sun.position.set(30, 50, 25);
    sun.castShadow = true;
    sun.shadow.mapSize.set(1024, 1024);
    scene.add(sun);

    // Ground plaza
    const ground = new THREE.Mesh(
      new THREE.PlaneGeometry(140, 140),
      new THREE.MeshStandardMaterial({ color: 0x162032, roughness: 0.9 })
    );
    ground.rotation.x = -Math.PI / 2;
    ground.receiveShadow = true;
    ground.name = 'ground';
    scene.add(ground);
    scene.add(new THREE.GridHelper(140, 40, 0x334155, 0x1e293b));

    // Plaza Monument + Pillars
    const monument = new THREE.Mesh(
      new THREE.CylinderGeometry(3.2, 4.0, 1.2, 8),
      new THREE.MeshStandardMaterial({ color: 0x334155, roughness: 0.6 })
    );
    monument.position.set(0, 0.6, 0);
    monument.receiveShadow = true;
    scene.add(monument);

    const crystal = new THREE.Mesh(
      new THREE.OctahedronGeometry(1.5, 0),
      new THREE.MeshStandardMaterial({ color: 0x38bdf8, emissive: 0x0284c7, emissiveIntensity: 0.7, roughness: 0.15 })
    );
    crystal.position.set(0, 3.6, 0);
    scene.add(crystal);

    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * Math.PI * 2;
      const pillar = new THREE.Mesh(
        new THREE.BoxGeometry(1.2, 6, 1.2),
        new THREE.MeshStandardMaterial({ color: 0x1e293b, roughness: 0.7 })
      );
      pillar.position.set(Math.cos(a) * 18, 3, Math.sin(a) * 18);
      pillar.castShadow = true;
      scene.add(pillar);
    }

    // Player mesh
    const sch = SCHOOLS[playerState.chaSchool % SCHOOLS.length] || SCHOOLS[0];
    playerMesh = createHumanoidMesh(sch.color, 1.0);
    playerMesh.position.set(0, 0, 8);
    scene.add(playerMesh);

    const myTag = document.createElement('div');
    myTag.className = 'float-tag';
    myTag.textContent = `[Lv.${playerState.chaLevel}] ${playerState.chaName}`;
    $('overlay-layer').appendChild(myTag);
    playerMesh.userData.tag = myTag;

    // Spawn interactive monsters around plaza
    const mobDefs = [
      ['Hooligan Lv.25', -14, -10, 1200, 0xef4444],
      ['Cyber Punk Lv.45', 14, -12, 2200, 0xf97316],
      ['Iron Guard Lv.80', -18, 12, 3600, 0xa855f7],
      ['Boss Mutant Lv.150', 18, 14, 7500, 0xe11d48]
    ];
    mobDefs.forEach(d => monsters.push(createMonsterMesh(d[0], d[1], d[2], d[3], d[4])));

    // Connect WebSocket for live multiplayer
    connectWs();
    updateHud();
    addChat('ระบบ', `ยินดีต้อนรับ ${playerState.chaName} เข้าสู่ RAN REBIRTH x64 (WebGL Phase 1)`, true);

    const raycaster = new THREE.Raycaster();
    const pointer = new THREE.Vector2();

    canvas.oncontextmenu = e => e.preventDefault();
    canvas.onmousedown = e => {
      if (e.button === 2) { draggingRight = true; lastMouseX = e.clientX; lastMouseY = e.clientY; return; }
      if (e.button !== 0) return;
      pointer.x = (e.clientX / window.innerWidth) * 2 - 1;
      pointer.y = -(e.clientY / window.innerHeight) * 2 + 1;
      raycaster.setFromCamera(pointer, camera);

      // Check monster click first
      const aliveMeshes = monsters.filter(m => m.alive).map(m => m.mesh);
      const mobHits = raycaster.intersectObjects(aliveMeshes, true);
      if (mobHits.length > 0) {
        let obj = mobHits[0].object;
        while (obj.parent && obj.parent !== scene) obj = obj.parent;
        selectedMonster = monsters.find(m => m.mesh === obj) || null;
        updateHud();
        return;
      }

      const hits = raycaster.intersectObject(ground);
      if (hits.length > 0) {
        moveTarget = hits[0].point.clone();
        moveTarget.y = 0;
        spawnFx(moveTarget, 0x38bdf8, 0.9);
      }
    };
    window.onmouseup = () => { draggingRight = false; };
    window.onmousemove = e => {
      if (!draggingRight) return;
      camYaw -= (e.clientX - lastMouseX) * 0.007;
      camPitch = Math.max(0.2, Math.min(1.25, camPitch + (e.clientY - lastMouseY) * 0.006));
      lastMouseX = e.clientX; lastMouseY = e.clientY;
    };
    canvas.onwheel = e => {
      camDist = Math.max(7, Math.min(34, camDist + e.deltaY * 0.015));
    };

    const clock = new THREE.Clock();
    function animate() {
      animId = requestAnimationFrame(animate);
      const dt = Math.min(0.05, clock.getDelta());
      const now = performance.now();

      crystal.rotation.y += dt * 0.9;
      crystal.position.y = 3.6 + Math.sin(now * 0.0025) * 0.35;

      // Player movement (WASD or click-to-move)
      let dx = 0, dz = 0;
      if (keys['KeyW'] || keys['ArrowUp']) dz -= 1;
      if (keys['KeyS'] || keys['ArrowDown']) dz += 1;
      if (keys['KeyA'] || keys['ArrowLeft']) dx -= 1;
      if (keys['KeyD'] || keys['ArrowRight']) dx += 1;

      const speed = 10.5;
      let moving = false;
      if (dx !== 0 || dz !== 0) {
        moveTarget = null;
        const len = Math.hypot(dx, dz);
        dx /= len; dz /= len;
        const sinY = Math.sin(camYaw), cosY = Math.cos(camYaw);
        const wx = dx * cosY + dz * sinY;
        const wz = -dx * sinY + dz * cosY;
        playerMesh.position.x = Math.max(-62, Math.min(62, playerMesh.position.x + wx * speed * dt));
        playerMesh.position.z = Math.max(-62, Math.min(62, playerMesh.position.z + wz * speed * dt));
        playerMesh.rotation.y = Math.atan2(wx, wz);
        moving = true;
      } else if (moveTarget) {
        const toX = moveTarget.x - playerMesh.position.x;
        const toZ = moveTarget.z - playerMesh.position.z;
        const d = Math.hypot(toX, toZ);
        if (d > 0.35) {
          const step = Math.min(d, speed * dt);
          playerMesh.position.x += (toX / d) * step;
          playerMesh.position.z += (toZ / d) * step;
          playerMesh.rotation.y = Math.atan2(toX, toZ);
          moving = true;
        } else {
          moveTarget = null;
        }
      }
      playerMesh.position.y = moving ? Math.abs(Math.sin(now * 0.014)) * 0.18 : 0;

      // Send position update over WebSocket (10 Hz)
      if (ws && ws.readyState === WebSocket.OPEN && now - lastNetSend > 100) {
        lastNetSend = now;
        ws.send(JSON.stringify({
          type: 'move',
          x: Number(playerMesh.position.x.toFixed(2)),
          y: Number(playerMesh.position.y.toFixed(2)),
          z: Number(playerMesh.position.z.toFixed(2)),
          rotY: Number(playerMesh.rotation.y.toFixed(2)),
          state: moving ? 'walk' : 'idle'
        }));
      }

      // Monsters idle patrol & respawn
      monsters.forEach((m, idx) => {
        if (!m.alive) {
          if (now >= m.respawnAt) {
            m.alive = true; m.hp = m.maxHp; m.mesh.visible = true; m.tag.style.display = 'block';
          }
          return;
        }
        const t = now * 0.0008 + idx * 1.7;
        m.mesh.position.x = m.homeX + Math.cos(t) * 2.5;
        m.mesh.position.z = m.homeZ + Math.sin(t) * 2.5;
        m.mesh.rotation.y = -t;
      });

      // FX fade
      for (let i = fxList.length - 1; i >= 0; i--) {
        const f = fxList[i];
        const age = (now - f.born) / f.life;
        if (age >= 1) { scene.remove(f.mesh); fxList.splice(i, 1); }
        else { f.mesh.scale.setScalar(1 + age * 1.1); f.mesh.material.opacity = 1 - age; }
      }

      // Camera orbit follow
      const targetPos = new THREE.Vector3(playerMesh.position.x, 1.8, playerMesh.position.z);
      camera.position.set(
        targetPos.x + Math.sin(camYaw) * Math.cos(camPitch) * camDist,
        targetPos.y + Math.sin(camPitch) * camDist,
        targetPos.z + Math.cos(camYaw) * Math.cos(camPitch) * camDist
      );
      camera.lookAt(targetPos);

      renderer.render(scene, camera);

      // Update floating tags + minimap
      projectTag(playerMesh.position, 2.6, myTag);
      monsters.forEach(m => { if (m.alive) projectTag(m.mesh.position, 2.3, m.tag); });
      remotePlayers.forEach(rp => projectTag(rp.mesh.position, 2.6, rp.tag));
      $('hud-coords').textContent = `X: ${Math.round(playerMesh.position.x)}, Z: ${Math.round(playerMesh.position.z)}`;
      drawMinimap();
    }
    animate();
  }

  function projectTag(pos, yOff, el) {
    const v = new THREE.Vector3(pos.x, pos.y + yOff, pos.z).project(camera);
    if (v.z > 1) { el.style.display = 'none'; return; }
    el.style.display = 'block';
    el.style.left = ((v.x * 0.5 + 0.5) * window.innerWidth) + 'px';
    el.style.top = ((-v.y * 0.5 + 0.5) * window.innerHeight) + 'px';
  }

  function drawMinimap() {
    const c = $('minimap-canvas');
    const ctx = c.getContext('2d');
    ctx.clearRect(0, 0, c.width, c.height);
    const mapToPx = v => (v / 140 + 0.5) * c.width;
    // Monsters (red)
    ctx.fillStyle = '#ef4444';
    monsters.forEach(m => { if (m.alive) { ctx.beginPath(); ctx.arc(mapToPx(m.mesh.position.x), mapToPx(m.mesh.position.z), 3, 0, Math.PI * 2); ctx.fill(); } });
    // Remote players (cyan)
    ctx.fillStyle = '#38bdf8';
    remotePlayers.forEach(rp => { ctx.beginPath(); ctx.arc(mapToPx(rp.mesh.position.x), mapToPx(rp.mesh.position.z), 3.5, 0, Math.PI * 2); ctx.fill(); });
    // Self (green)
    ctx.fillStyle = '#22c55e';
    ctx.beginPath(); ctx.arc(mapToPx(playerMesh.position.x), mapToPx(playerMesh.position.z), 4.5, 0, Math.PI * 2); ctx.fill();
  }

  function connectWs() {
    const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
    ws = new WebSocket(`${proto}//${location.host}/ws`);
    ws.onopen = () => {
      ws.send(JSON.stringify({
        type: 'join',
        chaNum: playerState.chaNum,
        chaName: playerState.chaName,
        chaClass: playerState.chaClass,
        chaSchool: playerState.chaSchool,
        chaLevel: playerState.chaLevel,
        maxHp: playerState.maxHp,
        x: playerMesh.position.x,
        z: playerMesh.position.z
      }));
    };
    ws.onmessage = e => {
      try {
        const msg = JSON.parse(e.data);
        if (msg.type === 'welcome') {
          myNetId = msg.id;
          (msg.players || []).forEach(spawnRemotePlayer);
          updateHud();
        } else if (msg.type === 'player_join') {
          spawnRemotePlayer(msg.player);
          updateHud();
        } else if (msg.type === 'player_move') {
          const rp = remotePlayers.get(msg.id);
          if (rp) {
            rp.mesh.position.set(msg.x, msg.y || 0, msg.z);
            rp.mesh.rotation.y = msg.rotY || 0;
          }
        } else if (msg.type === 'player_leave') {
          const rp = remotePlayers.get(msg.id);
          if (rp) { scene.remove(rp.mesh); rp.tag.remove(); remotePlayers.delete(msg.id); updateHud(); }
        } else if (msg.type === 'chat') {
          addChat(msg.sender, msg.text, !!msg.system);
        }
      } catch {}
    };
  }

  function spawnRemotePlayer(p) {
    if (!p || p.id === myNetId || remotePlayers.has(p.id)) return;
    const sch = SCHOOLS[(p.chaSchool || 0) % SCHOOLS.length] || SCHOOLS[0];
    const mesh = createHumanoidMesh(sch.color, 1.0);
    mesh.position.set(p.x || 0, p.y || 0, p.z || 0);
    scene.add(mesh);
    const tag = document.createElement('div');
    tag.className = 'float-tag';
    tag.style.color = '#7dd3fc';
    tag.textContent = `[Lv.${p.chaLevel || 1}] ${p.chaName || 'Player'}`;
    $('overlay-layer').appendChild(tag);
    remotePlayers.set(p.id, { mesh, tag });
  }

  function stopWorld() {
    if (animId) { cancelAnimationFrame(animId); animId = null; }
    if (ws) { try { ws.close(); } catch {} ws = null; }
    if (renderer) { renderer.dispose(); renderer = null; }
  }

  // --- Global Keyboard & Chat & Skills ---
  window.addEventListener('keydown', e => {
    if (document.activeElement && document.activeElement.tagName === 'INPUT') return;
    keys[e.code] = true;
    if (e.code === 'Digit1' || e.code === 'Space') castSkill(1);
    else if (e.code === 'Digit2') castSkill(2);
    else if (e.code === 'Digit3') castSkill(3);
    else if (e.code === 'Digit4') castSkill(4);
  });
  window.addEventListener('keyup', e => { keys[e.code] = false; });
  window.addEventListener('resize', () => {
    if (renderer && camera) {
      camera.aspect = window.innerWidth / window.innerHeight;
      camera.updateProjectionMatrix();
      renderer.setSize(window.innerWidth, window.innerHeight);
    }
  });

  document.querySelectorAll('.skill-btn').forEach(btn => {
    btn.addEventListener('click', () => castSkill(Number(btn.dataset.skill)));
  });

  $('chat-form').addEventListener('submit', e => {
    e.preventDefault();
    const text = $('chat-input').value.trim();
    if (!text) return;
    $('chat-input').value = '';
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({ type: 'chat', text }));
    } else {
      addChat(playerState.chaName, text, false);
    }
  });
})();
