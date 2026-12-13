#include "stdafx.h"
#include "LifeSimulation.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace game
{
namespace
{
int ClampStat(int value)
{
    return (std::max)(0, (std::min)(100, value));
}

std::string TrustChange(int before, int after)
{
    return " · 신뢰 " + std::to_string(before) + " → " + std::to_string(after);
}

bool IsStat(int value)
{
    return value >= 0 && value <= 100;
}

std::string JsonString(const std::string &value)
{
    std::ostringstream out;
    out << '"';
    for (unsigned char ch : value)
    {
        if (ch == '"' || ch == '\\')
        {
            out << '\\' << ch;
        }
        else if (ch < 32)
        {
            out << "\\u00" << std::hex << std::setw(2) << std::setfill('0') << int(ch) << std::dec;
        }
        else
        {
            out << ch;
        }
    }
    out << '"';
    return out.str();
}
} // namespace

const std::array<ResidentDefinition, ResidentCount> &ResidentDefinitions()
{
    static const std::array<ResidentDefinition, ResidentCount> definitions{
        {{"강도윤",
          "강하진",
          "이장·밭농사",
          "솔직한 작업 이야기",
          59,
          85,
          SocialAction::Listening,
          "혼자 감당할 한 고랑을 맡는다",
          "이웃과 작업을 나누어 맡는다"},
         {"윤서진",
          "윤다은",
          "종묘점·생육 기록",
          "관찰과 질문",
          34,
          88,
          SocialAction::Listening,
          "짧은 문장으로 재배 메모를 남긴다",
          "그림으로 재배 메모를 남긴다"},
         {"한유리",
          "한소담",
          "상회·소량 출하",
          "작은 수확 나눔",
          46,
          87,
          SocialAction::Sharing,
          "무인 진열대로 느슨하게 나눈다",
          "직접 만나 수확 이야기를 나눈다"},
         {"백하린",
          "백은결",
          "식당·공동부엌",
          "부담 없는 안부",
          31,
          86,
          SocialAction::Greeting,
          "정해진 날 함께 식사한다",
          "언제든 들르는 열린 식탁을 둔다"},
         {"오태오",
          "오다솔",
          "장비 관리",
          "도움 주고받기",
          38,
          84,
          SocialAction::Sharing,
          "점검 메모를 먼저 읽는다",
          "도구를 먼저 반납한다"},
         {"정세연",
          "정하람",
          "과수원",
          "관찰과 질문",
          36,
          90,
          SocialAction::Listening,
          "동의받은 이름과 관찰을 함께 남긴다",
          "이름보다 돌본 방법을 남긴다"},
         {"문정임",
          "문가람",
          "공동텃밭·꽃밭",
          "함께 쉬며 안부",
          68,
          82,
          SocialAction::Greeting,
          "마당에서 함께 쓰는 조명을 둔다",
          "이웃이 빌려 가는 조명을 만든다"}}};
    return definitions;
}

const char *OutcomeName(StayOutcome value)
{
    switch (value)
    {
    case StayOutcome::Visiting:
        return "체류 중";
    case StayOutcome::Settled:
        return "정착";
    case StayOutcome::Returned:
        return "귀환";
    case StayOutcome::Deceased:
        return "별세";
    }
    return "미상";
}

LifeSimulation::LifeSimulation()
{
    for (int i = 0; i < ResidentCount; ++i)
    {
        residents[i].birthYear = year - ResidentDefinitions()[i].initialAge;
    }
    EmitEvent("arrival",
             -1,
             "첫 체류자가 한 달 살기를 시작했습니다. 이전 생활도, 새로운 관계도 삶의 일부입니다.");
}

int LifeSimulation::Age() const
{
    return year - birthYear;
}

int LifeSimulation::ResidentAge(int i) const
{
    return year - residents.at(i).birthYear;
}

int LifeSimulation::BondScore(int i) const
{
    const auto &bond = bonds.at(i);
    return (bond.affinity * 4 + bond.trust * 4 + bond.familiarity * 2) / 10;
}

int LifeSimulation::CommunityScore() const
{
    int total = 0;
    for (int i = 0; i < ResidentCount; ++i)
    {
        total += BondScore(i);
    }
    return total / ResidentCount;
}

std::string LifeSimulation::ResidentName(int i) const
{
    const auto &definition = ResidentDefinitions().at(i);
    return residents.at(i).generation == 0 ? definition.name
                                           : std::string(definition.successor) + " · " +
                                                 std::to_string(residents[i].generation + 1) + "대";
}

std::string LifeSimulation::PersonId(int i) const
{
    return "resident-" + std::to_string(i) + "-person-" +
           std::to_string(residents.at(i).generation);
}

std::string LifeSimulation::LegacyLine(int i) const
{
    const auto &definition = ResidentDefinitions().at(i);
    std::string line;
    if (residents.at(i).generation > 0)
    {
        line =
            std::string(definition.name) + " 님은 세상을 떠났습니다. 남긴 일은 후임이 이어갑니다. ";
    }
    if (inheritedChoices.at(i))
    {
        line += "이전 이웃은 '" +
                std::string(inheritedChoices[i] == 1 ? definition.choiceA : definition.choiceB) +
                "'를 선택했어요. 그 기록은 지금도 남아 있어요.";
        return line;
    }
    if (!characters.empty())
    {
        line += characters.back().outcome == StayOutcome::Settled
                    ? "먼저 왔던 이웃은 여기에 뿌리를 내렸어요. 당신도 당신의 속도로 지내요."
                    : "돌아간 이웃도 함께한 시간을 남겼어요. 귀환은 관계를 지우는 일이 아니에요.";
        return line;
    }
    return "잘한 일이 없어도 안부를 나눌 수 있어요. 오늘은 어떤 하루였나요?";
}

void LifeSimulation::EmitEvent(const std::string &kind,
                              int resident,
                              const std::string &text,
                              int character)
{
    pendingEvents_.push_back(
        {character > 0 ? character : activeId, resident, kind, text});
    if (pendingEvents_.size() > 128) pendingEvents_.erase(pendingEvents_.begin());
}

std::vector<LifeEvent> LifeSimulation::TakeEvents()
{
    std::vector<LifeEvent> result;
    result.swap(pendingEvents_);
    return result;
}

void LifeSimulation::ChangeBond(int i, int affinity, int trust, int familiarity)
{
    auto &bond = bonds.at(i);
    bond.affinity = ClampStat(bond.affinity + affinity);
    bond.trust = ClampStat(bond.trust + trust);
    bond.familiarity = ClampStat(bond.familiarity + familiarity);
}

bool LifeSimulation::Socialize(int i, SocialAction action, std::string &message)
{
    if (i < 0 || i >= ResidentCount || outcome == StayOutcome::Returned ||
        outcome == StayOutcome::Deceased)
    {
        message = "이번 체류는 마무리되었습니다. 기록을 확인한 뒤 다음 체류자를 맞아 주세요.";
        return false;
    }
    const int actionIndex = static_cast<int>(action);
    if (actionIndex < 0 || actionIndex > 2)
    {
        return false;
    }
    const int mask = 1 << actionIndex;
    auto &bond = bonds[i];
    if (bond.dailyMask & mask)
    {
        message =
            "오늘 나눈 이야기는 이미 관계 기록에 남았어요. 같은 말로 점수가 다시 오르지 않습니다.";
        return false;
    }
    if (action == SocialAction::Sharing && harvests == 0)
    {
        message =
            "직접 수확한 작물이 생기면 함께 나눌 수 있어요. 먼저 마을마당 텃밭을 돌봐 주세요.";
        return false;
    }
    const bool firstToday = bond.dailyMask == 0;
    const auto beforeBond = bond;
    bond.dailyMask |= mask;
    const bool favorite = ResidentDefinitions()[i].favorite == action;
    ChangeBond(
        i, action == SocialAction::Greeting ? 2 : 3, action == SocialAction::Listening ? 3 : 1, 4);
    if (favorite)
    {
        ChangeBond(i, 2, 1, 1);
    }
    if (firstToday && dailyContacts++ < 2)
    {
        adaptation = ClampStat(adaptation + 1);
    }
    ++totalContacts;
    message = action == SocialAction::Greeting
                  ? "짧은 안부를 나눴습니다. 서로를 조금 더 알아갑니다."
              : action == SocialAction::Listening
                  ? "주민의 생활 이야기를 들었습니다. 신뢰와 친숙함이 쌓입니다."
                  : "직접 기른 작물 이야기를 나눴습니다. 작은 수확이 이웃의 식탁으로 이어집니다.";
    if (favorite)
    {
        message += " 이 주민이 편안해하는 교류였습니다.";
    }
    message += " (호감 +" + std::to_string(bond.affinity - beforeBond.affinity) + ", 신뢰 +" +
               std::to_string(bond.trust - beforeBond.trust) + ", 친숙함 +" +
               std::to_string(bond.familiarity - beforeBond.familiarity) + ")";
    EmitEvent("relationship", i, ResidentName(i) + ": " + message);
    return true;
}

std::string LifeSimulation::ShareSupper(bool squash)
{
    const int cook = 3;
    const std::string message = ResidentName(cook) + (squash
        ? " 님이 단호박죽을 한 국자 더 뜹니다. “내일 올 사람 몫도 남겨 둘까요?”"
        : " 님이 뭇국에 밥을 맙니다. “다음에는 제가 무를 썰게요.”");
    const int before = bonds[cook].trust;
    ChangeBond(cook, 1, 2, 1);
    adaptation = ClampStat(adaptation + 3);
    EmitEvent("supper", cook, ResidentName(cook) + " 님이 함께 끓인 " +
        (squash ? "단호박죽을" : "뭇국을") + " 기억합니다" + TrustChange(before, bonds[cook].trust));
    return message;
}

void LifeSimulation::AttendVisit(int host, const std::string &moment)
{
    ++totalContacts;
    const int before = bonds[host].trust;
    ChangeBond(host,2,2,1);
    adaptation=ClampStat(adaptation+2);
    EmitEvent("relationship",host,ResidentName(host)+": "+moment+TrustChange(before,bonds[host].trust));
}

bool LifeSimulation::TendFarm(std::string &message)
{
    if (outcome == StayOutcome::Returned || outcome == StayOutcome::Deceased)
    {
        message = "체류가 마무리되어 텃밭은 다음 이웃을 기다립니다.";
        return false;
    }
    if (plantedDay < 0)
    {
        plantedDay = day;
        wateredDay = day;
        waterings = 1;
        adaptation = ClampStat(adaptation + 1);
        message =
            "텃밭에 씨앗을 심고 물을 주었습니다. 이틀 이상 돌보고 사흘이 지나면 수확할 수 있어요.";
    }
    else if (day - plantedDay >= 3 && waterings >= 2)
    {
        ++harvests;
        plantedDay = wateredDay = -1;
        waterings = 0;
        adaptation = ClampStat(adaptation + 6);
        message = "첫 손으로 기른 작물을 수확했습니다. 적응도 +6. 이제 주민과 수확 이야기를 나눌 "
                  "수 있어요.";
    }
    else if (wateredDay != day)
    {
        wateredDay = day;
        ++waterings;
        adaptation = ClampStat(adaptation + 1);
        message = "오늘의 물 주기를 마쳤습니다. 매일 한 번의 돌봄을 기록합니다.";
    }
    else
    {
        message = "오늘의 텃밭 돌봄은 마쳤어요. 다른 일을 하거나 쉬어도 괜찮습니다.";
        return false;
    }
    EmitEvent("farming", -1, message);
    return true;
}

bool LifeSimulation::Rest(std::string &message)
{
    if (outcome == StayOutcome::Returned || outcome == StayOutcome::Deceased || lastRestDay == day)
    {
        message = "오늘의 휴식은 이미 기록했습니다. 반복해도 적응도가 중복 상승하지 않습니다.";
        return false;
    }
    lastRestDay = day;
    adaptation = ClampStat(adaptation + 1);
    message =
        "오늘 감당한 일만큼 쉬었습니다. 적응도 +1. 시간이 자동으로 다음 날로 넘어가지는 않습니다.";
    EmitEvent("rest", -1, message);
    return true;
}

bool LifeSimulation::CompleteStep(int quest, int step, int participant)
{
    if (quest < 0 || quest >= ResidentCount || step < 0 || step >= 16 ||
        (contributions[quest] & (1u << step)))
    {
        return false;
    }
    contributions[quest] |= 1u << step;
    const int before = bonds[quest].trust;
    ChangeBond(quest, 2, 4, 2);
    if (participant >= 0 && participant < ResidentCount && participant != quest)
    {
        ChangeBond(participant, 1, 2, 2);
    }
    adaptation = ClampStat(adaptation + 1);
    EmitEvent("cooperation",
             quest,
             ResidentName(quest) + " 님과 작은 약속을 하나 지켰습니다." + TrustChange(before,bonds[quest].trust));
    return true;
}

bool LifeSimulation::CompleteRequest(int quest)
{
    if (quest < 0 || quest >= ResidentCount || (contributions[quest] & (1u << 16)))
    {
        return false;
    }
    contributions[quest] |= 1u << 16;
    communityProjects |= 1 << quest;
    const int before = bonds[quest].trust;
    ChangeBond(quest, 8, 8, 4);
    adaptation = ClampStat(adaptation + 3);
    EmitEvent("community_project",
             quest,
             ResidentName(quest) +
                 " 님과 마친 일이 마을에 남았습니다. 다음 체류자도 이 변화를 만납니다." + TrustChange(before,bonds[quest].trust));
    return true;
}

bool LifeSimulation::RecordChoice(int quest, int value)
{
    if (quest < 0 || quest >= ResidentCount || value < 1 || value > 2 || choices[quest])
    {
        return false;
    }
    choices[quest] = worldChoices[quest] = value;
    EmitEvent("legacy_choice",
             quest,
             "체류자 " + std::to_string(activeId) + "의 선택 " + std::to_string(value) +
                 "을 마을 기록에 남겼습니다.");
    return true;
}

void LifeSimulation::AgeWorld(bool includeActive)
{
    for (int i = 0; i < ResidentCount; ++i)
    {
        const auto &definition = ResidentDefinitions()[i];
        while (ResidentAge(i) >= definition.lifespan)
        {
            const int deathYear = residents[i].birthYear + definition.lifespan;
            memorials.push_back(
                {i, residents[i].generation, residents[i].birthYear, deathYear, BondScore(i)});
            EmitEvent("natural_death",
                     i,
                     ResidentName(i) + " 님이 " + std::to_string(deathYear) +
                         "년 노환으로 세상을 떠났습니다. 함께한 기록은 지우지 않습니다.");
            ++residents[i].generation;
            residents[i].birthYear = deathYear - 32;
            bonds[i] = SocialBond{};
            bonds[i].generation = residents[i].generation;
            EmitEvent("succession",
                     i,
                     ResidentName(i) +
                         " 님이 이전 주민의 일을 이어받았습니다. 개인적인 친밀도는 새로 쌓습니다.");
        }
    }
    for (auto &character : characters)
    {
        if (character.deathYear < 0 && year - character.birthYear >= 85)
        {
            character.deathYear = character.birthYear + 85;
            EmitEvent("character_death",
                     -1,
                     "이전 체류자 " + std::to_string(character.id) +
                         "가 노환으로 세상을 떠났습니다. 정착·귀환과 선택 기록은 보존합니다.",
                     character.id);
        }
    }
    if (includeActive && Age() >= 85 && outcome != StayOutcome::Deceased)
    {
        outcome = StayOutcome::Deceased;
        callPending = true;
        EmitEvent("character_death",
                 -1,
                 "현재 인물의 생애가 마무리되었습니다. 다음 이웃에게 이야기를 이어 주세요.");
    }
}

void LifeSimulation::FinishDay()
{
    ++calendarDay;
    if (calendarDay >= 365)
    {
        calendarDay = 0;
        ++year;
        AgeWorld();
    }
    if (outcome == StayOutcome::Visiting && day >= 30)
    {
        outcome =
            adaptation >= 60 && stableDays >= 7 ? StayOutcome::Settled : StayOutcome::Returned;
        callPending = true;
        EmitEvent("stay_result",
                 -1,
                 outcome == StayOutcome::Settled
                     ? "한 달을 마쳤습니다. 적응도 60 이상을 7일 이상 유지해 정착했습니다."
                     : "한 달을 마쳤습니다. 이번에는 이전 생활권으로 돌아갑니다. 함께한 관계는 "
                       "마을에 남습니다.");
        return;
    }
    ++day;
    dailyContacts = 0;
    for (auto &bond : bonds)
    {
        bond.dailyMask = 0;
    }
    EmitEvent("day",
             -1,
             "한 달 살기 " + std::to_string(day) +
                 "일차입니다. 안부와 돌봄의 기록을 새로 시작합니다.");
}

bool LifeSimulation::Advance(double seconds)
{
    if (!std::isfinite(seconds) || seconds <= 0 || seconds > 86400 || callPending ||
        outcome == StayOutcome::Returned || outcome == StayOutcome::Deceased)
    {
        return false;
    }
    bool changed = false;
    while (seconds > 0)
    {
        const double portion = (std::min)(seconds, SecondsPerLifeDay - daySeconds);
        stableSeconds = adaptation >= 60 ? stableSeconds + portion : 0;
        stableDays = static_cast<int>(std::floor(stableSeconds / SecondsPerLifeDay + 1e-9));
        daySeconds += portion;
        seconds -= portion;
        if (daySeconds + 1e-9 < SecondsPerLifeDay)
        {
            break;
        }
        daySeconds = 0;
        FinishDay();
        changed = true;
        if (callPending)
        {
            daySeconds = 0;
            break;
        }
    }
    return changed;
}

bool LifeSimulation::NextCharacter(std::string &message)
{
    if (outcome == StayOutcome::Visiting)
    {
        message = "현재 체류자의 한 달과 결과 통화를 먼저 마쳐 주세요.";
        return false;
    }
    if (characters.size() >= 64 || year > 2600)
    {
        message =
            "이 마을의 보관 가능한 체류 기록 한도에 도달했습니다. 현재 기록은 그대로 유지됩니다.";
        return false;
    }
    CharacterHistory record;
    record.id = activeId;
    record.birthYear = birthYear;
    record.arrivalYear = arrivalYear;
    record.finalYear = year;
    record.outcome = outcome == StayOutcome::Deceased ? StayOutcome::Settled : outcome;
    record.adaptation = adaptation;
    record.contacts = totalContacts;
    record.harvests = harvests;
    record.choices = choices;
    record.bonds = bonds;
    if (outcome == StayOutcome::Deceased)
    {
        record.deathYear = birthYear + 85;
    }
    characters.push_back(record);
    year += 10;
    // Age previous people before initializing the newcomer's personal state.
    AgeWorld(false);
    ++activeId;
    birthYear = year - 60;
    arrivalYear = year;
    outcome = StayOutcome::Visiting;
    callPending = false;
    day = 1;
    daySeconds = 0;
    stableDays = 0;
    stableSeconds = 0;
    plantedDay = wateredDay = lastRestDay = -1;
    waterings = harvests = dailyContacts = totalContacts = 0;
    adaptation = 50;
    inheritedChoices = worldChoices;
    choices.fill(0);
    contributions.fill(0);
    for (int i = 0; i < ResidentCount; ++i)
    {
        bonds[i] = SocialBond{};
        bonds[i].generation = residents[i].generation;
        // Reputation is a modest introduction, never inherited personal intimacy.
        if (communityProjects & (1 << i))
        {
            bonds[i].affinity = 4;
            bonds[i].trust = 2;
        }
    }
    message = "10년 뒤, 새로운 체류자가 도착했습니다. 이전 인물의 삶과 마을의 변화는 이어집니다.";
    EmitEvent("arrival", -1, message);
    return true;
}

void LifeSimulation::Write(std::ostream &out) const
{
    out << "LIFE3\n"
        << year << ' ' << calendarDay << ' ' << day << ' ' << activeId << ' ' << birthYear << ' '
        << arrivalYear << ' ' << adaptation << ' ' << stableDays << ' ' << std::setprecision(17)
        << daySeconds << ' ' << stableSeconds << ' ' << int(outcome) << ' ' << callPending << '\n'
        << plantedDay << ' ' << wateredDay << ' ' << waterings << ' ' << harvests << ' '
        << lastRestDay << ' ' << dailyContacts << ' ' << totalContacts << ' ' << communityProjects
        << '\n';
    for (int i = 0; i < ResidentCount; ++i)
    {
        const auto &bond = bonds[i];
        out << residents[i].birthYear << ' ' << residents[i].generation << ' ' << bond.affinity
            << ' ' << bond.trust << ' ' << bond.familiarity << ' ' << bond.dailyMask << ' '
            << bond.generation << ' ' << choices[i] << ' ' << inheritedChoices[i] << ' '
            << worldChoices[i] << ' ' << contributions[i] << '\n';
    }
    out << characters.size() << '\n';
    for (const auto &record : characters)
    {
        out << record.id << ' ' << record.birthYear << ' ' << record.arrivalYear << ' '
            << record.finalYear << ' ' << int(record.outcome) << ' ' << record.adaptation << ' '
            << record.contacts << ' ' << record.harvests << ' ' << record.deathYear;
        for (int choice : record.choices)
        {
            out << ' ' << choice;
        }
        for (const auto &bond : record.bonds)
        {
            out << ' ' << bond.affinity << ' ' << bond.trust << ' ' << bond.familiarity << ' '
                << bond.generation;
        }
        out << '\n';
    }
    out << memorials.size() << '\n';
    for (const auto &record : memorials)
    {
        out << record.resident << ' ' << record.generation << ' ' << record.birthYear << ' '
            << record.deathYear << ' ' << record.bondAtDeath << '\n';
    }
}

bool LifeSimulation::Read(std::istream &in)
{
    LifeSimulation next;
    std::string tag;
    int result, call;
    if (!(in >> tag) || (tag != "LIFE2" && tag != "LIFE3") ||
        !(in >> next.year >> next.calendarDay >> next.day >> next.activeId >> next.birthYear >>
          next.arrivalYear >> next.adaptation >> next.stableDays >> next.daySeconds >>
          next.stableSeconds >> result >> call))
    {
        return false;
    }
    if (next.year < 2026 || next.year > 2700 || next.calendarDay < 0 || next.calendarDay >= 365 ||
        next.day < 1 || next.day > 200000 || next.activeId < 1 || next.activeId > 65 ||
        next.birthYear > next.year || next.Age() < 60 || next.Age() > 200 ||
        next.arrivalYear > next.year || next.arrivalYear < 2026 || !IsStat(next.adaptation) ||
        next.stableDays < 0 || next.stableDays > next.day || !std::isfinite(next.daySeconds) ||
        next.daySeconds < 0 || next.daySeconds >= SecondsPerLifeDay ||
        !std::isfinite(next.stableSeconds) || next.stableSeconds < 0 ||
        next.stableSeconds > next.day * SecondsPerLifeDay ||
        next.stableDays !=
            static_cast<int>(std::floor(next.stableSeconds / SecondsPerLifeDay + 1e-9)) ||
        result < 0 || result > 3 || call < 0 || call > 1)
    {
        return false;
    }
    next.outcome = StayOutcome(result);
    next.callPending = call != 0;
    if (!(in >> next.plantedDay >> next.wateredDay >> next.waterings >> next.harvests >>
          next.lastRestDay >> next.dailyContacts >> next.totalContacts >> next.communityProjects))
    {
        return false;
    }
    std::uint64_t legacySequence = 0;
    if (tag == "LIFE2" && !(in >> legacySequence)) return false;
    if (next.plantedDay < -1 || next.plantedDay > next.day || next.wateredDay < -1 ||
        next.wateredDay > next.day || next.waterings < 0 || next.waterings > next.day ||
        next.harvests < 0 || next.harvests > next.day || next.lastRestDay < -1 ||
        next.lastRestDay > next.day || next.dailyContacts < 0 ||
        next.dailyContacts > ResidentCount || next.totalContacts < 0 ||
        next.communityProjects < 0 || next.communityProjects > 127)
    {
        return false;
    }
    for (int i = 0; i < ResidentCount; ++i)
    {
        auto &bond = next.bonds[i];
        auto &resident = next.residents[i];
        if (!(in >> resident.birthYear >> resident.generation >> bond.affinity >> bond.trust >>
              bond.familiarity >> bond.dailyMask >> bond.generation >> next.choices[i] >>
              next.inheritedChoices[i] >> next.worldChoices[i] >> next.contributions[i]))
        {
            return false;
        }
        if (next.ResidentAge(i) < 0 || next.ResidentAge(i) >= ResidentDefinitions()[i].lifespan ||
            resident.generation < 0 || resident.generation > 100 ||
            bond.generation != resident.generation || !IsStat(bond.affinity) ||
            !IsStat(bond.trust) || !IsStat(bond.familiarity) || bond.dailyMask < 0 ||
            bond.dailyMask > 7 || next.choices[i] < 0 || next.choices[i] > 2 ||
            next.inheritedChoices[i] < 0 || next.inheritedChoices[i] > 2 ||
            next.worldChoices[i] < 0 || next.worldChoices[i] > 2 || next.contributions[i] > 131071)
        {
            return false;
        }
    }
    std::size_t count;
    if (!(in >> count) || count > 64 || count + 1 != std::size_t(next.activeId))
    {
        return false;
    }
    next.characters.clear();
    for (std::size_t i = 0; i < count; ++i)
    {
        CharacterHistory record;
        int status;
        if (!(in >> record.id >> record.birthYear >> record.arrivalYear >> record.finalYear >>
              status >> record.adaptation >> record.contacts >> record.harvests >>
              record.deathYear))
        {
            return false;
        }
        if (record.id != int(i + 1) || status < 1 || status > 3 || !IsStat(record.adaptation) ||
            record.birthYear > record.arrivalYear || record.arrivalYear < 2026 ||
            record.finalYear < record.arrivalYear || record.finalYear > next.year ||
            record.contacts < 0 || record.harvests < 0 ||
            (record.deathYear != -1 &&
             (record.deathYear != record.birthYear + 85 || record.deathYear > next.year)))
        {
            return false;
        }
        record.outcome = StayOutcome(status);
        for (int &value : record.choices)
        {
            if (!(in >> value) || value < 0 || value > 2)
            {
                return false;
            }
        }
        for (auto &bond : record.bonds)
        {
            if (!(in >> bond.affinity >> bond.trust >> bond.familiarity >> bond.generation) ||
                !IsStat(bond.affinity) || !IsStat(bond.trust) || !IsStat(bond.familiarity) ||
                bond.generation < 0 || bond.generation > 100)
            {
                return false;
            }
        }
        next.characters.push_back(record);
    }
    if (!(in >> count) || count > 512)
    {
        return false;
    }
    next.memorials.clear();
    for (std::size_t i = 0; i < count; ++i)
    {
        Memorial record;
        if (!(in >> record.resident >> record.generation >> record.birthYear >> record.deathYear >>
              record.bondAtDeath) ||
            record.resident < 0 || record.resident >= ResidentCount || record.generation < 0 ||
            record.generation >= next.residents[record.resident].generation ||
            record.deathYear !=
                record.birthYear + ResidentDefinitions()[record.resident].lifespan ||
            record.deathYear > next.year || !IsStat(record.bondAtDeath))
        {
            return false;
        }
        next.memorials.push_back(record);
    }
    // Consume and discard the obsolete trailing archive in version 2 saves.
    // It is neither installed into live state nor written by version 3.
    if (tag == "LIFE2")
    {
        if (!(in >> count) || count > 128) return false;
        std::uint64_t previous = 0;
        for (std::size_t i = 0; i < count; ++i)
        {
            std::uint64_t id;
            int year, day, character, resident;
            std::string kind, text;
            if (!(in >> id >> year >> day >> character >> resident >> std::quoted(kind) >> std::quoted(text)) ||
                id <= previous || id > legacySequence || year < 2026 || year > next.year ||
                day < 1 || character < 1 || character > next.activeId || resident < -1 ||
                resident >= ResidentCount || kind.size() > 64 || text.size() > 4096) return false;
            previous = id;
        }
    }
    next.pendingEvents_.clear();
    *this = std::move(next);
    return true;
}

std::string LifeSimulation::ToJson() const
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "{\"schemaVersion\":2,\"timePolicy\":\"online-active-only\",\"secondsPerDay\":120,"
           "\"year\":"
        << year << ",\"calendarDay\":" << calendarDay << ",\"day\":" << day
        << ",\"daySeconds\":" << daySeconds << ",\"activeCharacterId\":" << activeId
        << ",\"age\":" << Age() << ",\"outcome\":" << JsonString(OutcomeName(outcome))
        << ",\"adaptation\":" << adaptation << ",\"stableDays\":" << stableDays
        << ",\"requiredStableDays\":7,\"settlementThreshold\":60,\"monthLength\":30,"
           "\"callPending\":"
        << (callPending ? "true" : "false") << ",\"communityScore\":" << CommunityScore()
        << ",\"communityProjects\":" << communityProjects
        << ",\"farming\":{\"plantedDay\":" << plantedDay << ",\"wateredDay\":" << wateredDay
        << ",\"waterings\":" << waterings << ",\"harvests\":" << harvests
        << "},\"relationships\":[";
    for (int i = 0; i < ResidentCount; ++i)
    {
        if (i)
        {
            out << ',';
        }
        out << "{\"residentId\":" << i << ",\"personId\":" << JsonString(PersonId(i))
            << ",\"name\":" << JsonString(ResidentName(i))
            << ",\"role\":" << JsonString(ResidentDefinitions()[i].role)
            << ",\"age\":" << ResidentAge(i) << ",\"generation\":" << residents[i].generation
            << ",\"alive\":true,\"affinity\":" << bonds[i].affinity
            << ",\"trust\":" << bonds[i].trust << ",\"familiarity\":" << bonds[i].familiarity
            << ",\"score\":" << BondScore(i) << ",\"todayMask\":" << bonds[i].dailyMask
            << ",\"preference\":" << JsonString(ResidentDefinitions()[i].preference)
            << ",\"inheritedChoice\":" << inheritedChoices[i] << ",\"currentChoice\":" << choices[i]
            << ",\"legacy\":" << JsonString(LegacyLine(i)) << '}';
    }
    out << "],\"characters\":[";
    for (std::size_t i = 0; i < characters.size(); ++i)
    {
        if (i)
        {
            out << ',';
        }
        const auto &record = characters[i];
        out << "{\"id\":" << record.id
            << ",\"age\":" << ((record.deathYear < 0 ? year : record.deathYear) - record.birthYear)
            << ",\"arrivalYear\":" << record.arrivalYear << ",\"finalYear\":" << record.finalYear
            << ",\"outcome\":" << JsonString(OutcomeName(record.outcome))
            << ",\"adaptation\":" << record.adaptation << ",\"contacts\":" << record.contacts
            << ",\"harvests\":" << record.harvests
            << ",\"alive\":" << (record.deathYear < 0 ? "true" : "false")
            << ",\"deathYear\":" << record.deathYear << ",\"choices\":[";
        for (int q = 0; q < ResidentCount; ++q)
        {
            if (q)
            {
                out << ',';
            }
            out << record.choices[q];
        }
        out << "],\"relationships\":[";
        for (int q = 0; q < ResidentCount; ++q)
        {
            if (q)
            {
                out << ',';
            }
            const auto &bond = record.bonds[q];
            out << "{\"residentId\":" << q << ",\"generation\":" << bond.generation
                << ",\"affinity\":" << bond.affinity << ",\"trust\":" << bond.trust
                << ",\"familiarity\":" << bond.familiarity << '}';
        }
        out << "]}";
    }
    out << "],\"memorials\":[";
    for (std::size_t i = 0; i < memorials.size(); ++i)
    {
        if (i)
        {
            out << ',';
        }
        const auto &record = memorials[i];
        out << "{\"residentId\":" << record.resident << ",\"generation\":" << record.generation
            << ",\"name\":"
            << JsonString(record.generation == 0 ? ResidentDefinitions()[record.resident].name
                                                 : ResidentDefinitions()[record.resident].successor)
            << ",\"birthYear\":" << record.birthYear << ",\"deathYear\":" << record.deathYear
            << ",\"cause\":\"노환\",\"alive\":false,\"bondAtDeath\":" << record.bondAtDeath << '}';
    }
    out << "]}";
    return out.str();
}
} // namespace game
