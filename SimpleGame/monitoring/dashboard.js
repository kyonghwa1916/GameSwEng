"use strict";

const byId = (id) => document.getElementById(id);
const labels = {
    monster_defeated: "몹 격퇴", monster_respawned: "몹 재출현",
    murder: "살인", rumor: "소문·소식", quest_accepted: "의뢰 수락",
    quest_progress: "의뢰 진행", quest_completed: "의뢰 완료", choice: "선택",
    travel: "지역 이동", player_rescued: "플레이어 구조", system: "시스템"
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

function render(snapshot) {
    const selectedTown = byId("town-filter").value;
    const townNames = new Map(snapshot.towns.map((town) => [town.id, town.name]));
    const npcNames = new Map(snapshot.npcs.map((npc) => [npc.id, npc.name]));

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
                (town.recentMurders ? "danger" : town.tension > 0 ? "warning" : "calm")));
        card.append(heading, element("p", town.disposition, "disposition"));
        const tensionLabel = element("small", "긴장도 " + town.tension + " / 100", "town-meta");
        const meter = element("meter", "", "tension");
        meter.min = 0;
        meter.max = 100;
        meter.value = town.tension;
        meter.setAttribute("aria-label", town.name + " 긴장도");
        meter.title = town.moodReason;
        card.append(tensionLabel, meter);
        card.append(element("p", "NPC " + town.npcCount + "명 · 몹 " +
            number(town.monsterCount) + (town.monsterCount === null ? "" : "마리"), "town-counts"));
        let observation = "미관측";
        if (town.loaded) observation = "현재 로딩 · 실시간 관측";
        else if (town.observedAtSeconds !== null) {
            const seconds = Math.max(0, snapshot.elapsedSeconds - town.observedAtSeconds);
            observation = "마지막 관측 " + Math.floor(seconds) + "초 전";
        }
        card.append(element("p", observation, "town-meta"),
            element("p", "격퇴 " + town.defeatedCount + " · 살인 " +
                town.murderCount + " · 소문 " + town.rumorCount, "town-meta"));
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
        const values = [npc.name, townNames.get(npc.townId) || "미상", npc.status,
            life + (Number.isFinite(npc.health) ? " · 체력 " + npc.health : ""),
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
        const actorName = (id) => id === "player" ? "플레이어" : npcNames.get(id) ||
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
