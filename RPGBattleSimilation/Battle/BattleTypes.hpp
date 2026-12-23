#pragma once
#include <Siv3D.hpp>

namespace battle
{
enum class Status { Normal, Poison, Paralysis, Bleed, Blind, Confused, Frenzy };
enum class Move { Attack, Combo, Item, Guard, Escape };
enum class Phase { Plan, Resolve, Timing, End };
enum Item { Potion, Ether, Ward, Tonic, Weaken, Cure, Revive, Fortify, Expose, Haste, Slow, Count };
inline const Array<String> itemNames{ U"回復薬", U"魔力水", U"結界石", U"怪力薬", U"脱力粉", U"万能薬", U"蘇生薬", U"硬化薬", U"軟化粉", U"加速薬", U"減速粉" };
inline const Array<String> statusNames{ U"", U"毒", U"麻痺", U"出血", U"盲目", U"混乱", U"暴走" };
struct Unit
{
	String name;
	int hp, maxHP, mp, maxMP, atk, def, speed, level;
	Status status = Status::Normal;
	int duration = 0, attackMod = 0, defenseMod = 0, speedMod = 0;
	bool guard = false, ward = false;
	bool alive() const { return hp > 0; }
	bool canCombo() const { return alive() && mp >= 4 && (status == Status::Normal || status == Status::Poison || status == Status::Bleed); }
};
struct Action
{
	int actor;
	Move move;
	int target = 0, item = Potion;
};
}
