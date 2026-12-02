#include "../Source/GroverFight/Rules.h"
#include <cassert>
using namespace Ring;

int main()
{
    State a,b;
    auto start=[&](Input key, Direction d=Neutral){
        a.Queue(key,d);
        return a.Start(b,120,1);
    };
    auto hit=[&](double dt){
        a.Advance(dt);
        b.Advance(dt);
        return a.Strike(b,120,1);
    };

    assert(start(Light));
    assert(hit(.13)==2 && b.hp==95);
    assert(hit(.01)==0);
    assert(!start(Light));
    assert(hit(.10)==0 && a.Start(b,120,1) && a.move==Cross);
    assert(hit(.26)==2 && start(Light) && a.move==Palm);
    assert(hit(.18)==2 && b.hp==79);

    a=b=State{};
    a.Queue(Evade,Left);
    a.Queue(Grab,Neutral);
    assert(a.queued==Evade);
    a.Advance(.181);
    assert(!a.Start(b,120,1));

    assert(start(Heavy,Back));
    assert(hit(.28)==2 && b.air>0);
    hit(.12);
    assert(start(Heavy,Forward));
    assert(hit(.19)==2 && hit(.12)==2 && hit(.12)==2);
    assert(hit(.02)==0 && b.juggles==3 && b.hp==79);

    a=b=State{};
    b.guard=true;
    assert(start(Light) && hit(.13)==1 && b.hp==100);
    hit(.06);
    assert(start(Evade) && a.move==Slip);
    a=b=State{};
    b.move=Slip;
    assert(start(Light) && hit(.13)==0);

    a=b=State{};
    b.hp=21;
    b.guard=true;
    assert(start(Grab) && a.move==Toss && hit(.24)==2);
    a=b=State{};
    b.air=.1;
    b.hp=20;
    assert(!start(Grab));
    a=b=State{};
    b.hp=20;
    a.Queue(Grab,Neutral);
    assert(!a.Start(b,171,1));
    assert(a.Start(b,170,1) && a.move==Finish);
    a.Advance(.23);
    assert(!a.Strike(b,170,.81) && b.hp==20);
    a=State{};
    assert(start(Grab) && hit(.23)==2 && b.hp==0);
    assert(!start(Light));
}
