#include "Game/WiraGuidance.h"
#include <cassert>
#include <iostream>

int main()
{
    WiraGuidance::Clock Clock;
    Clock.Advance(0, 1.f);
    Clock.Advance(0, 14.f);
    assert(Clock.Tier() == 0);
    Clock.Advance(0, 1.f);
    assert(Clock.Tier() == 1);
    Clock.Advance(0, 20.f);
    assert(Clock.Tier() == 2);
    Clock.Advance(0, 25.f);
    assert(Clock.Tier() == 3);

    Clock.Help();
    assert(Clock.Tier() == 3);
    Clock.Advance(1, 1.f);
    assert(Clock.Tier() == 0);

    WiraGuidance::Clock ManualHelp;
    ManualHelp.Advance(0, 1.f);
    ManualHelp.Help();
    assert(ManualHelp.Tier() == 1);
    ManualHelp.Help();
    assert(ManualHelp.Tier() == 2);
    ManualHelp.Help();
    assert(ManualHelp.Tier() == 3);

    const WiraGuidance::Board State;
    for (int Kind = 0; Kind < 9; ++Kind)
    {
        assert(!WiraGuidance::Mechanic(Kind).empty());
        assert(!WiraGuidance::Read(Kind, State).Goal.empty());
        assert(!WiraGuidance::AdditionalHelp(Kind, State).empty());
    }

    for (int Carrying = 0; Carrying < 2; ++Carrying)
    {
        for (int Cell = 0; Cell < 16; ++Cell)
        {
            if (WiraIndustrialRules::State::Blocked(Cell)) continue;
            WiraGuidance::Board CraneState;
            CraneState.Industrial.Carrying = Carrying != 0;
            CraneState.Industrial.CraneCell = Cell;
            for (int Step = 0; Step < 20 && !CraneState.AnswerCorrect(5); ++Step)
            {
                const int PreviousScore = WiraGuidance::Read(5, CraneState).Score;
                int Distance = 0;
                const int Next = WiraGuidance::CraneStep(CraneState, Distance);
                assert(Distance < 16);
                assert(Next >= 0 && Next <= 4);
                CraneState.Press(5, Next);
                const int CurrentScore = WiraGuidance::Read(5, CraneState).Score;
                if (CurrentScore <= PreviousScore)
                {
                    std::cerr << "Crane advice failed to progress: carrying=" << Carrying
                        << " cell=" << Cell << " step=" << Step << " button=" << Next
                        << " distance=" << Distance << " score=" << PreviousScore
                        << " -> " << CurrentScore << '\n';
                    return 1;
                }
            }
            assert(CraneState.AnswerCorrect(5));
        }
    }

    std::cout << "PASS: hint tiers, manual escalation, all nine mechanics, and crane routes\n";
}
