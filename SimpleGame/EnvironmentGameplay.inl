// Shared contextual interactions. Interiors occupy the original building footprint.
int seatedBench = -1, interiorMap = -1;
float seatBlend = 0, doorFade = 0;
struct InspectSpot { int map; game::Vector2 point; const char *hint,*text; };
const InspectSpot inspectSpots[]={
 {0,{0,260},"[E / Space] 마을 시계 확인","마을 시계는 주민들의 일과와 같은 시간을 가리킵니다."},
 {2,{0,-420},"[E / Space] 물가 살펴보기","물결이 천천히 흐릅니다. 이곳의 물은 마을 밭을 돌보는 데 쓰입니다."},
 {3,{0,355},"[E / Space] 과수나무 관찰","나뭇잎 아래 작은 열매를 살펴봤습니다. 서두르지 않고 자라는 나무입니다."},
 {4,{-260,-90},"[E / Space] 공동밭 살펴보기","이웃들이 나누어 돌보는 공동밭입니다. 직접 심고 수확하려면 마을마당 텃밭을 이용하세요."}
};
int NearbyInspectSpot()
{
 if(interiorMap>=0) return -1;
 for(int i=0;i<4;++i) {
  const auto p=game::WorldPoint(inspectSpots[i].map,inspectSpots[i].point);
  if(district==inspectSpots[i].map && Near(p.x,p.y,60)) return i;
 }
 return -1;
}
game::Vector2 seatApproach;
std::string lastNotice;
float noticeAge = 0;

bool PlayerSharesOutside() { return interiorMap<0; }

game::Vector2 RoomOrigin(int room) { return room==2?game::Vector2{555,0}:game::RegionOrigin(room); }
game::Vector2 RoomPoint(int room,game::Vector2 p) {const auto o=RoomOrigin(room);return {o.x+p.x,o.y+p.y};}
struct RoomFurniture { int room; const char *mesh; game::Vector2 center,half; const char *text; };
const RoomFurniture roomFurniture[]={
 {0,"room_table",{-295,256.5f},{65,21.5f},"마을 안내 테이블입니다. [B] 일지에서 주민의 생활 동선을 확인하세요."},
 {1,"room_table",{-295,256.5f},{65,21.5f},"식단 장부가 비어 있습니다. 내 밭에서 다 자란 작물 곁에 서서 [G]로 식재료를 보내세요."},
 {0,"room_shelf",{-420,278},{28,13},"밭 돌봄과 마을 생활 안내서를 모은 기록 선반입니다."},
 {1,"room_shelf",{-420,278},{28,13},"이웃들이 나눈 식재료를 보관하는 선반입니다."},
 {0,"room_cabinet",{-150,278},{36,13},"마을 공용 물품을 보관하는 안내 수납장입니다."},
 {1,"room_counter",{-150,278},{36,13},"싱크대와 조리대를 닦고 작은 냄비를 정돈했습니다."},
 {2,"room_table",{-295,256.5f},{65,21.5f},"상회에서 구매한 나의 원목 테이블입니다."},
 {2,"room_shelf",{-420,278},{28,13},"상회에서 구매한 나의 책장입니다."},
 {2,"room_bed",{-150,278},{36,13},"나의 침대에서 쉬었습니다."}
};
bool RoomFurnitureVisible(const RoomFurniture &f) {
    return f.room!=2 || homeEconomy.Owns(std::string(f.mesh)=="room_table"?1:std::string(f.mesh)=="room_shelf"?2:16);
}
bool BodyBlocked(game::Vector2 p)
{
    if (interiorMap >= 0)
    {
        const auto o = RoomOrigin(interiorMap);
        const float x = p.x-o.x, y=p.y-o.y;
        if(x < -458 || x > -97 || y < 164 || y > 293) return true;
        for(const auto &f:roomFurniture) if(f.room==interiorMap && RoomFurnitureVisible(f) && std::fabs(x-f.center.x)<f.half.x+9 && std::fabs(y-f.center.y)<f.half.y+9) return true;
        return false;
    }
    if(game::TreeBlocks(p,10) || PeopleBlockMove(-1,{g_PlayerX,g_PlayerY},p)) return true;
    // Body radius, rather than a single footpoint. Same solid actors as NPC navigation.
    for (float x : {-9.f, 0.f, 9.f})
        for (float y : {-9.f, 0.f, 9.f})
            if (g_Scene.BlockingAt({p.x+x,p.y+y})) return true;
    for (const auto &b : benches)
    {
        const auto v=game::WorldPoint(b.map,b.point);
        if (std::fabs(p.x-v.x)<49 && std::fabs(p.y-v.y)<18) return true;
    }
    return false;
}

bool TryEnvironmentInteract(bool preferFacilities)
{
    if (seatedBench >= 0)
    {
        seatedBench=-1;
        ShowLifeMessage("벤치에서 일어났습니다.",false);
        return true;
    }
    if (seatBlend>0) return true;
    if (interiorMap >= 0)
    {
        const auto o=RoomOrigin(interiorMap);
        if (Near(o.x-277.5f,o.y+175,35))
        {
            g_PlayerX=o.x-277.5f; g_PlayerY=o.y+125;
            interiorMap=-1; doorFade=1;
            ShowLifeMessage("문을 열고 마을로 나왔습니다.",false);
        }
        else {
            const RoomFurniture *target=nullptr;float distance=75;
            for(const auto &f:roomFurniture) if(f.room==interiorMap && RoomFurnitureVisible(f)) {
                const float d=std::hypot(g_PlayerX-o.x-f.center.x,g_PlayerY-o.y-f.center.y);
                if(d<distance) {distance=d;target=&f;}
            }
            if(target && interiorMap==2 && std::string(target->mesh)=="room_bed") {
                std::string message;const bool rested=g_Life.Rest(message);
                if(rested) {health=100;g_Audio.Play(game::SoundCue::Rest);}ShowLifeMessage(message,rested);
            } else if (target && interiorMap == 1 && std::string(target->mesh) == "room_table") {
                if (homeEconomy.MealReady(g_Life.day)) {
                    const bool squash = homeEconomy.mealCrop == 1;
                    homeEconomy.month.lastDish=homeEconomy.mealCrop;
                    homeEconomy.rememberedDish = homeEconomy.mealCrop;
                    homeEconomy.cookGeneration = g_Life.residents[kitchenResident].generation;
                    homeEconomy.mealCrop = -1;
                    homeEconomy.mealDay = 0;
                    ++homeEconomy.mealsServed;
                    const auto memory = g_Life.ShareSupper(squash);
                    g_Audio.Play(game::SoundCue::Rest);
                    ShowLifeMessage(memory + " · 적응도 +3", true);
                } else if (homeEconomy.mealCrop >= 0) {
                    ShowLifeMessage("내일 식사에 쓸 채소를 씻어 두었습니다. 다음 날 다시 들러주세요.", false);
                } else {
                    ShowLifeMessage(homeEconomy.mealsServed ? "함께 차린 밥상이 식단 장부에 남아 있습니다. 다음 수확도 기다릴게요." :
                                     target->text, false);
                }
            } else ShowLifeMessage(target?target->text:"가구 가까이에서 [E] 조사 · 남쪽 문으로 나가기",false);
        }
        return true;
    }
    // Existing quest work takes priority where a door or bench shares its approach.
    if(!preferFacilities) for(int q=0;q<7;++q) {
        const auto *step=CurrentStep(q);
        if(step && step->npc<0 && step->map==district &&
           NearActor("quest-object-"+std::to_string(q),{step->x,step->y},38)) return false;
    }
    if(district==0 && Near(277.5f,125,38)) {
        homeEconomy.guideSteps|=16;
        interiorMap=2;g_PlayerX=277.5f;g_PlayerY=178;doorFade=1;
        ShowLifeMessage("내 집 · 상회에서 가구를 구매하면 빈 공간이 채워집니다.",false);return true;
    }
    // Two useful public spaces; the rest of the village remains exterior-only.
    if ((district==0 || district==1))
    {
        const auto o=game::RegionOrigin(district);
        if (Near(o.x-277.5f,o.y+125,38))
        {
            interiorMap=district; doorFade=1;
            g_PlayerX=o.x-277.5f; g_PlayerY=o.y+178;
            ShowLifeMessage(district==0 ? "마을회관 · 식탁에서 생활 안내를 확인하세요. 남쪽 문으로 나갈 수 있습니다." : "공동부엌 · 식탁 조사와 남쪽 문 이용 [스페이스]",false);
            return true;
        }
    }
    for (int n=0;n<static_cast<int>(sizeof(benches)/sizeof(benches[0]));++n)
    {
        const auto &b=benches[n];const auto v=game::WorldPoint(b.map,b.point);
        if (b.map==district && Near(v.x,v.y,60))
        {
            game::Vector2 approach{v.x,v.y-32};
            if (BodyBlocked(approach)) {
                bool free=false;
                for(float side : {-36.f,36.f}) {
                    game::Vector2 alternative{v.x+side,v.y-32};
                    if(!BodyBlocked(alternative)) { approach=alternative;free=true;break; }
                }
                if(!free) { ShowLifeMessage("벤치 앞이 막혀 있습니다. 잠시 후 다시 이용해 주세요.",false);return true; }
            }
            seatApproach=approach; seatedBench=n;
            g_PlayerX=v.x;g_PlayerY=v.y;
            std::fill(std::begin(keys),std::end(keys),false);
            if (n==0) LifeRestAction();
            ShowLifeMessage("벤치에 앉았습니다. [스페이스] 일어나기",false);
            return true;
        }
    }
    const int inspect=NearbyInspectSpot();
    if(inspect>=0) {
        std::string text=inspectSpots[inspect].text;
        if(inspect==0) text += " 현재 " + std::to_string(static_cast<int>(clockTime)) + "시입니다.";
        ShowLifeMessage(text,false); return true;
    }
    return false;
}

void TickEnvironment(float dt)
{
    doorFade=(std::max)(0.f,doorFade-dt*3);
    if (notice[0] && lastNotice != notice)
    {
        lastNotice=notice; noticeAge=0;
    }
    else noticeAge+=static_cast<float>(g_LifeFrameSeconds>=0?g_LifeFrameSeconds:dt);
    if (noticeAge>=3) notice[0]='\0';
    const float target=seatedBench>=0?1.f:0.f;
    const float step=dt*3;
    const float before=seatBlend;
    seatBlend += (std::max)(-step,(std::min)(step,target-seatBlend));
    if(seatedBench<0 && before>0 && seatBlend==0) {
        g_PlayerX=seatApproach.x;g_PlayerY=seatApproach.y;
    }
}

void ResetEnvironment() { greetingResident=-1; seatedBench=-1; interiorMap=-1; seatBlend=0; doorFade=0; shopOpen=-1; lastNotice.clear(); noticeAge=0; }

game::Vector2 PersistentPlayerPosition()
{
    if(interiorMap>=0) return RoomPoint(interiorMap,{-277.5f,125});
    return (seatedBench>=0||seatBlend>0)?seatApproach:game::Vector2{g_PlayerX,g_PlayerY};
}

const char *ClockPauseReason();

// One resolver supplies the highlight, prompt and E/Space action. Strict '<' keeps ties stable.
enum class InteractionKind { None,Story,Stand,Exit,Door,Bench,Furniture,Npc,Farm,Quest,Inspect,Home,Warp,Shop };
struct InteractionTarget {
    InteractionKind kind=InteractionKind::None;int index=-1;game::Vector2 position;
    std::string label;
};
InteractionTarget FocusedInteraction()
{
    InteractionTarget result;float best=1e9f;
    if(ClockPauseReason()) return result;
    auto offer=[&](InteractionKind kind,int index,game::Vector2 p,float radius,const std::string &label) {
        const float d=std::hypot(g_PlayerX-p.x,g_PlayerY-p.y);
        if(d<radius && d<best) {best=d;result.kind=kind;result.index=index;result.position=p;result.label=label;}
    };
    if(seatedBench>=0) { result.kind=InteractionKind::Stand;result.index=seatedBench;
        result.position={g_PlayerX,g_PlayerY};result.label="벤치에서 일어나기";return result; }
    if(seatBlend>0) return result;
    if(interiorMap>=0) {
        offer(InteractionKind::Exit,interiorMap,RoomPoint(interiorMap,{-277.5f,175}),35,"마을로 나가기");
        for(int i=0;i<static_cast<int>(sizeof(roomFurniture)/sizeof(roomFurniture[0]));++i) if(roomFurniture[i].room==interiorMap && RoomFurnitureVisible(roomFurniture[i]))
            offer(InteractionKind::Furniture,i,RoomPoint(interiorMap,roomFurniture[i].center),75,
                  std::string(roomFurniture[i].mesh)=="room_bed"?"침대에서 쉬기":std::string(roomFurniture[i].mesh)=="room_table"?"테이블 살펴보기":"선반·수납장 살펴보기");
        return result;
    }
    if(tutorialStage<8 && tutorialPage<0 && Near(TutorialX(),TutorialY(),tutorialStage==4?38.f:65.f)) {
        result.kind=InteractionKind::Story;result.position=TutorialPosition();result.label=tutorialGoals[tutorialStage];return result;
    }
    if(district==0 || district==1) offer(InteractionKind::Door,district,game::WorldPoint(district,{-277.5f,125}),38,
        district==0?"마을회관 들어가기":"공동부엌 들어가기");
    if(district==0) {
        offer(InteractionKind::Door,2,{277.5f,125},38,"내 집 들어가기");
        offer(InteractionKind::Shop,1,{160,125},40,"종묘점 · 씨앗 구매");
    }
    if(district==1) offer(InteractionKind::Shop,0,game::WorldPoint(1,{-160,125}),40,"상회 · 가구 구매");
    for(int i=0;i<static_cast<int>(sizeof(benches)/sizeof(benches[0]));++i)
        if(benches[i].map==district) offer(InteractionKind::Bench,i,game::WorldPoint(district,benches[i].point),60,"벤치에 앉기");
    if(tutorialStage>=8) {
        for(int i=0;i<7;++i) if(residents[i].map==district && ActorCanInteract(residents[i].name))
            offer(InteractionKind::Npc,i,ActorPosition(residents[i].name,{residents[i].x,residents[i].y}),48,
                  g_Life.ResidentName(i)+" · "+(VisitAvailable(i)?visitScenes[i].action:"대화하기"));
        if(district==0) offer(InteractionKind::Farm,0,kLifeFarm,45,HarvestReady() ? (homeEconomy.mealCrop < 0 ? "수확 판매 · [G] 공동부엌에 보내기" : "수확 판매") :
                g_Life.plantedDay < 0 ? "씨앗 심기" : g_Life.wateredDay == g_Life.day ? "오늘 물 주기 완료" : "작물에 물 주기");
        for(int q=0;q<7;++q) {
            const auto *step=CurrentStep(q);
            if(step && step->npc<0 && step->map==district && ActorCanInteract("quest-object-"+std::to_string(q)))
                offer(InteractionKind::Quest,q,ActorPosition("quest-object-"+std::to_string(q),{step->x,step->y}),38,step->goal);
        }
    }
    for(int i=0;i<4;++i) if(inspectSpots[i].map==district)
        offer(InteractionKind::Inspect,i,game::WorldPoint(district,inspectSpots[i].point),60,"주변 살펴보기");
    for(int i=0;i<7;++i) if(residents[i].map==district)
        offer(InteractionKind::Home,i,game::WorldPoint(district,ResidentPorch(i)),60,g_Life.ResidentName(i)+"의 집 살펴보기");
    if(StandingWarp()>=0) {const int w=StandingWarp();offer(InteractionKind::Warp,w,ActorPosition("warp-"+std::to_string(w),{warpX[w],warpY[w]}),40,"연결된 길 방향 확인");}
    return result;
}
bool ShareFocusedHarvest()
{
    return FocusedInteraction().kind == InteractionKind::Farm && LifeFarmAction(true);
}

bool ExecuteFocusedInteraction()
{
    const auto target=FocusedInteraction();
    switch(target.kind) {
    case InteractionKind::None: return false;
    case InteractionKind::Story: TutorialInteract();return true;
    case InteractionKind::Shop: shopOpen=target.index;std::fill(std::begin(keys),std::end(keys),false);return true;
    case InteractionKind::Npc:
        if(VisitAvailable(target.index)) {
            homeEconomy.month.invitation=game::Invitation::Attended;
            greetingResident=target.index;
            greetingLine=visitScenes[target.index].reply;
            g_Life.AttendVisit(target.index,greetingLine);
            g_Audio.Play(game::SoundCue::Greeting);
            SaveWorld();RefreshMonitoring(true);
        } else socialNpc=target.index;
        std::fill(std::begin(keys),std::end(keys),false);return true;
    case InteractionKind::Farm: LifeFarmAction();return true;
    case InteractionKind::Quest: tracked=target.index;StartStep(target.index);return true;
    case InteractionKind::Home: return TryResidentHome();
    case InteractionKind::Warp: QuestInteract();return true;
    default: return TryEnvironmentInteract(true);
    }
}

struct ShopProduct { const char *name;int price;unsigned bit;int crop,quantity;const char *effect; };
const ShopProduct homeProducts[]={
 {"원목 테이블",24,1,-1,0,"집 중앙에 테이블 배치"},
 {"기록 책장",20,2,-1,0,"집 왼쪽에 책장 배치"},
 {"직조 러그",10,4,-1,0,"집 바닥에 러그 배치"},
 {"따뜻한 조명",12,8,-1,0,"집 오른쪽에 조명 배치"},
 {"휴식 침대",35,16,-1,0,"집에서 하루 한 번 휴식 가능"}
};
const ShopProduct seedProducts[]={
 {"무 씨앗 3개",6,0,0,3,"한 번 수확 시 화폐 5 · 3일 재배"},
 {"호박 씨앗 2개",10,0,1,2,"한 번 수확 시 화폐 12 · 3일 재배"}
};
bool BuyShopItem(int slot)
{
    if(shopOpen<0 || shopOpen>1 || slot<0 || slot>=(shopOpen==0?5:2)) return false;
    const auto &item=shopOpen==0?homeProducts[slot]:seedProducts[slot];
    if(item.bit && homeEconomy.Owns(item.bit)) {g_Audio.Play(game::SoundCue::Denied);ShowLifeMessage("이미 집에 배치한 가구입니다.",false);return false;}
    if(coins<item.price) {g_Audio.Play(game::SoundCue::Denied);ShowLifeMessage("화폐가 부족합니다. 의뢰를 돕거나 내 밭에서 작물을 수확하세요.",false);return false;}
    if(item.crop>=0 && homeEconomy.Seeds(item.crop)>99-item.quantity) {g_Audio.Play(game::SoundCue::Denied);ShowLifeMessage("씨앗은 종류별 99개까지 보관할 수 있습니다.",false);return false;}
    const auto before=homeEconomy;const int balance=coins;
    coins-=item.price;
    if(item.bit) homeEconomy.furniture|=item.bit;
    else {homeEconomy.Seeds(item.crop)+=item.quantity;homeEconomy.selectedCrop=item.crop;}
    homeEconomy.guideSteps|=item.bit?8:4;
    if(!SaveWorld()) {homeEconomy=before;coins=balance;ShowLifeMessage("저장에 실패해 구매를 취소했습니다. 화폐는 차감되지 않았습니다.",false);return false;}
    g_Audio.Play(game::SoundCue::Purchase);
    ShowLifeMessage(std::string(item.name)+" 구매 완료 · "+item.effect,false);return true;
}
