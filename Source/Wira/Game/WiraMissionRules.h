#pragma once
// Engine-independent production rules, also exercised by the standalone C++ tests.
namespace WiraRules
{
    enum class Result { Playing, Complete, Failed };
    struct Objectives
    {
        int RequiredCodex = 0;
        int CollectedCodex = 0;
        int RegisteredEnemies = 0;
        int ArrestedEnemies = 0;
        int PendingEncounters = 0;
        bool RequiresBoss = false;
        bool BossArrested = false;
        bool RequiresTerminal = false;
        bool TerminalHacked = false;
        bool TutorialFinished = true;
    };
    inline bool GoalsMet(const Objectives& O)
    {
        const bool HasObjective = O.RequiredCodex > 0 || O.RegisteredEnemies > 0 || O.RequiresBoss;
        return HasObjective && O.CollectedCodex >= O.RequiredCodex &&
            O.ArrestedEnemies >= O.RegisteredEnemies && O.PendingEncounters == 0 &&
            (!O.RequiresBoss || O.BossArrested) && O.TutorialFinished;
    }
    inline Result Evaluate(bool Ready, bool PlayerAlive, const Objectives& O)
    {
        if (!Ready) return Result::Playing;
        if (!PlayerAlive) return Result::Failed;
        return GoalsMet(O) && (!O.RequiresTerminal || O.TerminalHacked) ? Result::Complete : Result::Playing;
    }
    inline float DamageHealth(float Health, float Damage)
    {
        if (!(Damage > 0.0f)) return Health;
        return Damage >= Health ? 0.0f : Health - Damage;
    }
    inline bool CanArrest(float Health, bool Downed, bool Arrested)
    { return Health <= 0.0f && Downed && !Arrested; }

    // At most one travel attempt per visit. Waits for completion and menu resume.
    // A failed destination can be retried by leaving and entering again.
    // Stage -1 keeps legacy free-form maps; 0 tutorial, 1 Slums, 2 Industrial,
    // 3 Core Tower, 4 Boss. Values match EWiraCollectibleKind in GameplayTypes.
    inline int ArrestQuota(int Stage,int Registered)
    { return Stage>=0 && Stage<=3 ? 1 : Registered; }
    inline int CollectionKindForStage(int Stage)
    { return Stage==0 || Stage==1 ? 1 : Stage==2 ? 2 : Stage==3 ? 3 : 0; }
    inline int CollectionCountForStage(int Stage)
    { return Stage==0 ? 1 : Stage>=1 && Stage<=3 ? 3 : Stage==4 ? 0 : -1; }
    inline bool AcceptsCollectionKind(int Stage,int Kind)
    { return Stage==-1 || (Stage>=0 && Stage<=3 && Kind==CollectionKindForStage(Stage)); }
    inline bool CanCollectStageItem(int Stage,int Kind,int Matches,bool AlreadyCollected,int Count)
    {
        return Matches==1 && !AlreadyCollected && AcceptsCollectionKind(Stage,Kind) &&
            (Stage==-1 || Count<CollectionCountForStage(Stage));
    }

    struct PortalGate
    {
        bool Attempted=false;
        void Reset() { Attempted=false; }
        bool ShouldAttempt(bool Inside,bool Complete,bool Paused)
        {
            if (!Inside) { Reset(); return false; }
            if (!Complete || Paused || Attempted) return false;
            Attempted=true; return true;
        }
    };

    struct SwingGate
    {
        bool Armed=false, Active=false, Hit=false;
        void Reset() { Armed=false; Active=false; Hit=false; }
        bool Sample(float Speed,float Grip,float Threshold,bool Valid,bool& Started)
        {
            Started=false;
            if (!Valid) { Reset(); return false; }
            if (Speed<Threshold*.4f || Grip<.3f)
            { Armed=true; Active=false; Hit=false; return false; }
            if (Grip>.55f && Speed>=Threshold && Armed)
            { Armed=false; Active=true; Hit=false; Started=true; }
            return Active && !Hit && Grip>.55f && Speed>=Threshold;
        }
        void MarkHit() { Hit=true; }
    };
}
