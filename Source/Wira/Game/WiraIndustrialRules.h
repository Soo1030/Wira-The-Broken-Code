#pragma once
#include <array>
#include <cmath>
namespace WiraIndustrialRules
{
inline int StageForKind(int Kind) { return Kind>=0 && Kind<=2?1:Kind>=3 && Kind<=5?2:Kind>=6 && Kind<=8?3:-1; }
inline bool CoreKind(int Kind) { return StageForKind(Kind)==2; }
enum class Action { None, Changed, Limit, TimingMiss, ChannelLocked, CraneBlocked, Picked, Delivered, WrongDock, Reset };
struct State
{
    std::array<int,3> Valves{{0,0,0}};
    std::array<float,3> Phases{{0.05f,0.25f,0.75f}};
    std::array<bool,3> Locked{{false,false,false}};
    int CraneCell=12;
    bool Carrying=false, CargoDelivered=false;
    Action LastAction=Action::None;
    static bool Blocked(int Cell) { return Cell==5 || Cell==6 || Cell==9; }
    static float Window(float Width)
    { return !std::isfinite(Width)?0.16f:Width<0.08f?0.08f:Width>0.40f?0.40f:Width; }
    static bool InWindow(float Phase,float Width)
    { return std::isfinite(Phase) && Phase>=0.5f-Window(Width) && Phase<=0.5f+Window(Width); }
    std::array<int,3> Pressures() const
    { return {{20+15*Valves[0]+5*Valves[1],15+10*Valves[1]+10*Valves[2],10+5*Valves[0]+15*Valves[2]}}; }
    bool PressureReady() const
    { const auto P=Pressures();return P[0]>=60&&P[0]<=70&&P[1]>=50&&P[1]<=60&&P[2]>=45&&P[2]<=55; }
    void Advance(float Seconds)
    {
        if(!std::isfinite(Seconds) || Seconds<=0) return;
        // Slow through long frame hitches instead of skipping every readable window.
        const float Step=Seconds>0.25f?0.25f:Seconds;
        for(int I=0;I<3;++I) if(!Locked[I])
        { Phases[I]+=Step*(0.28f+I*0.04f);Phases[I]-=std::floor(Phases[I]); }
    }
    bool Press(int Kind,int Index,float Width=0.16f)
    {
        LastAction=Action::None;
        if(Kind==3 && Index>=0 && Index<6)
        {
            int& V=Valves[Index/2];const int Next=V+(Index%2?1:-1);
            if(Next<0 || Next>4) {LastAction=Action::Limit;return true;}
            V=Next;LastAction=Action::Changed;return true;
        }
        if(Kind==4 && Index>=0 && Index<3)
        {
            if(Locked[Index]) {LastAction=Action::ChannelLocked;return true;}
            if(InWindow(Phases[Index],Width)) {Locked[Index]=true;LastAction=Action::ChannelLocked;}
            else {Phases[Index]=0;LastAction=Action::TimingMiss;}
            return true;
        }
        if(Kind==5 && Index>=0 && Index<6)
        {
            if(CargoDelivered) return false;
            if(Index==5) {CraneCell=12;Carrying=false;CargoDelivered=false;LastAction=Action::Reset;return true;}
            if(Index==4)
            {
                if(!Carrying && CraneCell==15) {Carrying=true;LastAction=Action::Picked;}
                else if(Carrying && CraneCell==0) {Carrying=false;CargoDelivered=true;LastAction=Action::Delivered;}
                else LastAction=Action::WrongDock;
                return true;
            }
            const int DX[4]={0,1,0,-1},DY[4]={-1,0,1,0};
            const int X=CraneCell%4+DX[Index],Y=CraneCell/4+DY[Index];
            if(X<0||X>3||Y<0||Y>3||Blocked(Y*4+X)) {LastAction=Action::CraneBlocked;return true;}
            CraneCell=Y*4+X;LastAction=Action::Changed;return true;
        }
        return false;
    }
    bool AnswerCorrect(int Kind) const
    {
        if(Kind==3)return PressureReady();
        if(Kind==4)return Locked[0]&&Locked[1]&&Locked[2];
        if(Kind==5)return CargoDelivered;
        return false;
    }
};
}
