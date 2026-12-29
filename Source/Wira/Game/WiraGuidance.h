#pragma once

#include "Game/WiraPuzzleRules.h"
#include <cmath>
#include <string>

namespace WiraGuidance
{
using Board = WiraPuzzleRules::State;

inline int CountBits(unsigned Bits)
{
    int Count = 0;
    for (; Bits; Bits &= Bits - 1) ++Count;
    return Count;
}

// Find the smallest set of cross toggles that restores the firewall.
inline unsigned FirewallMoves(unsigned BoardBits)
{
    unsigned BestMask = 511;
    for (unsigned Mask = 0; Mask < 512; ++Mask)
    {
        if (CountBits(Mask) >= CountBits(BestMask)) continue;
        unsigned Result = BoardBits;
        for (int Index = 0; Index < 9; ++Index)
            if (Mask & (1u << Index)) Result ^= WiraCodexRules::ToggleMask(Index);
        if (Result == 511) BestMask = Mask;
    }
    return BestMask;
}

// Return one safe direction from the current crane cell to the cargo or dock.
inline int CraneStep(const Board& State, int& Distance)
{
    const auto& Crane = State.Industrial;
    const int Goal = Crane.Carrying ? 0 : 15;
    int Queue[16] = { Crane.CraneCell };
    int Distances[16] = {};
    int FirstMove[16] = {};
    int End = 1;
    Distances[Crane.CraneCell] = 1;

    for (int Head = 0; Head < End; ++Head)
    {
        const int Cell = Queue[Head];
        if (Cell == Goal)
        {
            Distance = Distances[Cell] - 1;
            return Distance == 0 ? 4 : FirstMove[Cell];
        }
        for (int Direction = 0; Direction < 4; ++Direction)
        {
            auto Trial = Crane;
            Trial.CraneCell = Cell;
            Trial.Press(5, Direction);
            const int Next = Trial.CraneCell;
            if (!Distances[Next])
            {
                Distances[Next] = Distances[Cell] + 1;
                FirstMove[Next] = Cell == Queue[0] ? Direction : FirstMove[Cell];
                Queue[End++] = Next;
            }
        }
    }
    Distance = 16;
    return 5;
}

struct Advice
{
    int Score = 0;
    std::string Goal;
    std::string Tip;
    std::string Step;
};

inline std::string Mechanic(int Kind)
{
    switch (Kind)
    {
    case 0: return "Read three wall signs with LMB or E, then set the matching digits in the same order and confirm.";
    case 1: return "Rotate a tile with LMB or E. Neighboring edges must face each other to carry power from IN to OUT.";
    case 2: return "Select two rows with LMB or E to swap them. Put the earliest event at the top and latest at the bottom.";
    case 3: return "Each valve affects two gauges: A affects gauges A and C, B affects A and B, C affects B and C.";
    case 4: return "Use LMB or E on each unlocked channel when its marker reaches READY near the middle of its cycle.";
    case 5: return "Use the direction buttons to move the hook. Lift cargo at CORE, then drop it at DOCK.";
    case 6: return "A node press flips that node and its up, down, left and right neighbors. Switch every node ON.";
    case 7: return "Watch all five flashes, wait for YOUR TURN, then repeat them. PLAY SIGNAL shows the sequence again.";
    case 8: return "Keep only records that are SIGNED, have matching codes, and are marked CLEAN; LMB or E toggles a row.";
    default: return "Use LMB or E on the panel buttons and check the feedback after each action.";
    }
}

inline Advice Read(int Kind, const Board& State)
{
    using std::to_string;
    const auto& Codex = State.Codex;
    const auto& Industrial = State.Industrial;
    if (State.Solved)
        return {100, "VERIFIED  /  Collect your reward beside the city entrance.", "", ""};
    if (State.AnswerCorrect(Kind))
        return {90, Kind == 8 ? "Selection complete. Use LMB or E on VERIFY." : "Ready. Use LMB or E on CONFIRM.",
            "Look below the rows.", "Aim at the bottom button and use LMB or E."};

    if (Kind == 0)
    {
        const int ClueCount = CountBits(State.Clues);
        if (ClueCount < 3)
        {
            const char* Name = !(State.Clues & 1) ? "STALL" : !(State.Clues & 2) ? "STAFF" : "CRATES";
            return {ClueCount, "Clues " + to_string(ClueCount) + "/3  |  Read the three signs, then return to the code panel.",
                "Look around the walls, including behind you. Each different sign is saved once.",
                std::string("Find the ") + Name + " sign. Aim at the writing and use LMB or E."};
        }
        int Correct = 0;
        int Next = -1;
        const auto& Code = State.Target;
        const char* Names[] = {"STALL", "STAFF", "CRATES"};
        for (int Index = 0; Index < 3; ++Index)
            if (State.Digits[Index] == Code[Index]) ++Correct;
            else if (Next < 0) Next = Index;
        return {3 + Correct, "Clues 3/3  |  Match the three digits to your notes, then CONFIRM.",
            "LMB or E adds one to the aimed digit. After 9 it returns to 0.",
            std::string("Set ") + Names[Next] + " to " + to_string(Code[Next]) + " with LMB or E."};
    }
    if (Kind == 1)
    {
        const int Route[] = {0, 1, 2, 5, 8};
        const int Target[] = {10, 10, 12, 5, 3};
        int Connected = 0;
        while (Connected < 5 && State.Tiles[Route[Connected]] == Target[Connected]) ++Connected;
        const char* Steps[] = {"Rotate IN until its line runs left to right.", "Make the top middle tile horizontal.",
            "Connect left to down at the top right.", "Make the middle right tile vertical.",
            "Connect up to right at OUT.", "Check the OUT port."};
        return {Connected, "Power " + to_string(CountBits(WiraPuzzleRules::Powered(State.Tiles))) + "/5  |  Link IN to OUT.",
            "Follow the top row, then turn down the right edge. Both ends of each connection must meet.", Steps[Connected]};
    }
    if (Kind == 2)
    {
        int InOrder = 0;
        while (InOrder < 4 && State.Records[InOrder] == InOrder) ++InOrder;
        int Row = 0;
        while (Row < 4 && State.Records[Row] != InOrder) ++Row;
        const int Selected = State.Selected;
        return {InOrder, "In order from top " + to_string(InOrder) + "/4  |  Sort earliest to latest, then CONFIRM.",
            Selected < 0 ? "Use LMB or E on one row, then another to swap them." : "Use LMB or E on a second row to swap. Reselect the first row to cancel.",
            Selected < 0 ? "Select row " + to_string(InOrder + 1) + ", then row " + to_string(Row + 1) + "." :
                (Selected == InOrder || Selected == Row ? "Swap with row " + to_string((Selected == InOrder ? Row : InOrder) + 1) + "." : "Select the same row again to cancel.")};
    }
    if (Kind == 3)
    {
        int DistanceFromTarget = 0;
        int NextValve = -1;
        for (int Index = 0; Index < 3; ++Index)
        {
            DistanceFromTarget += std::abs(Industrial.Valves[Index] - 2);
            if (NextValve < 0 && Industrial.Valves[Index] != 2) NextValve = Index;
        }
        const auto Pressures = Industrial.Pressures();
        return {6 - DistanceFromTarget, "Gauges " + to_string(Pressures[0]) + " / " + to_string(Pressures[1]) + " / " + to_string(Pressures[2]) + "  |  Reach all three target ranges.",
            "Read the pressure targets beside the gauges. A valve changes two linked gauges, so check both after each move.",
            std::string("Valve ") + char('A' + NextValve) + (Industrial.Valves[NextValve] < 2 ? " : press +" : " : press -") + " until it reads 2/4."};
    }
    if (Kind == 4)
    {
        const int Locked = Industrial.Locked[0] + Industrial.Locked[1] + Industrial.Locked[2];
        const char Channel = !Industrial.Locked[0] ? 'A' : !Industrial.Locked[1] ? 'B' : 'C';
        return {Locked, "Locked " + to_string(Locked) + "/3  |  Lock each channel when it says READY.",
            "Keep aiming at one unlocked channel. A miss resets only that channel; other locks stay saved.",
            std::string("Aim at channel ") + Channel + " and use LMB or E when its marker is near 50%."};
    }
    if (Kind == 5)
    {
        int Distance = 0;
        const int Move = CraneStep(State, Distance);
        const char* Names[] = {"UP", "RIGHT", "DOWN", "LEFT", "LIFT / DROP", "RESET"};
        return {(Industrial.Carrying ? 40 : 20) - Distance,
            Industrial.Carrying ? "Take HC to the top left DOCK and DROP." : "Move H to the bottom right CORE and LIFT.",
            "Use LMB or E on the direction buttons. Avoid X. HC means the hook is loaded.",
            std::string("Next button: ") + Names[Move] + "."};
    }
    if (Kind == 6)
    {
        const unsigned Moves = FirewallMoves(Codex.Firewall);
        int Node = 0;
        while (Node < 9 && !(Moves & (1u << Node))) ++Node;
        return {9 - CountBits(Moves), "Online " + to_string(CountBits(Codex.Firewall)) + "/9  |  Switch every node ON.",
            "LMB or E flips a cross, including its center. Press the same node again to undo that cross.",
            "Press node " + to_string(Node + 1) + " once. A correct move can turn some lights off."};
    }
    if (Kind == 7)
    {
        if (Codex.Playing)
            return {1, "WATCH  |  Memorize five flashes. Wait for YOUR TURN.", "Watch the letters; input is disabled during playback.", "Wait until playback ends."};
        if (!Codex.HasSeen)
            return {0, "Use LMB or E on PLAY SIGNAL to start.", "Look below the four letters.", "Aim at PLAY SIGNAL and use LMB or E."};
        return {2 + Codex.Matched, "YOUR TURN  " + to_string(Codex.Matched) + "/5  |  Repeat the signals in order.",
            "Use REPLAY to watch again. A wrong letter restarts your input at the first signal.",
            std::string("Next letter: ") + char('A' + WiraCodexRules::Sequence()[Codex.Matched]) + "."};
    }

    const unsigned Difference = Codex.SelectedRecords ^ WiraCodexRules::ValidRecords();
    int Row = 0;
    while (Row < 6 && !(Difference & (1u << Row))) ++Row;
    return {6 - CountBits(Difference), "Selected " + to_string(CountBits(Codex.SelectedRecords)) + "  |  Keep valid records, then VERIFY.",
        "Require SIGNED, matching numbers and CLEAN. Use LMB or E again to remove a row.",
        std::string(Codex.SelectedRecords & (1u << Row) ? "Remove row " : "Select row ") + char('A' + Row) + "."};
}

inline std::string AdditionalHelp(int Kind, const Board& State)
{
    using std::to_string;
    if (Kind == 0)
        return State.Clues == 7 ? "Work from the first digit that does not match your notes; the code panel keeps each change." :
            "The clue labels are STALL, STAFF and CRATES. Read each different sign once; the HUD points to the next unread sign.";
    if (Kind == 1) return "Start at the powered IN tile and follow the connected route. An edge only carries power when the next tile has the opposite edge.";
    if (Kind == 2) return "Fix the first mismatched row from the top. Swapping that row with the row holding its record is a safe next move.";
    if (Kind == 3) return "Gauge formulas are A: 20+15A+5B, B: 15+10B+10C, C: 10+5A+15C. A change can help one gauge while moving another.";
    if (Kind == 4) return "The channel marker cycles continuously. Aim at an unlocked channel and press only when its indicator reads READY.";
    if (Kind == 5)
    {
        int Distance = 0;
        CraneStep(State, Distance);
        return std::string("There is a safe route of ") + to_string(Distance) + (Distance == 1 ? " move to the current target. Follow the NEXT button." : " moves to the current target. Follow the NEXT button.");
    }
    if (Kind == 6) return "Each press changes a plus-shaped group. The recommended node is part of a shortest remaining set of switches.";
    if (Kind == 7) return State.Codex.Playing ? "Wait for the final flash and the YOUR TURN message before entering any letters." : "Replay is always available. If an input is wrong, start again from the first letter or watch the sequence again.";
    return "A valid record must pass all three checks: signed, expected code equals actual code, and untampered (CLEAN). Review one row at a time.";
}

struct Clock
{
    int Best = -1;
    float Idle = 0.f;

    void Advance(int Score, float Seconds)
    {
        if (Score > Best)
        {
            Best = Score;
            Idle = 0.f;
        }
        else if (std::isfinite(Seconds) && Seconds > 0.f)
        {
            Idle += Seconds;
        }
    }

    void Help()
    {
        Idle = Idle < 15.f ? 15.f : Idle < 35.f ? 35.f : 60.f;
    }

    int Tier() const
    {
        return Idle >= 60.f ? 3 : Idle >= 35.f ? 2 : Idle >= 15.f ? 1 : 0;
    }
};
}
