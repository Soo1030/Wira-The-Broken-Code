#include "Game/WiraGuidance.h"
#include <cassert>
#include <cstdio>
#include <set>

int main()
{
    using namespace WiraPuzzleRules;
    for (int last = 99; last <= 999; ++last)
    {
        std::set<int> values;
        for (int draw = 0; draw < (last == 99 ? 900 : 899); ++draw)
        {
            int code = CodeFromDraw(draw, last);
            assert(code >= 100 && code <= 999 && last != code);
            assert(values.insert(code).second);
            if (last != 99) continue;
            State panel;
            assert(!panel.SetAccessCode(99) && !panel.SetAccessCode(1000));
            assert(panel.SetAccessCode(code));
            auto target = panel.Target;
            State hintBoard = panel;
            hintBoard.ReadClue(2);
            hintBoard.ReadClue(0);
            assert(!hintBoard.AnswerCorrect(0));
            hintBoard.Digits = target;
            assert(!hintBoard.Submit(0,true,true));
            hintBoard.ReadClue(1);
            for(int slot = 0; slot != 3; ++slot)
            {
                hintBoard.Digits = target;
                hintBoard.Press(0,slot);
                const std::string hint = WiraGuidance::Read(0,hintBoard).Step;
                assert(hint.find(" to "+std::to_string(target[slot])+" with LMB or E.")!=std::string::npos);
                assert(hintBoard.Target==target && !hintBoard.AnswerCorrect(0));
            }
            assert(target[0] * 100 + target[1] * 10 + target[2] == code);
            for (int i : {2, 1, 0}) {
                assert(panel.ReadClue(i));
                assert(!panel.Submit(0, true, true));
                assert(!panel.SetAccessCode(317));
                for (int j = 0; j < target[i]; ++j) assert(panel.Press(0, i));
            }
            assert(panel.Target == target && panel.AnswerCorrect(0));
            assert(!panel.Submit(0, false, true) && !panel.Submit(0, true, false));
            assert(panel.Submit(0, true, true) && !panel.Submit(0, true, true));
        }
    }
    std::puts("PASS market: 900 codes, 2700 hint corrections, all previous-code exclusions, sign order, attempts and single unlock");
}
