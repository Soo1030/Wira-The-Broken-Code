#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Game/WiraMissionRules.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWiraRulesTest,"Wira.Rules.MissionAndCombat",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWiraRulesTest::RunTest(const FString& Parameters)
{
    using namespace WiraRules;
    Objectives O; O.RequiredCodex=3; O.RegisteredEnemies=2;
    TestTrue(TEXT("Incomplete mission stays active"),Evaluate(true,true,O)==Result::Playing);
    O.CollectedCodex=3; O.ArrestedEnemies=2; O.PendingEncounters=1;
    TestTrue(TEXT("Future wave blocks early victory"),Evaluate(true,true,O)==Result::Playing);
    O.PendingEncounters=0;
    TestTrue(TEXT("All required objectives win"),Evaluate(true,true,O)==Result::Complete);
    TestTrue(TEXT("Death takes precedence"),Evaluate(true,false,O)==Result::Failed);
    TestTrue(TEXT("Enemy reaches zero"),DamageHealth(10,10)==0);
    TestTrue(TEXT("Only downed enemy can be arrested"),CanArrest(0,true,false));
    TestFalse(TEXT("Duplicate arrest rejected"),CanArrest(0,true,true));
    TestTrue(TEXT("Level 1 only fragments"),CanCollectStageItem(1,1,1,false,0));
    TestFalse(TEXT("Wrong type rejected in Level 2"),CanCollectStageItem(2,1,1,false,0));
    TestTrue(TEXT("Level 2 core accepted"),CanCollectStageItem(2,2,1,false,2));
    TestFalse(TEXT("Level 3 duplicate ID rejected"),CanCollectStageItem(3,3,2,false,0));
    TestFalse(TEXT("Level 3 cannot exceed quota"),CanCollectStageItem(3,3,1,false,3));
    TestFalse(TEXT("Boss rejects pickups"),CanCollectStageItem(4,3,1,false,0));
    PortalGate Portal;
    TestFalse(TEXT("Exit locked until mission complete"),Portal.ShouldAttempt(true,false,false));
    TestFalse(TEXT("Wait for result menu resume"),Portal.ShouldAttempt(true,true,true));
    TestTrue(TEXT("Completion while inside exit is handled"),Portal.ShouldAttempt(true,true,false));
    TestFalse(TEXT("Failed travel does not spam retries"),Portal.ShouldAttempt(true,true,false));
    Portal.ShouldAttempt(false,true,false);
    TestTrue(TEXT("Re-entry can retry travel"),Portal.ShouldAttempt(true,true,false));
    SwingGate G; bool Started=false;
    TestFalse(TEXT("Tracking acquisition cannot hit"),G.Sample(500,1,120,true,Started));
    G.Sample(0,1,120,true,Started);
    TestTrue(TEXT("Swing after rest can hit"),G.Sample(300,1,120,true,Started));
    G.MarkHit();
    TestFalse(TEXT("Same swing cannot hit again"),G.Sample(300,1,120,true,Started));
    return true;
}
#endif
