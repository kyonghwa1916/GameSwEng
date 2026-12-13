// Each invitation has a place, an action the player can take, and a first-person
// recollection used only after that action has happened.
struct VisitScene {
    const char *letter, *action, *reply, *recollection;
};
const VisitScene visitScenes[]={
    {"다음에 마을마당에서 저를 보시면 같이 물길 좀 보시겠어요? 혼자 볼 땐 물이 어디로 새는지 영 모르겠어요.",
     "함께 물길 보기","거기 흙을 조금만 눌러 보세요. 됐습니다. 보이시죠? 이제 끝 고랑까지 물이 갑니다.",
     "같이 물길을 냈어. 끝 고랑까지 물이 닿는 걸 둘이 한참 봤지."},
    {"마을마당에서 만나면 모종 잎을 같이 그려요. 같은 잎인데 두 사람이 보면 뭐가 다르게 보일지 궁금해요.",
     "모종 잎 함께 그리기","같은 잎을 보고도 저는 잎맥을, 그쪽은 오그라든 끝을 그렸네요. 두 장을 나란히 붙여 둘게요.",
     "같은 모종 잎을 그렸는데 그림이 두 장 다 다르더라. 나란히 붙여 뒀어."},
    {"생활거리에서 저 보면 잠깐 들러요. 진열대에 쓸 손글씨 표찰, 같이 써 봐요. 글씨 못 써도 돼요.",
     "상회 표찰 함께 쓰기","‘한 알도 좋아요.’ 딱 그 말이에요. 제가 상자를 들 테니 잘 보이는 데 붙여 주세요.",
     "‘한 알도 좋아요’라고 써서 상회 상자에 붙였어. 내 글씨가 거기 있어."},
    {"생활거리에서 저 만나면 국물 간 좀 같이 봐 주세요. 매일 끓여도 마지막 한 숟갈은 둘이 맛보는 게 좋더라고요.",
     "국물 간 함께 보기","먼저 한 숟갈 드셔 보세요. 음, 이 정도면 됐죠? 오늘은 소금통 그대로 닫을게요.",
     "국물 간을 같이 봤어. 둘 다 맛보고는 소금을 더 안 넣어도 되겠다고 웃었지."},
    {"들녘길에서 만나면 도구 하나 같이 손봅시다. 손잡이를 잡아 줄 사람이 있으면 금방입니다.",
     "도구 손잡이 함께 고치기","그대로 잡아 주세요. 한 바퀴만 더… 됐습니다. 이제 흔들어 보셔도 단단할 겁니다.",
     "손잡이를 잡아 주고 나사를 같이 조였어. 고친 도구가 손에 꼭 맞더라."},
    {"과수언덕에서 만나면 그늘 끝을 같이 짚어 봐요. 나무 아래 어디까지 시원한지 지도에 표시하고 싶어요.",
     "나무 그늘 함께 기록하기","여기까지가 그늘이네요. 표시를 하나 남겨 둘까요? 다음에 오면 얼마나 옮겨 갔는지 알 수 있겠어요.",
     "나무 그늘 끝을 지도에 표시했어. 다음에 가면 어디까지 옮겨 갔을까 궁금해."},
    {"농가마당에서 나 보거든 잠깐 쉬었다 가. 꽃 보러 가는 데 빈손이면 어때. 옆자리 하나면 되지.",
     "꽃 곁에서 함께 쉬기","여기 앉아 봐. 한참 봐야 저 작은 봉오리도 보여. 오늘은 둘이 그거 봤으면 됐다.",
     "꽃 옆에 앉아 한참 쉬었어. 가만히 있으니까 작은 봉오리 하나가 보이더라."}
};

bool InvitationOffered() { return homeEconomy.month.invitation==game::Invitation::Offered; }

bool VisitAvailable(int resident)
{
    const auto &s=homeEconomy.month;
    return s.invitation==game::Invitation::Accepted && s.host==resident &&
           g_Life.outcome==game::StayOutcome::Visiting && g_Life.day>=s.meetingDay &&
           g_Life.residents[resident].generation==s.generation;
}

bool OfferMidmonthVisit()
{
    auto &s=homeEconomy.month;
    if(s.invitation!=game::Invitation::None || g_Life.day<12 || g_Life.day>20 ||
       g_Life.outcome!=game::StayOutcome::Visiting || tutorialStage<8) return false;
    int best=7;
    for(int i=0;i<game::ResidentCount;++i) {
        const int score=g_Life.BondScore(i);
        if(score>best) {s.host=i;best=score;}
    }
    if(s.host<0) return false;
    s.generation=g_Life.residents[s.host].generation;
    s.meetingDay=g_Life.day+1;
    s.invitation=game::Invitation::Offered;
    return true;
}

std::string RecallMonth()
{
    const auto &s=homeEconomy.month;
    std::string text;
    if(s.invitation==game::Invitation::Attended) {
        const auto &def=game::ResidentDefinitions()[s.host];
        text=std::string(s.generation==0?def.name:def.successor)+" 님하고 "+visitScenes[s.host].recollection;
    }
    const char *const decisions[][2]={
        {"공동밭은 내가 돌볼 한 고랑만 맡기로 했어.","공동밭의 일을 이웃들과 나눠 맡기로 했어."},
        {"재배 메모는 처음 읽는 사람을 위해 짧은 문장으로 쓰기로 했어.","재배 메모는 잎 모양을 그려서 남기기로 했어."},
        {"작은 수확도 놓고 갈 수 있게 상회에 무인 진열대를 두기로 했어.","수확은 얼굴 보고 직접 건네기로 했어."},
        {"부엌에선 약속한 날 같이 밥을 먹기로 했어.","부엌엔 늦게 와도 앉을 자리를 두기로 했어."},
        {"빌린 도구는 점검 메모부터 읽기로 했어.","빌린 도구는 다음 사람을 위해 먼저 돌려주기로 했어."},
        {"그늘 지도에는 동의를 받은 이름만 남기기로 했어.","그늘 지도에는 이름보다 나무 돌본 방법을 남기기로 했어."},
        {"우리가 고친 등은 마당에서 같이 쓰기로 했어.","우리가 고친 등은 이웃들이 빌려 갈 수 있게 했어."}
    };
    int q=s.lastChoice;
    if(q<0) for(int i=0;i<7;++i) if(g_Life.choices[i]) {q=i;break;}
    std::string second;
    if(q>=0 && g_Life.choices[q]) second=decisions[q][g_Life.choices[q]-1];
    else if(s.lastDish>=0) second=s.lastDish?"내가 기른 호박으로 이웃과 단호박죽도 나눴어.":"내가 기른 무로 이웃과 뭇국도 나눴어.";
    else if(text.empty() && g_Life.harvests>0) second="내 손으로 키운 작물을 거뒀어. 그날 밭은 오래 기억할 것 같아.";
    else if(text.empty() && g_Life.totalContacts>0) second="먼저 인사도 건네 봤어. 말을 붙이던 순간이 기억나.";
    if(!second.empty()) {if(!text.empty()) text+=" ";text+=second;}
    return text.empty()?"큰 약속 없이 지냈어. 내 속도로 한 달을 보내 본 건 오랜만이야.":text;
}

std::string MonthCallMemory()
{
    return homeEconomy.month.closing.empty()?RecallMonth():homeEconomy.month.closing;
}
