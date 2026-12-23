#pragma once
#include "BattleSetup.hpp"

namespace battle
{
struct Battle
{
	static constexpr int party = BattleSetup::partySize;
	using ChooseInteger = std::function<int(int, int)>;
	explicit Battle(const BattleSetup& setup = standardBattle(),
		ChooseInteger chooseInteger = [](int low, int high) { return Random(low, high); });
	enum class Outcome { Ongoing, Victory, Defeat, Escaped };
	Outcome outcome = Outcome::Ongoing;
	// 通常プレイでは Siv3D の乱数を使い、テストでは判定結果を指定できる。
	std::function<bool(double)> roll = [](double probability) { return RandomBool(probability); };
	ChooseInteger choose;
	int chooseTarget(const Array<int>& candidates) const
	{
		return candidates[choose(0, static_cast<int>(candidates.size()) - 1)];
	}
	Array<Unit> units;
	std::array<int, Count> stock;
	Array<Action> queue;
	Phase phase = Phase::Plan;
	int round = 1, planner = 0, failures = 0;
	size_t cursor = 0;
	String log = U"敵が現れた！";
	Array<int> living(bool allies) const;
	void checkEnd();
	void advancePlanner();
	void commit(Action a);
	void endRound();
	void hit(int target, int power);
	void finishCombo(double score);
	void useItem(Action a);
	void step();
};
}
