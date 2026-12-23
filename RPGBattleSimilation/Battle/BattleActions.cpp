#include "Battle.hpp"

namespace battle
{
void Battle::hit(int target, int power)
{
	auto& t = units[target];
	int damage = Max(1, power - t.def - t.defenseMod);
	if (t.status == Status::Bleed) damage += (damage + 1) / 2;
	if (t.guard) damage = Max(1, damage / 2);
	if (t.ward) damage = 0;
	t.hp = Max(0, t.hp - damage);
	log += U"{}に{}ダメージ。"_fmt(t.name, damage);
}

void Battle::finishCombo(double score)
{
	const auto a = queue[cursor-1];
	units[0].mp -= 4;
	units[1].mp -= 4;
	log = U"合体攻撃！ ";
	hit(a.target, static_cast<int>((units[0].atk + units[0].attackMod + units[1].atk + units[1].attackMod) * (1.0 + Clamp(score, 0.0, 1.0) * 0.5)));
	phase = Phase::Resolve;
	checkEnd();
}

void Battle::step()
{
	if (cursor == queue.size()) { endRound(); return; }
	auto a = queue[cursor++];
	auto& u = units[a.actor];
	log = u.name + U"：";
	if (a.move == Move::Combo && !(u.canCombo() && units[1].canCombo())) { log += U"合体攻撃失敗。"; return; }
	if (!u.alive() || u.status == Status::Paralysis) { log += U"行動不能。"; return; }
	if (u.status == Status::Confused || u.status == Status::Frenzy)
	{
		a.move = Move::Attack;
		auto choices = living(true);
		choices.append(living(false));
		a.target = chooseTarget(choices);
	}
	switch (a.move)
	{
	case Move::Guard: u.guard = true; log += U"防御した。"; break;
	case Move::Escape:
	{
		int highest = 0;
		for (int id : living(false)) highest = Max(highest, units[id].level);
		if (roll(Clamp(0.45 + (u.level-highest)*0.1 + failures*0.2, 0.1, 1.0)))
		{ outcome = Outcome::Escaped; phase = Phase::End; log += U"逃走成功！"; }
		else { ++failures; log += U"逃走失敗。"; }
		break;
	}
	case Move::Item: useItem(a); break;
	case Move::Combo:
		if (units[a.target].alive()) phase = Phase::Timing;
		else log += U"対象がいない。";
		break;
	case Move::Attack:
		if (!units[a.target].alive()) { log += U"対象がいない。"; break; }
		if ((u.status == Status::Blind || u.status == Status::Frenzy) && roll(0.5)) { log += U"ミス！"; break; }
		hit(a.target, (u.atk + u.attackMod) * (u.status == Status::Frenzy ? 2 : 1));
		if (a.actor >= party && units[a.target].alive() && !units[a.target].ward && roll(0.3))
		{
			auto& t = units[a.target];
			t.status = static_cast<Status>(choose(1,6));
			t.duration = 3;
			log += statusNames[static_cast<int>(t.status)] + U"付与。";
		}
		break;
	}
	checkEnd();
}
}
