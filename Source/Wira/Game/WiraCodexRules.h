#pragma once
#include <array>
#include <cmath>
namespace WiraCodexRules
{
enum class Action { None, Changed, Replay, Wait, NeedReplay, CorrectSignal, WrongSignal };
struct Record { bool Signed; int Expected; int Actual; bool Untampered; };
inline const std::array<Record,6>& Records()
{
    static const std::array<Record,6> Data{{
        {true,41,41,true},{false,72,72,true},{true,18,81,true},
        {true,56,56,true},{true,90,90,false},{true,33,33,true}}};
    return Data;
}
inline unsigned ValidRecords()
{
    unsigned Mask=0;const auto& Data=Records();
    for(int I=0;I<6;++I)if(Data[I].Signed&&Data[I].Expected==Data[I].Actual&&Data[I].Untampered)Mask|=1u<<I;
    return Mask;
}
inline unsigned ToggleMask(int Cell)
{
    if(Cell<0||Cell>8)return 0;
    unsigned Mask=1u<<Cell;
    if(Cell>=3)Mask|=1u<<(Cell-3);
    if(Cell<6)Mask|=1u<<(Cell+3);
    if(Cell%3>0)Mask|=1u<<(Cell-1);
    if(Cell%3<2)Mask|=1u<<(Cell+1);
    return Mask;
}
inline unsigned InitialFirewall()
{
    // A guaranteed-solvable layout; every node affects itself and its orthogonal neighbors.
    return 511u^ToggleMask(0)^ToggleMask(2)^ToggleMask(4)^ToggleMask(6)^ToggleMask(8);
}
inline const std::array<int,5>& Sequence()
{ static const std::array<int,5> Values{{0,2,1,3,0}};return Values; }
struct State
{
    unsigned Firewall=InitialFirewall(), SelectedRecords=0;
    int Matched=0;
    float PlaybackSeconds=0;
    bool Playing=false, HasSeen=false;
    Action LastAction=Action::None;
    static float Interval(float Seconds)
    {return !std::isfinite(Seconds)?1.f:Seconds<.6f?.6f:Seconds>2.f?2.f:Seconds;}
    void Advance(float Delta,float Duration=1.f)
    {
        if(!Playing||!std::isfinite(Delta)||Delta<=0)return;
        PlaybackSeconds+=Delta>.25f?.25f:Delta;
        if(PlaybackSeconds>=5*Interval(Duration)) { Playing=false;HasSeen=true; }
    }
    int LitSignal(float Duration=1.f) const
    {
        if(!Playing)return -1;
        const float Step=PlaybackSeconds/Interval(Duration);
        const int Index=static_cast<int>(Step);
        // A blank part between flashes makes repeated symbols distinguishable.
        return Index>=0&&Index<5&&Step-Index<.65f?Sequence()[Index]:-1;
    }
    bool Press(int Kind,int Index)
    {
        LastAction=Action::None;
        if(Kind==6&&Index>=0&&Index<9)
        {Firewall^=ToggleMask(Index);LastAction=Action::Changed;return true;}
        if(Kind==7&&Index>=0&&Index<5)
        {
            if(Index==4)
            {Playing=true;HasSeen=false;Matched=0;PlaybackSeconds=0;LastAction=Action::Replay;return true;}
            if(Playing){LastAction=Action::Wait;return true;}
            if(!HasSeen){LastAction=Action::NeedReplay;return true;}
            if(Matched>=5)return false;
            if(Index==Sequence()[Matched]){++Matched;LastAction=Action::CorrectSignal;}
            else{Matched=0;LastAction=Action::WrongSignal;}
            return true;
        }
        if(Kind==8&&Index>=0&&Index<6)
        {SelectedRecords^=1u<<Index;LastAction=Action::Changed;return true;}
        return false;
    }
    bool AnswerCorrect(int Kind) const
    {
        if(Kind==6)return Firewall==511;
        if(Kind==7)return HasSeen&&!Playing&&Matched==5;
        if(Kind==8)return SelectedRecords==ValidRecords();
        return false;
    }
};
}
