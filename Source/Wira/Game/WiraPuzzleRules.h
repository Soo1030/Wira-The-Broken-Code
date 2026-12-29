#pragma once
#include <array>
#include "Game/WiraIndustrialRules.h"
#include "Game/WiraCodexRules.h"
namespace WiraPuzzleRules
{
// Directions: north=1, east=2, south=4, west=8. Every connection is reciprocal.
inline int Rotate(int Mask) { return ((Mask << 1) & 15) | ((Mask >> 3) & 1); }
inline std::array<int,9> InitialCircuit() { return {{5,5,3,10,0,10,6,5,12}}; }
inline unsigned Powered(const std::array<int,9>& Tiles)
{
    if (!(Tiles[0]&8)) return 0;
    unsigned Seen=1; bool Changed=true;
    const int DX[4]={0,1,0,-1}, DY[4]={-1,0,1,0};
    while (Changed)
    {
        Changed=false;
        for(int I=0;I<9;++I) if(Seen&(1u<<I))
            for(int D=0;D<4;++D)
            {
                const int X=I%3+DX[D], Y=I/3+DY[D];
                if(X<0 || X>2 || Y<0 || Y>2) continue;
                const int J=Y*3+X;
                if((Tiles[I]&(1<<D)) && (Tiles[J]&(1<<((D+2)%4))) && !(Seen&(1u<<J)))
                { Seen|=1u<<J; Changed=true; }
            }
    }
    return Seen;
}
inline bool CircuitSolved(const std::array<int,9>& Tiles)
{ return (Powered(Tiles)&(1u<<8)) && (Tiles[8]&2); }
// Uniform draw from the available values. Skip the previous session's value
// without a rejection loop, even when randomness is deterministic in a test.
inline int CodeFromDraw(int Draw,int Previous)
{
    const bool Skip=Previous>=100 && Previous<=999;
    const int Value=100+Draw%(Skip?899:900);
    return Skip && Value>=Previous?Value+1:Value;
}
struct State
{
    // Legacy standalone rule fixture. Play sessions always call SetAccessCode at BeginPlay.
    std::array<int,3> Target{{4,2,7}};
    bool SetAccessCode(int Value)
    {
        if(Value<100 || Value>999 || Clues || Solved)return false;
        Target={{Value/100,Value/10%10,Value%10}};
        return true;
    }
    std::array<int,3> Digits{{0,0,0}};
    std::array<int,9> Tiles=InitialCircuit();
    std::array<int,4> Records{{2,0,3,1}};
    int Selected=-1;
    unsigned Clues=0;
    bool Solved=false;
    WiraIndustrialRules::State Industrial;
    WiraCodexRules::State Codex;
    bool ReadClue(int Index)
    { if(Index<0 || Index>2) return false; Clues|=1u<<Index; return true; }
    bool Press(int Kind,int Index,float Window=0.16f)
    {
        if(Solved) return false;
        if(Kind==0 && Index>=0 && Index<3) { Digits[Index]=(Digits[Index]+1)%10; return true; }
        if(Kind==1 && Index>=0 && Index<9 && Tiles[Index]) { Tiles[Index]=Rotate(Tiles[Index]); return true; }
        if(Kind==2 && Index>=0 && Index<4)
        {
            if(Selected<0) Selected=Index;
            else { const int V=Records[Index]; Records[Index]=Records[Selected]; Records[Selected]=V; Selected=-1; }
            return true;
        }
        return Kind>=6&&Kind<=8?Codex.Press(Kind,Index):Industrial.Press(Kind,Index,Window);
    }
    bool AnswerCorrect(int Kind) const
    {
        if(Kind==0) return Clues==7 && Digits==Target;
        if(Kind==1) return CircuitSolved(Tiles);
        if(Kind==2) return Records==std::array<int,4>{{0,1,2,3}};
        return Kind>=6&&Kind<=8?Codex.AnswerCorrect(Kind):Industrial.AnswerCorrect(Kind);
    }
    bool Submit(int Kind,bool RewardValid,bool AreaClear)
    {
        if(Solved || !RewardValid || !AreaClear || !AnswerCorrect(Kind)) return false;
        Solved=true; return true;
    }
};
}
