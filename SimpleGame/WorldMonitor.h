#pragma once

#include <memory>
#include <chrono>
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
    Relationship,
    LifeDay,
    NaturalDeath,
    Succession,
    StayResult,
    CharacterTransition,
    System
};

struct MonitorNpc
{
    std::string id, name, status, questTitle, questGoal;
    std::string personId;
    std::string homeAddress, activity;
    float homeX = 0, homeY = 0, destinationX = 0, destinationY = 0;
    bool moving = false, atHome = false;
    int age = 0, generation = 0, affinity = 0, trust = 0, familiarity = 0, relationship = 0;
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
    int relationshipScore = 0, knownPeople = 0;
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
    int playerExperience = 0, playerCoins = 0, playerWeapon = 0, completedQuests = 0, ending = 0;
    float playerHealth = 0, playerX = 0, playerY = 0, gameHour = 0;
    int tutorialStage = 0, tutorialPage = 0;
    bool journalOpen = false, modalOpen = false, resetPending = false;
    bool helpOpen = false, exitPending = false, hasNavigation = false;
    int timeScale = 1;
    float cameraZoom = 1.5f, cameraTargetZoom = 1.5f;
    int mealCrop=-1, mealDay=0, mealsServed=0, interior=-1;
    bool mealReady=false, title=false, presentation=false;
    std::string focus;
    std::string lifeJson = "{}";
    bool socialMode = false;
    int destinationTown = 0;
    float targetX = 0, targetY = 0;
    std::string navigationLabel;
    std::string notice;
    std::string speaker, dialogue, objective;
    std::vector<std::string> options;
    std::vector<MonitorNpc> npcs;
    std::vector<MonitorTown> towns;
    std::vector<MonitorMonster> monsters;
};

struct MonitorCommand
{
    unsigned long long id = 0;
    std::string kind, name;
    int durationMs = 0;
    std::chrono::steady_clock::time_point expiresAt;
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
    // Called only by the game thread. Network requests enqueue bounded commands.
    bool TakeCommand(MonitorCommand &command);
    void FinishCommand(unsigned long long id, bool success, const std::string &message);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace game
