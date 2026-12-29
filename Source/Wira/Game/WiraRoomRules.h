#pragma once
#include <cmath>
namespace WiraRoomRules
{
enum class Phase { Idle, Entering, Inside, Returning, Cooldown, Complete };
struct Flow
{
    Phase Current=Phase::Idle;
    float Charge=0;
    bool RewardPending=false;
    bool UpdateCharge(float DT,bool Eligible,bool OnPad,bool Solved)
    {
        if(Current==Phase::Cooldown) {if(!OnPad)Current=Phase::Idle;return false;}
        if(Current!=Phase::Idle)return false;
        if(Solved){Current=Phase::Complete;return false;}
        if(!Eligible||!OnPad){Charge=0;return false;}
        if(!std::isfinite(DT)||DT<=0)return false;
        Charge+=DT>.25f?.25f:DT;
        if(Charge<1.f)return false;
        Current=Phase::Entering;Charge=0;return true;
    }
    bool Entered(bool Success)
    {if(Current!=Phase::Entering)return false;Current=Success?Phase::Inside:Phase::Cooldown;return Success;}
    bool RequestReturn(bool Solved)
    {if(Current!=Phase::Inside)return false;RewardPending=Solved;Current=Phase::Returning;return true;}
    bool Returned(bool Success)
    {
        if(Current!=Phase::Returning)return false;
        if(!Success){Current=Phase::Inside;return false;}
        Current=RewardPending?Phase::Complete:Phase::Cooldown;return true;
    }
    bool ConsumeReward()
    {if(Current!=Phase::Complete||!RewardPending)return false;RewardPending=false;return true;}
};
}
