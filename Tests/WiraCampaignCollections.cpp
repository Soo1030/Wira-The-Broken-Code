#include "Game/WiraMissionRules.h"
#include <cassert>
#include <iostream>
using namespace WiraRules;
int main()
{
    assert(CollectionCountForStage(0)==1);
    assert(CollectionCountForStage(4)==0);
    for(int stage=1;stage<=3;++stage)
    {
        assert(CollectionCountForStage(stage)==3);
        assert(CollectionKindForStage(stage)==stage);
        for(int count=0;count<=3;++count)
        {
            assert(CanCollectStageItem(stage,stage,1,false,count)==(count<3));
            assert(!CanCollectStageItem(stage,stage,2,false,count));
            assert(!CanCollectStageItem(stage,stage,1,true,count));
            assert(!CanCollectStageItem(stage,1+stage%3,1,false,count));
            // Core Tower uses the same one-arrest gate.
            assert(ArrestQuota(stage,3)==1);
            for(int arrests=0;arrests<=1;++arrests)
            {
                Objectives o;
                o.RequiredCodex=CollectionCountForStage(stage);
                o.CollectedCodex=count;
                o.RegisteredEnemies=ArrestQuota(stage,1);
                o.ArrestedEnemies=arrests;
                const bool ready=Evaluate(true,true,o)==Result::Complete;
                assert(ready==(count==3 && arrests==1));
                o.PendingEncounters=1;
                assert(Evaluate(true,true,o)==Result::Playing);
                o.PendingEncounters=0;
                assert(Evaluate(true,false,o)==Result::Failed);
                PortalGate exit;
                assert(!exit.ShouldAttempt(false,ready,false));
                assert(!exit.ShouldAttempt(true,ready,true));
                assert(exit.ShouldAttempt(true,ready,false)==ready);
                assert(!exit.ShouldAttempt(true,ready,false));
            }
        }
    }
    std::cout<<"Campaign collections and exit conditions passed\n";
}
