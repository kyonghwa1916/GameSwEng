"use strict";

const byId = (id) => document.getElementById(id);
const labels = {
    monster_defeated: "몹 격퇴", monster_respawned: "몹 재출현",
    murder: "살인", rumor: "소문·소식", quest_accepted: "의뢰 수락",
    quest_progress: "의뢰 진행", quest_completed: "의뢰 완료", choice: "선택",
    travel: "지역 이동", player_rescued: "플레이어 구조", system: "시스템",
    relationship: "교류 관계", life_day: "하루", natural_death: "노환·추모", succession: "역할 계승", stay_result: "정착·귀환", character_transition: "새 체류자"
};
const state = { snapshot: null, timer: null, paused: false, busy: false, base: "" };

function element(tag, text = "", className = "") {
    const node = document.createElement(tag);
    node.textContent = text;
    if (className) node.className = className;
    return node;
}

function setConnection(text, kind) {
    byId("connection").textContent = text;
    byId("connection").className = "badge " + kind;
}

function showError(message) {
    byId("error").textContent = message;
    byId("error").hidden = !message;
}

function endpoint(value) {
    const url = new URL(value);
    if (url.protocol !== "http:" || !["127.0.0.1", "localhost"].includes(url.hostname) ||
        url.username || url.password || url.search || url.hash) {
        throw new Error("조회 주소는 로컬 HTTP 주소를 사용하세요. 예: http://127.0.0.1:8765");
    }
    return url.origin;
}

function number(value, fallback = "미관측") {
    return Number.isFinite(value) ? String(value) : fallback;
}

function fixed(value, decimals = 0) {
    return Number.isFinite(value) ? value.toFixed(decimals) : "미제공";
}


function svgNode(tag, attributes, text = "") {
    const node = document.createElementNS("http://www.w3.org/2000/svg", tag);
    for (const [key, value] of Object.entries(attributes)) node.setAttribute(key, String(value));
    node.textContent = text;
    return node;
}

function renderLife(snapshot) {
    const life = snapshot.life;
    const supper = snapshot.supper;
    if (supper) {
        const dish = supper.crop === "squash" ? "단호박죽" : "뭇국";
        const invitation = supper.crop === "none" ? "다음 수확을 기다리는 중" :
            supper.ready ? dish + " · 식탁에 준비됨" : supper.day + "일차 " + dish + " 약속";
        byId("supper-status").textContent = invitation + " · 함께한 식사 " + supper.served + "회";
    }
    if (!life?.relationships) return;
    byId("life-person").textContent = String(life.activeCharacterId);
    byId("life-year").textContent = life.year + "년 · " + life.age + "세";
    byId("life-day").textContent = life.day + "일";
    byId("life-clock").textContent = "30일 체류 · " + snapshot.ui.timeScale + "배속" + (snapshot.ui.modalOpen || snapshot.ui.helpOpen || snapshot.ui.exitPending ? " · 대화/확인 중 멈춤" : "");
    byId("life-adaptation").textContent = life.adaptation;
    byId("life-streak").textContent = life.stableDays + "일";
    byId("life-community").textContent = life.communityScore;
    byId("life-result").textContent = life.outcome + (life.callPending ? " · 결과 통화 대기" : "");
    byId("life-farm").textContent = "수확 " + life.farming.harvests + "회 · " + (life.farming.plantedDay < 0 ? "씨앗 심기 대기" : "심은 날 " + life.farming.plantedDay + "일 · 돌봄 " + life.farming.waterings + "회");
    const selected = byId("town-filter").value;
    const visible = life.relationships.filter(bond => selected === "all" || String(snapshot.npcs.find(npc => npc.id === "npc-" + bond.residentId)?.townId) === selected);
    byId("life-bonds").replaceChildren(...visible.map(bond => {
        const row = element("tr");
        const greeting = bond.todayMask & 1 ? "안부 완료" : "안부 가능";
        const listening = bond.todayMask & 2 ? "이야기 완료" : "이야기 가능";
        const values = [bond.name + " · " + (bond.generation + 1) + "대", bond.age + "세 · " + bond.role,
            bond.affinity, bond.trust, bond.familiarity, bond.score, greeting + " / " + listening,
            bond.inheritedChoice ? "선택 " + bond.inheritedChoice + " 계승" : "새로운 기록"];
        for (const value of values) row.append(element("td", String(value)));
        row.title = bond.personId + "\n" + bond.preference + "\n" + bond.legacy;
        return row;
    }));
    const network = byId("life-network");
    const shapes = [];
    for (let i = 0; i < life.relationships.length; ++i) {
        const bond = life.relationships[i];
        const angle = i * Math.PI * 2 / 7 - Math.PI / 2;
        const x = 460 + Math.cos(angle) * 340, y = 170 + Math.sin(angle) * 117;
        shapes.push(svgNode("line", {x1:460, y1:170, x2:x, y2:y, stroke:bond.score >= 30 ? "#73d9c3" : "#43546a", "stroke-width":1 + bond.score / 16}));
        const group = svgNode("g", {});
        group.append(svgNode("circle", {cx:x, cy:y, r:22, fill:"#1c3b36", stroke:"#73d9c3"}),
            svgNode("text", {x, y:y+5, "text-anchor":"middle", fill:"#e8edf5", "font-size":14}, bond.score),
            svgNode("text", {x, y:y+42, "text-anchor":"middle", fill:"#e8edf5", "font-size":13}, bond.name));
        group.append(svgNode("title", {}, bond.name + ": 호감 " + bond.affinity + " · 신뢰 " + bond.trust + " · 친숙함 " + bond.familiarity));
        shapes.push(group);
    }
    shapes.push(svgNode("circle", {cx:460,cy:170,r:42,fill:"#453620",stroke:"#e9b979"}),
        svgNode("text", {x:460,y:167,"text-anchor":"middle",fill:"#e9b979","font-size":14}, "체류자 " + life.activeCharacterId),
        svgNode("text", {x:460,y:188,"text-anchor":"middle",fill:"#e8edf5","font-size":12}, life.outcome));
    network.replaceChildren(...shapes);
    byId("life-character-count").textContent = "보존 " + life.characters.length + "명";
    const history = life.characters.slice().reverse().map(person => {
        const card = element("article", "", "life-record");
        card.append(element("strong", "체류자 " + person.id + " · " + person.outcome),
            element("p", person.arrivalYear + "년 도착 · 적응도 " + person.adaptation + " · 교류 " + person.contacts + "회 · 수확 " + person.harvests + "회"),
            element("small", person.alive ? "현재 " + person.age + "세 · 다른 인물로 플레이해도 생애 기록을 유지합니다." : person.deathYear + "년 노환으로 별세 · 생전의 " + person.outcome + " 기록 보존"));
        const choices = person.choices.map((choice, i) => choice ? (i+1) + "번 부탁의 선택 " + choice : "").filter(Boolean);
        if (choices.length) card.append(element("p", choices.join(" · "), "footnote"));
        if (person.relationships) {
            const details = element("details");
            details.append(element("summary", "이 인물이 남긴 관계 수치"));
            for (const relation of person.relationships) {
                const role = life.relationships[relation.residentId]?.role || "주민";
                details.append(element("p", role + " · " + (relation.generation + 1) + "대 인물: 호감 " + relation.affinity + ", 신뢰 " + relation.trust + ", 친숙함 " + relation.familiarity));
            }
            card.append(details);
        }
        return card;
    });
    byId("life-characters").replaceChildren(...(history.length ? history : [element("p", "첫 한 달을 살아가고 있습니다. 다음 체류자를 맞아도 이전 인물의 기록은 사라지지 않습니다.", "empty")]));
    byId("life-memorial-count").textContent = "주민 " + life.memorials.length + "명";
    const memorials = life.memorials.slice().reverse().map(person => {
        const card = element("article", "", "life-record memorial");
        card.append(element("strong", person.name + " · " + (person.generation + 1) + "대"),
            element("p", person.birthYear + "–" + person.deathYear + "년 · " + person.cause),
            element("small", "마지막으로 함께한 체류자와의 관계 " + person.bondAtDeath + " · 남긴 일과 선택은 마을에 이어집니다."));
        return card;
    });
    byId("life-memorials").replaceChildren(...(memorials.length ? memorials : [element("p", "아직 추모 기록이 없습니다. 해가 바뀌거나 다음 체류자를 맞을 때 노화·수명을 판정합니다.", "empty")]));
}

function render(snapshot) {
    renderLife(snapshot);
    const selectedTown = byId("town-filter").value;
    const townNames = new Map(snapshot.towns.map((town) => [town.id, town.name]));
    const npcNames = new Map(snapshot.npcs.flatMap((npc) => [[npc.id, npc.name], [npc.personId, npc.name]]));
    for (const person of snapshot.life?.memorials || []) npcNames.set("resident-" + person.residentId + "-person-" + person.generation, person.name + " · 추모");

    const oldFilter = selectedTown;
    byId("town-filter").replaceChildren(element("option", "전체 마을"));
    byId("town-filter").firstChild.value = "all";
    for (const town of snapshot.towns) {
        const option = element("option", town.name);
        option.value = String(town.id);
        byId("town-filter").append(option);
    }
    byId("town-filter").value = oldFilter;
    if (byId("town-filter").selectedIndex < 0) byId("town-filter").value = "all";
    const townFilter = byId("town-filter").value;
    const matchesTown = (townId) => townFilter === "all" || String(townId) === townFilter;

    byId("total-towns").textContent = snapshot.towns.length;
    byId("total-npcs").textContent = snapshot.totals.npcCount;
    byId("total-monsters").textContent = snapshot.totals.loadedMonsterCount;
    byId("total-murders").textContent = snapshot.totals.murderCount;
    byId("total-rumors").textContent = snapshot.totals.rumorCount;
    byId("world-time").textContent =
        "현재 지역: " + (townNames.get(snapshot.currentTownId) || "미상") +
        " · 게임 시간 " + fixed(snapshot.player.gameHour, 1) +
        (Number.isFinite(snapshot.player.gameHour) ? "시" : "");
    byId("updated").textContent =
        "마지막 수신 " + new Date(snapshot.timestamp).toLocaleTimeString("ko-KR") +
        " · 상태 번호 " + snapshot.sequence;

    const townNodes = snapshot.towns.map((town) => {
        const card = element("button", "", "town-card" +
            (town.loaded ? " current" : "") +
            (townFilter === String(town.id) ? " selected" : ""));
        card.type = "button";
        card.setAttribute("aria-label", town.name + " 주민 및 사건 필터");
        card.addEventListener("click", () => {
            byId("town-filter").value = townFilter === String(town.id) ? "all" : String(town.id);
            render(state.snapshot);
        });
        const heading = element("div", "", "town-title");
        heading.append(element("strong", town.name),
            element("span", town.mood, "badge " +
                "calm"));
        card.append(heading, element("p", town.disposition, "disposition"));
        const tensionLabel = element("small", "이웃과의 관계 " + (town.relationshipScore ?? 0) + " / 100", "town-meta");
        const meter = element("meter", "", "tension");
        meter.min = 0;
        meter.max = 100;
        meter.value = town.relationshipScore ?? 0;
        meter.setAttribute("aria-label", town.name + " 이웃과의 관계");
        meter.title = "이 지역 이웃들과 맺은 현재 관계의 평균입니다. 적응도와는 별도입니다.";
        card.append(tensionLabel, meter);
        card.append(element("p", "주민 " + town.npcCount + "명 · 이름을 나눈 이웃 " + (town.knownPeople ?? 0) + "명", "town-counts"));
        let observation = "미관측";
        if (town.loaded) observation = "현재 로딩 · 실시간 관측";
        else if (town.observedAtSeconds !== null) {
            const seconds = Math.max(0, snapshot.elapsedSeconds - town.observedAtSeconds);
            observation = "마지막 관측 " + Math.floor(seconds) + "초 전";
        }
        card.append(element("p", observation, "town-meta"),
            element("p", "함께 마친 작은 부탁 " + town.completedQuests + "건", "town-meta"));
        return card;
    });
    byId("towns").replaceChildren(...townNodes);

    const npcs = snapshot.npcs.filter((npc) => matchesTown(npc.townId));
    byId("npc-count").textContent = "등록 " + npcs.length + "명";
    const rows = npcs.map((npc) => {
        const row = element("tr");
        const deployment = !npc.actorPresent ? "액터 없음" : !npc.enabled ? "비활성" :
            npc.visible ? "화면 표시 중" : "화면 미표시";
        const life = npc.alive === null ? "미제공" : npc.alive ? "생존" : "사망";
        const activity = [npc.activity, npc.homeAddress, npc.status].filter(Boolean).join(" · ");
        const values = [npc.name, townNames.get(npc.townId) || "미상", activity,
            life + " · " + number(npc.age) + "세 · " + (Number.isFinite(npc.generation) ? npc.generation + 1 : 1) + "대",
            npc.questDone + " / " + npc.questTotal, npc.choice ? "선택 " + npc.choice : "미선택",
            deployment, fixed(npc.x) + ", " + fixed(npc.y)];
        for (const value of values) row.append(element("td", value));
        return row;
    });
    if (!rows.length) {
        const row = element("tr");
        const cell = element("td", "선택한 지역에 등록된 주민이 없습니다.", "empty");
        cell.colSpan = 8;
        row.append(cell);
        rows.push(row);
    }
    byId("npcs").replaceChildren(...rows);

    byId("monster-town").textContent = townNames.get(snapshot.currentTownId) || "";
    const monsters = matchesTown(snapshot.currentTownId) ? snapshot.monsters : [];
    byId("monsters").replaceChildren(...monsters.map((monster, index) => {
        const row = element("div", "", "monster");
        const info = element("div", "약탈자 " + (index + 1));
        info.append(element("small",
            fixed(monster.x) + ", " + fixed(monster.y)));
        const status = !monster.enabled ? "비활성" : !Number.isFinite(monster.health) ?
            "체력 미제공" : monster.health > 0 ? "체력 " + monster.health :
            "격퇴 · 재출현까지 " + fixed(monster.respawnSeconds, 1) + "초";
        row.append(info, element("span", status, "badge " + (monster.health > 0 ? "warning" : "calm")));
        return row;
    }));
    if (!monsters.length) byId("monsters").append(element("p",
        "선택한 마을은 현재 로딩된 지역이 아닙니다. 마을 카드의 마지막 관측값을 확인하세요.", "empty"));

    const eventFilter = byId("event-filter").value;
    const events = snapshot.events.filter((event) =>
        (event.townId === null ? townFilter === "all" : matchesTown(event.townId)) &&
        (eventFilter === "all" || (eventFilter === "quest" ?
            event.eventType.startsWith("quest_") : event.eventType === eventFilter))).reverse();
    byId("event-retention").textContent =
        "표시 " + events.length + "건 · 최근 최대 " + snapshot.retention.eventLimit + "건 보관" +
        " · 이전 기록 " + snapshot.retention.droppedEvents + "건은 화면에서 제외" +
        (snapshot.logging?.eventsActive ? " · 파일 로그 기록 중" : " · 파일 로그 기록 중단");
    byId("events").replaceChildren(...events.map((event) => {
        const row = element("li", "", "event");
        const kind = element("div");
        kind.append(element("span", labels[event.eventType] || "기타",
            "badge " + (event.eventType === "murder" ? "danger" :
                event.eventType === "rumor" ? "warning" : "")));
        const time = element("time", new Date(event.timestamp).toLocaleTimeString("ko-KR"));
        time.dateTime = event.timestamp;
        kind.append(time);
        const content = element("div");
        content.append(element("p", event.description));
        const actorName = (id) => id === "player" ? "현재 체류자" : id.startsWith("character-") ? "체류자 " + id.slice(10) : npcNames.get(id) ||
            (id.includes("-monster-") ? "약탈자" : id ? "다른 액터" : "");
        const actor = actorName(event.actorId);
        const target = actorName(event.targetId);
        content.append(element("small",
            (townNames.get(event.townId) || "시스템") + (actor ? " · " + actor : "") +
            (target ? " → " + target : "") +
            (event.verification === "unverified" ? " · 미검증 정보" : "")));
        row.append(kind, content);
        return row;
    }));
    if (!events.length) byId("events").append(element("li", "해당 조건의 사건이 없습니다.", "empty"));
    byId("raw").textContent = JSON.stringify(snapshot, null, 2);
    byId("download").disabled = false;
}

function validate(snapshot) {
    if (snapshot?.schemaVersion !== 1 || snapshot.type !== "snapshot" ||
        typeof snapshot.sessionId !== "string" || !snapshot.totals || !snapshot.player ||
        !snapshot.retention || !Array.isArray(snapshot.towns) || !Array.isArray(snapshot.npcs) ||
        !Array.isArray(snapshot.monsters) || !Array.isArray(snapshot.events)) {
        throw new Error("지원하는 게임 상태 JSON 메시지가 아닙니다.");
    }
}

function schedule() {
    clearTimeout(state.timer);
    if (!state.paused) state.timer = setTimeout(poll, 1000);
}

async function poll() {
    if (state.busy) return;
    state.busy = true;
    clearTimeout(state.timer);
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 2000);
    try {
        const response = await fetch(state.base + "/api/state", {
            cache: "no-store", signal: controller.signal,
            headers: { Accept: "application/json" }
        });
        if (!response.ok) throw new Error("조회 응답 오류: " + response.status);
        const snapshot = await response.json();
        if (snapshot.type === "waiting") throw new Error("게임 상태가 아직 준비되지 않았습니다.");
        validate(snapshot);
        state.snapshot = snapshot;
        render(snapshot);
        const stale = Date.now() - Date.parse(snapshot.timestamp) > 3000;
        setConnection(state.paused ? "갱신 중지" : stale ? "상태 갱신 지연" : "실시간 연결",
            state.paused ? "" : stale ? "warning" : "online");
        showError(stale && !state.paused ?
            "조회 서버는 연결되어 있으나 게임 상태가 3초 이상 갱신되지 않았습니다. 마지막 관측값을 표시합니다." : "");
    } catch (error) {
        setConnection("연결 끊김", "offline");
        showError("게임과 연결할 수 없습니다. 실행 여부와 조회 서버 주소를 확인하세요. " +
            (error.name === "AbortError" ? "응답 시간이 초과되었습니다." : error.message) +
            (state.snapshot ? " 마지막 수신 상태를 표시하고 있습니다." : ""));
    } finally {
        clearTimeout(timeout);
        state.busy = false;
        schedule();
    }
}

byId("endpoint").value = location.protocol === "file:" ?
    "http://127.0.0.1:8765" : location.origin;
state.base = endpoint(byId("endpoint").value);
byId("connect").addEventListener("click", () => {
    try {
        if (state.busy) return;
        state.base = endpoint(byId("endpoint").value);
        state.paused = false;
        byId("pause").textContent = "자동 갱신 중지";
        poll();
    } catch (error) {
        showError(error.message);
    }
});
byId("refresh").addEventListener("click", poll);
byId("pause").addEventListener("click", () => {
    state.paused = !state.paused;
    byId("pause").textContent = state.paused ? "자동 갱신 재개" : "자동 갱신 중지";
    if (state.paused) {
        clearTimeout(state.timer);
        setConnection("갱신 중지", "");
    } else poll();
});
byId("town-filter").addEventListener("change", () => {
    if (state.snapshot) render(state.snapshot);
});
byId("event-filter").addEventListener("change", () => {
    if (state.snapshot) render(state.snapshot);
});
byId("download").addEventListener("click", () => {
    if (!state.snapshot) return;
    const blob = new Blob([JSON.stringify(state.snapshot, null, 2)], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = "세계상태_" + state.snapshot.sequence + ".json";
    anchor.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
});
window.addEventListener("beforeunload", () => clearTimeout(state.timer));
poll();
