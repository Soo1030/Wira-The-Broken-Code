#include "Game/WiraMissionRules.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace WiraRules;
static int checks=0;
static void Check(bool Value,const char* Name)
{ ++checks; if(!Value) { std::cerr<<"FAIL: "<<Name<<'\n'; std::exit(1); } }
int main()
{
    Objectives O;
    Check(Evaluate(false,true,O)==Result::Playing,"startup does not auto-complete");
    Check(Evaluate(true,true,O)==Result::Playing,"empty map is not a victory");
    O.RequiredCodex=3; O.RegisteredEnemies=3;
    Check(Evaluate(true,true,O)==Result::Playing,"new mission stays active");
    O.CollectedCodex=3;
    Check(Evaluate(true,true,O)==Result::Playing,"all Codex without arrests is incomplete");
    O.ArrestedEnemies=3; O.CollectedCodex=2;
    Check(Evaluate(true,true,O)==Result::Playing,"all arrests with missing Codex is incomplete");
    O.CollectedCodex=3;
    Check(Evaluate(true,true,O)==Result::Complete,"both objective types complete in either order");
    Check(Evaluate(true,false,O)==Result::Failed,"death wins over simultaneous objective completion");
    O.PendingEncounters=1;
    Check(Evaluate(true,true,O)==Result::Playing,"reserved future wave blocks premature victory");
    O.RegisteredEnemies=5; O.PendingEncounters=0;
    Check(Evaluate(true,true,O)==Result::Playing,"newly spawned enemies must also be arrested");
    O.ArrestedEnemies=5; O.RequiresTerminal=true;
    Check(Evaluate(true,true,O)==Result::Playing,"opt-in terminal only");
    O.TerminalHacked=true;
    Check(Evaluate(true,true,O)==Result::Complete,"legacy terminal can complete optional objective");
    O=Objectives(); O.RequiresBoss=true; O.RegisteredEnemies=1; O.ArrestedEnemies=1;
    Check(Evaluate(true,true,O)==Result::Playing,"boss requirement cannot be satisfied by ordinary arrest");
    O.BossArrested=true;
    Check(Evaluate(true,true,O)==Result::Complete,"boss map needs no Codex");
    O.TutorialFinished=false;
    Check(Evaluate(true,true,O)==Result::Playing,"tutorial actions block early exit");
    float H=100;
    for(int i=0;i<10;++i) H=DamageHealth(H,10);
    Check(H==0,"ten gun hits reach zero, not a one-HP floor");
    Check(DamageHealth(100,-10)==100,"negative damage does not heal");
    Check(DamageHealth(100,std::numeric_limits<float>::quiet_NaN())==100,"NaN damage ignored");
    Check(DamageHealth(20,100)==0,"overkill clamps to zero");
    Check(!CanArrest(10,false,false),"live enemy cannot be arrested");
    Check(!CanArrest(0,false,false),"zero HP alone is not enough without downed state");
    Check(CanArrest(0,true,false),"downed enemy may be arrested");
    Check(!CanArrest(0,true,true),"duplicate arrest blocked");
    SwingGate G; bool Started=false;
    Check(!G.Sample(500,1,120,true,Started),"first tracked high speed is not a punch");
    Check(!G.Sample(0,1,120,true,Started),"resting hand arms without damage");
    Check(G.Sample(300,1,120,true,Started)&&Started,"new swing starts");
    G.MarkHit();
    for(int i=0;i<100;++i) Check(!G.Sample(300,1,120,true,Started),"held fast swing cannot damage repeatedly");
    G.Sample(0,1,120,true,Started);
    Check(G.Sample(300,1,120,true,Started),"next swing after recovery can hit");
    G.Sample(300,1,120,false,Started);
    Check(!G.Sample(300,1,120,true,Started),"tracking loss/recovery cannot fabricate a hit");
    G.Sample(0,0,120,true,Started);
    Check(!G.Sample(300,0,120,true,Started),"open hand cannot punch");
    for(int enemies=1;enemies<=25;++enemies)
      for(int arrested=0;arrested<=enemies;++arrested)
        for(int codex=0;codex<=3;++codex)
          for(int pending=0;pending<=2;++pending)
          {
            Objectives P;P.RequiredCodex=3;P.CollectedCodex=codex;P.RegisteredEnemies=enemies;P.ArrestedEnemies=arrested;P.PendingEncounters=pending;
            const bool Complete=Evaluate(true,true,P)==Result::Complete;
            Check(!Complete || (arrested==enemies && codex==3 && pending==0),"no incomplete objective combination wins");
          }
    std::cout<<"PASS: "<<checks<<" production-rule checks. Not an Unreal build or VR playtest.\n";
}
