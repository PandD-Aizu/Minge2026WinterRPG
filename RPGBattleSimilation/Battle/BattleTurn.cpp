#include "Battle.hpp"

namespace battle
{
Battle::Battle(const BattleSetup& setup, ChooseInteger chooseInteger)
	: choose(std::move(chooseInteger)), units(setup.allies.begin(), setup.allies.end()), stock(setup.stock)
{
	units.append(setup.enemies);
	checkEnd();
	if (phase == Phase::Plan) advancePlanner();
}

Array<int> Battle::living(bool allies) const
{
	Array<int> ids;
	for (int i = 0; i < static_cast<int>(units.size()); ++i)
		if ((i < party) == allies && units[i].alive()) ids << i;
	return ids;
}

void Battle::checkEnd()
{
	if (living(true).isEmpty() || living(false).isEmpty())
	{
		outcome = living(true).isEmpty() ? Outcome::Defeat : Outcome::Victory;
		log += outcome == Outcome::Defeat ? U"　敗北…" : U"　勝利！";
		phase = Phase::End;
	}
}

void Battle::advancePlanner()
{
	while (planner < party && (!units[planner].alive() || units[planner].status == Status::Paralysis)) ++planner;
	if (planner < party) return;
	for (int enemy : living(false)) queue << Action{enemy, Move::Attack, chooseTarget(living(true))};
	std::stable_sort(queue.begin(), queue.end(), [&](const Action& a, const Action& b) {
		const auto& x = units[a.actor]; const auto& y = units[b.actor];
		return x.speed + x.speedMod > y.speed + y.speedMod;
	});
	cursor = 0;
	phase = Phase::Resolve;
}

void Battle::commit(Action a)
{
	queue << a;
	planner += a.move == Move::Combo ? 2 : 1;
	advancePlanner();
}

void Battle::endRound()
{
	String effects;
	for (auto& u : units)
	{
		if (u.alive() && u.status == Status::Poison)
		{
			u.hp = Max(0, u.hp - 5);
			effects += u.name + U"に毒ダメージ。";
		}
		if (u.duration > 0 && --u.duration == 0) u.status = Status::Normal;
		u.guard = u.ward = false;
	}
	log = effects + U"ターン終了";
	checkEnd();
	if (phase == Phase::End) return;
	++round;
	queue.clear();
	planner = 0;
	phase = Phase::Plan;
	advancePlanner();
}
}
