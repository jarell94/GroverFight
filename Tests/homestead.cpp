#include "../Source/GroverFight/HomesteadProgress.h"
#include <cassert>

int main()
{
    Homestead::Progress progress;
    assert(!progress.TakeLoot());
    assert(!progress.Repair());
    assert(!progress.Assign());
    assert(!progress.Craft());
    assert(!progress.Store());

    progress.EnemyDefeated = true;
    assert(progress.TakeLoot());
    assert(progress.Part == 1 && progress.Scrap == 3);
    assert(!progress.TakeLoot());
    assert(!progress.Repair());
    assert(progress.Store());
    assert(!progress.Store());
    assert(progress.Part == 0 && progress.Scrap == 0);
    assert(progress.StoredPart == 1 && progress.StoredScrap == 3);

    assert(progress.Repair() && !progress.Repair());
    assert(progress.Powered && progress.StoredPart == 0);
    assert(!progress.Craft());
    assert(progress.Assign() && !progress.Assign());
    assert(progress.Craft() && !progress.Craft());
    assert(progress.StoredScrap == 0 && progress.HealingItems == 1);

    int health = 100;
    assert(!progress.UseHealing(health));
    health = 0;
    assert(!progress.UseHealing(health));
    assert(progress.HealingItems == 1);
    health = 80;
    assert(progress.UseHealing(health));
    assert(health == 100 && progress.UsedHealing);
    health = 40;
    assert(!progress.UseHealing(health) && health == 40);
}
