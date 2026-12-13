#pragma once

#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace game
{
constexpr int ResidentCount = 7;
constexpr double SecondsPerLifeDay = 120;
enum class StayOutcome
{
    Visiting,
    Settled,
    Returned,
    Deceased
};
enum class SocialAction
{
    Greeting,
    Listening,
    Sharing
};

struct ResidentDefinition
{
    const char *name, *successor, *role, *preference;
    int initialAge, lifespan;
    SocialAction favorite;
    const char *choiceA, *choiceB;
};

const std::array<ResidentDefinition, ResidentCount> &ResidentDefinitions();
const char *OutcomeName(StayOutcome outcome);

struct SocialBond
{
    int affinity = 0, trust = 0, familiarity = 0;
    int dailyMask = 0, generation = 0;
};

struct ResidentLife
{
    int birthYear = 0, generation = 0;
};

struct CharacterHistory
{
    int id = 0, birthYear = 0, arrivalYear = 0, finalYear = 0;
    StayOutcome outcome = StayOutcome::Returned;
    int adaptation = 0, contacts = 0, harvests = 0, deathYear = -1;
    std::array<int, ResidentCount> choices{};
    std::array<SocialBond, ResidentCount> bonds{};
};

struct Memorial
{
    int resident = 0, generation = 0, birthYear = 0, deathYear = 0, bondAtDeath = 0;
};

// Transient notifications for the live monitor; never saved or exposed as collectibles.
struct LifeEvent
{
    int character = 0, resident = -1;
    std::string kind, text;
};

// Standalone domain model: no rendering, wall clock, sockets, or global game variables.
// All time is explicitly supplied by the active game session. There is no offline catch-up.
class LifeSimulation
{
  public:
    LifeSimulation();
    int year = 2026, calendarDay = 0, day = 1, activeId = 1, birthYear = 1966;
    int arrivalYear = 2026, adaptation = 50, stableDays = 0;
    double daySeconds = 0, stableSeconds = 0;
    StayOutcome outcome = StayOutcome::Visiting;
    bool callPending = false;
    int plantedDay = -1, wateredDay = -1, waterings = 0, harvests = 0;
    int lastRestDay = -1, dailyContacts = 0, totalContacts = 0, communityProjects = 0;
    std::array<SocialBond, ResidentCount> bonds{};
    std::array<ResidentLife, ResidentCount> residents{};
    std::array<int, ResidentCount> choices{}, inheritedChoices{}, worldChoices{};
    std::array<std::uint32_t, ResidentCount> contributions{};
    std::vector<CharacterHistory> characters;
    std::vector<Memorial> memorials;
    std::vector<LifeEvent> TakeEvents();

    bool Advance(double activeSeconds);
    bool Socialize(int resident, SocialAction action, std::string &message);
    std::string ShareSupper(bool squash);
    void AttendVisit(int host, const std::string &moment);
    bool TendFarm(std::string &message);
    bool Rest(std::string &message);
    bool CompleteStep(int quest, int step, int participant);
    bool CompleteRequest(int quest);
    bool RecordChoice(int quest, int choice);
    bool NextCharacter(std::string &message);
    int Age() const;
    int ResidentAge(int resident) const;
    int BondScore(int resident) const;
    int CommunityScore() const;
    std::string ResidentName(int resident) const;
    std::string PersonId(int resident) const;
    std::string LegacyLine(int resident) const;
    std::string ToJson() const;
    void Write(std::ostream &stream) const;
    bool Read(std::istream &stream); // Transactional: rejected data never mutates this object.

  private:
    std::vector<LifeEvent> pendingEvents_;
    void EmitEvent(const std::string &kind,
                  int resident,
                  const std::string &text,
                  int character = 0);
    void AgeWorld(bool includeActive = true);
    void FinishDay();
    void ChangeBond(int resident, int affinity, int trust, int familiarity);
};
} // namespace game
