#pragma once

namespace Homestead
{
inline constexpr int SalvageScrap = 3;
inline constexpr int RecipeScrap = 3;
inline constexpr int Healing = 35;

struct Progress
{
    bool EnemyDefeated = false;
    bool LootTaken = false;
    bool Powered = false;
    bool Assigned = false;
    bool UsedHealing = false;
    int Part = 0;
    int StoredPart = 0;
    int Scrap = 0;
    int StoredScrap = 0;
    int HealingItems = 0;

    bool TakeLoot()
    {
        if (!EnemyDefeated || LootTaken) return false;
        LootTaken = true;
        Part = 1;
        Scrap += SalvageScrap;
        return true;
    }

    bool Store()
    {
        if (!Part && !Scrap) return false;
        StoredPart += Part;
        StoredScrap += Scrap;
        Part = Scrap = 0;
        return true;
    }

    bool Repair()
    {
        if (Powered || StoredPart < 1) return false;
        --StoredPart;
        Powered = true;
        return true;
    }

    bool Assign()
    {
        if (!Powered || Assigned) return false;
        Assigned = true;
        return true;
    }

    bool Craft()
    {
        if (!Powered || !Assigned || StoredScrap < RecipeScrap) return false;
        StoredScrap -= RecipeScrap;
        ++HealingItems;
        return true;
    }

    bool UseHealing(int& Health)
    {
        if (!HealingItems || Health <= 0 || Health >= 100) return false;
        --HealingItems;
        Health = Health + Healing > 100 ? 100 : Health + Healing;
        UsedHealing = true;
        return true;
    }
};
}
