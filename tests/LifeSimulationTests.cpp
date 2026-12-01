#include "LifeSimulation.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <limits>

namespace
{
int checks = 0;

void Check(bool condition, const char *message)
{
    ++checks;
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void PlayMonth(game::LifeSimulation &world, bool participate)
{
    std::string message;
    for (int day = 1; day <= 30; ++day)
    {
        if (participate)
        {
            world.Socialize(0, game::SocialAction::Greeting, message);
            world.Socialize(1, game::SocialAction::Listening, message);
            world.TendFarm(message);
            world.Rest(message);
        }
        Check(world.Advance(120), "Day did not advance");
    }
    Check(world.callPending && world.day == 30, "Month did not stop at the result call");
}
} // namespace

int main()
{
    try
    {
        game::LifeSimulation world;
        std::string message;
        Check(!world.Advance(0) && !world.Advance(-1) &&
                  !world.Advance(std::numeric_limits<double>::infinity()),
              "Invalid/offline time advanced the world");
        Check(world.day == 1 && world.year == 2026, "Initial clock incorrect");
        Check(world.Socialize(0, game::SocialAction::Greeting, message),
              "Initial greeting rejected");
        const int initialBond = world.BondScore(0), initialAdaptation = world.adaptation;
        for (int i = 0; i < 100; ++i)
        {
            Check(!world.Socialize(0, game::SocialAction::Greeting, message),
                  "Repeated greeting paid twice");
        }
        Check(world.BondScore(0) == initialBond && world.adaptation == initialAdaptation,
              "Repeated greeting changed stats");
        Check(!world.Socialize(0, game::SocialAction::Sharing, message),
              "Shared crops before harvesting");
        Check(world.CompleteStep(0, 0, 1), "Step contribution rejected");
        Check(!world.CompleteStep(0, 0, 1), "Repeated step contribution paid twice");
        Check(world.CompleteRequest(0) && !world.CompleteRequest(0),
              "Project reward is not idempotent");
        Check(world.RecordChoice(0, 2) && !world.RecordChoice(0, 1),
              "Legacy choice can be overwritten by repeat input");
        PlayMonth(world, true);
        Check(world.outcome == game::StayOutcome::Settled && world.stableDays >= 7,
              "Maintained adaptation did not settle");
        const int finalDay = world.day;
        Check(!world.Advance(120) && world.day == finalDay,
              "Result call did not pause the calendar");
        Check(world.NextCharacter(message), "Settled character could not hand off");
        Check(world.year == 2036 && world.activeId == 2 && world.day == 1,
              "Newcomer reset incorrect");
        Check(world.characters.size() == 1 &&
                  world.characters[0].outcome == game::StayOutcome::Settled,
              "Former settlement not archived");
        Check(world.characters[0].bonds[0].familiarity > 0 && world.bonds[0].familiarity == 0,
              "Archived personal relationships were erased or inherited by the newcomer");
        Check(world.inheritedChoices[0] == 2 && world.worldChoices[0] == 2 && world.choices[0] == 0,
              "Prior choice was erased or became new player's choice");
        Check(world.bonds[0].affinity == 4 && world.bonds[0].familiarity == 0,
              "New character inherited personal intimacy");
        Check(world.CommunityScore() < 10, "Reputation bonus is too large");
        PlayMonth(world, false);
        Check(world.outcome == game::StayOutcome::Returned,
              "Quiet month without settlement conditions cannot return");
        Check(world.adaptation == 50, "Mere time passage penalized quiet life");
        Check(world.NextCharacter(message), "Returning character could not hand off");
        Check(world.year == 2046 && world.characters[1].outcome == game::StayOutcome::Returned,
              "Return record disappeared");
        Check(!world.memorials.empty() && world.residents[6].generation == 1,
              "Older resident did not age and pass away");
        Check(world.ResidentName(6).find("문가람") != std::string::npos &&
                  world.bonds[6].familiarity == 0,
              "Successor identity/bond did not reset");
        Check(world.memorials[0].deathYear == 2040 && world.memorials[0].resident == 6,
              "Natural death year is inaccurate");
        PlayMonth(world, false);
        Check(world.NextCharacter(message), "Third handoff failed");
        Check(world.characters[0].deathYear == 2051 &&
                  world.characters[0].outcome == game::StayOutcome::Settled,
              "Former character's death erased their settlement outcome");
        Check(world.residents[0].generation == 1, "Second older resident did not have a successor");
        std::stringstream stored;
        world.Write(stored);
        game::LifeSimulation restored;
        Check(restored.Read(stored), "Valid generation history failed to load");
        Check(restored.ToJson() == world.ToJson(),
              "World, relationships, memorials or history changed after reload");
        Check(stored.str().find("LIFE3\n")==0,"Save still writes the obsolete archive schema");
        Check(world.ToJson().find("memories")==std::string::npos &&
              world.ToJson().find("lastMemoryId")==std::string::npos,
              "Removed archive data leaked through monitoring JSON");
        game::LifeSimulation fresh;
        std::stringstream freshSave; fresh.Write(freshSave);
        std::string legacy=freshSave.str();
        legacy.replace(0,5,"LIFE2");
        const auto statsEnd=legacy.find('\n',legacy.find('\n',legacy.find('\n')+1)+1);
        legacy.insert(statsEnd," 1");
        legacy+="1\n1 2026 1 1 -1 \"retired\" \"obsolete_archive_payload\"\n";
        std::stringstream legacyInput(legacy);
        game::LifeSimulation upgraded;
        Check(upgraded.Read(legacyInput),"Version 2 archive could not be consumed during migration");
        std::stringstream upgradedSave; upgraded.Write(upgradedSave);
        Check(upgradedSave.str()==freshSave.str(),"Legacy archive was retained in the new save");
        Check(upgraded.TakeEvents().empty(),"Loading old archive replayed retired events");
        Check(!fresh.TakeEvents().empty() && fresh.TakeEvents().empty(),
              "Live events are not consumed exactly once");
        const auto before = restored.ToJson();
        std::stringstream truncated("LIFE2 2026 0 1");
        Check(!restored.Read(truncated) && restored.ToJson() == before,
              "Truncated save mutated live world");
        game::LifeSimulation invalid = world;
        invalid.bonds[0].trust = 101;
        std::stringstream corrupt;
        invalid.Write(corrupt);
        Check(!restored.Read(corrupt) && restored.ToJson() == before,
              "Out-of-range bond was accepted");
        game::LifeSimulation boundary;
        boundary.Advance(119);
        boundary.adaptation = 60;
        boundary.Advance(1);
        Check(boundary.stableDays == 0, "Crossing midnight counted an entire stable day");
        boundary.Advance(119);
        Check(boundary.stableDays == 1, "A full 120-second stable period was not counted");
        boundary.adaptation = 59;
        boundary.Advance(1);
        Check(boundary.stableDays == 0 && boundary.stableSeconds == 0,
              "Stable period did not reset below threshold");
        game::LifeSimulation longLife;
        longLife.adaptation = 80;
        PlayMonth(longLife, false);
        Check(longLife.outcome == game::StayOutcome::Settled,
              "Stable long-lived character did not settle");
        longLife.callPending = false;
        for (int years = 0; years < 20 && longLife.outcome != game::StayOutcome::Deceased; ++years)
        {
            longLife.Advance(86400);
        }
        Check(longLife.outcome == game::StayOutcome::Deceased && longLife.Age() == 85,
              "A current character who keeps living did not reach natural death");
        Check(longLife.NextCharacter(message) &&
                  longLife.characters[0].outcome == game::StayOutcome::Settled &&
                  longLife.characters[0].deathYear == 2051,
              "Current character death erased their former settlement");
        game::LifeSimulation farming;
        Check(farming.TendFarm(message), "Could not plant");
        Check(!farming.TendFarm(message), "Same-day farm spam paid twice");
        farming.Advance(120);
        farming.TendFarm(message);
        farming.Advance(240);
        Check(farming.TendFarm(message) && farming.harvests == 1, "Cared crop did not mature");
        Check(farming.Socialize(2, game::SocialAction::Sharing, message),
              "Harvest sharing did not unlock");
        std::cout << "PASS: " << checks
                  << " life simulation checks (daily caps, month results, generations, natural "
                     "death, inheritance, transactional persistence)\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
