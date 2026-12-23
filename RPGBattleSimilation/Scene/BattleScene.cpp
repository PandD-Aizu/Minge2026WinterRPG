#include "BattleScene.hpp"

namespace battle
{
void BattleScene::update()
{
	drawField();
	if (game.phase == Phase::End)
	{
		if (SimpleGUI::Button(U"もう一度戦う",{390,537},180)) { game = Battle{}; depth = 1; menus = {}; }
	}
	else if (game.phase == Phase::Resolve)
	{
		if (SimpleGUI::Button(U"次へ",{390,537},180) || KeySpace.down())
		{ game.step(); elapsed = 0; }
	}
	else if (game.phase == Phase::Timing) timing();
	else commands();
}

void BattleScene::drawField() const
{
	//font(U"第 {} ターン"_fmt(game.round)).draw(20,24,16);
	font(game.log).draw(18,Rect{170,8,766,64});
	for (int i = Battle::party; i < static_cast<int>(game.units.size()); ++i)
	{
		const auto& u = game.units[i];
		if (!u.alive()) continue;
		const double x = (i - Battle::party + 0.5) * 960 / (game.units.size()-Battle::party);
		(i == Battle::party ? bat : slime).resized(100).drawAt(x,125);
		font(u.name).drawAt(22,x,205);
		font(U"HP {} / {}"_fmt(u.hp,u.maxHP)).drawAt(18,x,235);
	}
	for (int i = 0; i < columns; ++i)
	{
		const int x = columnX(i);
		const Rect card{x,270,216,140};
		if (i >= Battle::party)
		{
			card.rounded(8).drawFrame(1,ColorF{0.19,0.19,0.27});
			continue;
		}
		const auto& u = game.units[i];
		const bool active = game.phase == Phase::Plan && game.planner == i;
		card.rounded(8).draw(ColorF{0.16,0.16,0.24});
		if (active) card.rounded(8).drawFrame(2,Palette::Gold);
		font(u.name).draw(20,x+14,279,active ? Palette::Gold : Palette::White);
		font(U"HP  {} / {}"_fmt(u.hp,u.maxHP)).draw(18,x+14,315);
		font(U"MP  {} / {}"_fmt(u.mp,u.maxMP)).draw(18,x+14,345);
		font(u.alive() ? statusNames[static_cast<int>(u.status)] : U"戦闘不能").draw(16,x+14,376,Palette::Orange);
	}
}
}
