#pragma once
#include <cmath>

namespace Ring
{
enum Move { Idle, Jab, Cross, Palm, Kick, Lift, Rush, Toss, Finish, Slip, Stagger };
enum Input { Empty, Light, Heavy, Grab, Evade };
enum Direction { Neutral, Forward, Back, Left, Right };

struct FrameData
{
    const char* label;
    double impact, chain, duration;
    int damage;
    double reach, stun;
};

inline FrameData Data(Move m)
{
    static constexpr FrameData moves[] = {
        {"Ready",0,0,0,0,0,0},
        {"Jab",.12,.23,.44,5,151,.29},
        {"Cross",.13,.25,.46,6,155,.32},
        {"Palm",.17,.55,.55,10,156,.31},
        {"Hook kick",.32,.70,.70,15,181,.38},
        {"Launcher",.27,.39,.65,9,148,.76},
        {"Flurry",.18,.72,.72,4,159,.20},
        {"Throw",.23,.69,.69,13,170,.40},
        {"Finish",.22,.72,.72,20,170,.45},
        {"Dodge",0,.41,.41,0,0,0},
        {"Stunned",0,0,0,0,0,0}
    };
    return moves[m];
}

struct State
{
    int hp=100, pulse=0, juggles=0;
    Move move=Idle;
    Input queued=Empty;
    Direction dir=Neutral, active=Neutral;
    double age=0, ttl=0, air=0, lock=0;
    bool guard=false;

    void Queue(Input key, Direction direction)
    {
        if (!hp || (queued>=Grab && queued>key)) return;
        queued=key;
        dir=direction;
        ttl=.18;
    }

    void Advance(double dt)
    {
        age+=dt;
        ttl-=dt;
        if (ttl<0) queued=Empty;
        if (air>0) air-=dt;
        if (move!=Idle && age >= (move==Stagger ? lock : Data(move).duration))
            move=Idle;
    }

    bool Start(const State& rival,double distance,double dot)
    {
        if (!hp || !rival.hp || queued==Empty || move==Stagger || move==Slip) return false;
        const auto frame=Data(move);
        const bool cancel=queued==Evade && age>=frame.impact+.06;
        if (move!=Idle && age<frame.chain && !cancel) return false;
        if (queued==Grab && (distance>170 || rival.air>0)) return false;
        Move next=Slip;
        if (queued==Grab)
            next=rival.hp<=20 && dot>=.819152 ? Finish : Toss;
        if (queued==Light)
            next=move==Jab ? Cross : move==Cross ? Palm : Jab;
        if (queued==Heavy)
            next=dir==Back ? Lift : dir==Forward || move==Cross ? Rush : Kick;
        move=next;
        active=dir;
        queued=Empty;
        age=0;
        pulse=0;
        return true;
    }

    // One attempt per impact, including misses. Return 1 for guard, 2 for damage.
    int Strike(State& rival,double distance,double dot)
    {
        const auto frame=Data(move);
        if (!hp || !rival.hp || !frame.damage || pulse>=(move==Rush?3:1)
            || age<frame.impact+.115*pulse) return 0;
        ++pulse;
        const bool grab=move==Finish || move==Toss;
        if (distance>frame.reach || dot<(grab?.819152:.42)
            || (rival.move==Slip && rival.age<.25)
            || (grab && rival.air>0) || (move==Finish && rival.hp>20)) return 0;
        if (!grab && rival.guard && rival.move==Idle) return 1;
        if (rival.air>0 && rival.juggles>=3) return 0;
        rival.hp=rival.hp>frame.damage ? rival.hp-frame.damage : 0;
        rival.move=Stagger;
        rival.age=0;
        rival.lock=frame.stun;
        if (rival.air>0)
        {
            ++rival.juggles;
            rival.air=rival.juggles==3 ? .18 : .41;
        }
        else if (move==Lift)
        {
            rival.air=.76;
            rival.juggles=0;
        }
        if (rival.air>rival.lock) rival.lock=rival.air;
        return 2;
    }
};
}
