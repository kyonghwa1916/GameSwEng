#pragma once

#include <memory>
#include <string>
#include <vector>

namespace game
{
enum class WorldEventType
{
    MonsterDefeated,
    MonsterRespawned,
    Murder,
    Rumor,
    QuestAccepted,
    QuestProgress,
    QuestCompleted,
    Choice,
    Travel,
    PlayerRescued,
    System
};

struct MonitorNpc
{
    std::string id, name, status;
    int townId = 0, questStage = 0, questDone = 0, questTotal = 0, choice = 0;
    float x = 0, y = 0;
    float health = -1;
    int alive = -1; // -1: not supplied by gameplay, 0: dead, 1: alive.
    bool actorPresent = false, enabled = false, visible = false;
};

struct MonitorTown
{
    int id = 0;
    std::string name, disposition;
    int npcCount = 0, enabledNpcCount = 0, completedQuests = 0;
    int monsterCount = -1, monsterCapacity = -1;
    bool loaded = false;
    double observedAt = -1;
};

struct MonitorMonster
{
    std::string id;
    float health = 0, respawnSeconds = 0, x = 0, y = 0;
    bool enabled = false;
};

struct MonitorSnapshot
{
    int currentTown = 0, playerLevel = 1;
    float playerHealth = 0, playerX = 0, playerY = 0, gameHour = 0;
    std::vector<MonitorNpc> npcs;
    std::vector<MonitorTown> towns;
    std::vector<MonitorMonster> monsters;
};

// Game thread supplies typed state/events. HTTP thread only reads a copied JSON payload.
class WorldMonitor
{
  public:
    WorldMonitor();
    ~WorldMonitor();
    WorldMonitor(const WorldMonitor &) = delete;
    WorldMonitor &operator=(const WorldMonitor &) = delete;

    bool Start(const std::wstring &baseDirectory, unsigned short port = 8765);
    void Stop();
    double ElapsedSeconds() const;
    void Publish(const MonitorSnapshot &snapshot);
    void Record(WorldEventType type,
                int townId,
                const std::string &description,
                const std::string &actorId = {},
                const std::string &targetId = {});
    void ResetTracking(const std::string &reason);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace game
