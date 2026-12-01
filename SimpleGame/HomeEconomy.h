#pragma once
#include <istream>
#include <ostream>
#include <string>

namespace game {
struct HomeEconomy {
    int radishSeeds=3, squashSeeds=0, selectedCrop=0, plantedCrop=-1;
    unsigned furniture=0;
    unsigned guideSteps=0;
    int FurnitureCount() const {int count=0;for(unsigned bit=1;bit<=16;bit<<=1) if(Owns(bit)) ++count;return count;}
    bool Owns(unsigned bit) const { return (furniture&bit)!=0; }
    int &Seeds(int crop) { return crop==1?squashSeeds:radishSeeds; }
    void Write(std::ostream &out) const {
        out<<"ECONOMY1 "<<radishSeeds<<' '<<squashSeeds<<' '<<selectedCrop<<' '<<plantedCrop<<' '<<furniture<<'\n';
        out<<"WELCOME1 "<<guideSteps<<'\n';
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
        *this=next;return true;
    }
};
}
