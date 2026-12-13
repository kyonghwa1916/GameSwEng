#pragma once
#include <array>
#include <iomanip>
#include <istream>
#include <ostream>
#include <string>

namespace game {
enum class Invitation { None, Offered, Accepted, Declined, Attended };
struct MonthStory {
    Invitation invitation=Invitation::None;
    int host=-1, generation=-1, meetingDay=0, lastDish=-1, lastChoice=-1;
    std::string closing;
};
struct RequestMemory {
    int generation=-1;
    bool departed=false;
};
struct HomeEconomy {
    MonthStory month;
    std::array<RequestMemory,7> requestMemories{};
    bool hasRequestHistory=false;
    int radishSeeds=3, squashSeeds=0, selectedCrop=0, plantedCrop=-1;
    int mealCrop=-1, mealDay=0, mealsServed=0;
    int rememberedDish=-1, cookGeneration=-1;
    void ForgetSupper() { rememberedDish=-1; cookGeneration=-1; }
    bool MealReady(int day) const { return mealCrop>=0 && day>=mealDay; }
    unsigned furniture=0;
    unsigned guideSteps=0;
    int FurnitureCount() const {int count=0;for(unsigned bit=1;bit<=16;bit<<=1) if(Owns(bit)) ++count;return count;}
    bool Owns(unsigned bit) const { return (furniture&bit)!=0; }
    int &Seeds(int crop) { return crop==1?squashSeeds:radishSeeds; }
    void Write(std::ostream &out) const {
        out<<"ECONOMY1 "<<radishSeeds<<' '<<squashSeeds<<' '<<selectedCrop<<' '<<plantedCrop<<' '<<furniture<<'\n';
        out<<"WELCOME1 "<<guideSteps<<'\n';
        out<<"SUPPER1 "<<mealCrop<<' '<<mealDay<<' '<<mealsServed<<'\n';
        out<<"REUNION1 "<<rememberedDish<<' '<<cookGeneration<<'\n';
        out<<"REQUESTMEM1";
        for(const auto &m:requestMemories) out<<' '<<m.generation<<' '<<int(m.departed);
        out<<'\n';
        out<<"MONTHSTORY1 "<<int(month.invitation)<<' '<<month.host<<' '<<month.generation<<' '
           <<month.meetingDay<<' '<<month.lastDish<<' '<<month.lastChoice<<' '<<std::quoted(month.closing)<<'\n';
    }
    bool Read(std::istream &in) {
        HomeEconomy next;
        if(!(in>>next.radishSeeds>>next.squashSeeds>>next.selectedCrop>>next.plantedCrop>>next.furniture) ||
           next.radishSeeds<0 || next.radishSeeds>99 || next.squashSeeds<0 || next.squashSeeds>99 ||
           next.selectedCrop<0 || next.selectedCrop>1 || next.plantedCrop< -1 || next.plantedCrop>1 || next.furniture>31) return false;
        std::string tag;
        if(in>>tag) {
            if(tag!="WELCOME1" || !(in>>next.guideSteps) || next.guideSteps>63) return false;
        }
        if(in>>tag) {
            if(tag!="SUPPER1" || !(in>>next.mealCrop>>next.mealDay>>next.mealsServed) ||
               next.mealCrop < -1 || next.mealCrop > 1 || next.mealDay < 0 || next.mealDay > 200001 ||
               (next.mealCrop == -1) != (next.mealDay == 0) || next.mealsServed < 0 ||
               next.mealsServed > 20000000) return false;
        }
        if(in>>tag) {
            if(tag!="REUNION1" || !(in>>next.rememberedDish>>next.cookGeneration) ||
               next.rememberedDish < -1 || next.rememberedDish > 1 || next.cookGeneration < -1 ||
               (next.rememberedDish == -1) != (next.cookGeneration == -1) ||
               (next.rememberedDish >= 0 && next.mealsServed == 0)) return false;
        }
        if(in>>tag) {
            if(tag!="REQUESTMEM1") return false;
            for(auto &m:next.requestMemories) {
                int departed;
                if(!(in>>m.generation>>departed) || m.generation< -1 || (departed!=0 && departed!=1) ||
                   (m.generation<0 && departed)) return false;
                m.departed=departed!=0;
            }
            next.hasRequestHistory=true;
        }
        if(in>>tag) {
            int status;
            auto &s=next.month;
            if(tag!="MONTHSTORY1" || !(in>>status>>s.host>>s.generation>>s.meetingDay>>s.lastDish>>s.lastChoice>>std::quoted(s.closing))
               || status<0 || status>4 || s.host< -1 || s.host>6 || s.lastDish< -1 || s.lastDish>1 ||
               s.lastChoice< -1 || s.lastChoice>6 || s.closing.size()>2048) return false;
            if(status==0 ? (s.host!=-1 || s.generation!=-1 || s.meetingDay!=0) :
               (s.host<0 || s.generation<0 || s.generation>100 || s.meetingDay<13 || s.meetingDay>21)) return false;
            s.invitation=static_cast<Invitation>(status);
        }
        *this=next;return true;
    }
};
}
