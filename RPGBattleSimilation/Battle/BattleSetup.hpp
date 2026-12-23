#pragma once
#include "BattleTypes.hpp"

namespace battle
{
struct BattleSetup
{
	static constexpr int partySize = 2;
	std::array<Unit, partySize> allies{};
	Array<Unit> enemies;
	std::array<int, Count> stock{};
};

inline BattleSetup standardBattle()
{
	BattleSetup setup;
	setup.allies = {{
		{ U"吸血鬼ちゃん", 76,76,16,16,18,7,12,4 },
		{ U"ふくろう人間", 84,84,16,16,16,9,8,4 }
	}};
	setup.enemies = {
		{ U"コウモリ", 44,44,0,0,14,4,15,3 },
		{ U"スライム", 60,60,0,0,16,6,7,4 }
	};
	setup.stock = { 3,2,1,1,1,2,1,1,1,1,1 };
	return setup;
}
}
