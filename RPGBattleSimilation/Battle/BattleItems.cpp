#include "Battle.hpp"

namespace battle
{
void Battle::useItem(Action a)
{
	auto& t = units[a.target];
	if (!stock[a.item] || t.alive() == (a.item == Revive)) { log += U"アイテムを使えなかった。"; return; }
	--stock[a.item];
	switch (a.item)
	{
	case Potion: t.hp = Min(t.maxHP,t.hp+30); break;
	case Ether: t.mp = Min(t.maxMP,t.mp+8); break;
	case Ward: t.ward = true; break;
	case Tonic: t.attackMod = 4; break;
	case Weaken: t.attackMod = -4; break;
	case Fortify: t.defenseMod = 4; break;
	case Expose: t.defenseMod = -4; break;
	case Haste: t.speedMod = 5; break;
	case Slow: t.speedMod = -5; break;
	case Cure: t.status = Status::Normal; t.duration = 0; break;
	case Revive: t.hp = t.maxHP/2; t.status = Status::Normal; t.duration = 0; break;
	}
	log += t.name + U"に" + itemNames[a.item] + U"を使用。";
}
}
