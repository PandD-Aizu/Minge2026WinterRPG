#include "BattleScene.hpp"

namespace battle
{
void BattleScene::choose(int column, int value)
{
	auto& current = menus[column];
	current.selected = value;
	depth = column + 1;
	auto open = [&](Menu next)
	{
		if (depth < columns) menus[depth++] = {next};
	};
	switch (current.type)
	{
	case Menu::Commands:
		pending = {game.planner, static_cast<Move>(value)};
		if (pending.move == Move::Item) { open(Menu::Items); return; }
		if (pending.move == Move::Attack || pending.move == Move::Combo)
		{ open(Menu::Targets); return; }
		break;
	case Menu::Items:
		pending.item = value;
		open(Menu::Targets);
		return;
	case Menu::Targets:
		pending.target = value;
		break;
	}
	game.commit(pending);
	depth = 1;
	menus[0] = {};
}

void BattleScene::commands()
{
	static const Array<String> labels{U"通常攻撃",U"合体攻撃",U"アイテム",U"防御",U"逃走"};
	constexpr int rows = 5;
	struct Option { String label; int value; bool enabled; };
	if (depth > 1 && (MouseR.down() || KeyBackspace.down())) --depth;

	for (int col = 0; col < depth; ++col)
	{
		auto& panel = menus[col];
		const bool active = col == depth - 1;
		const int x = columnX(col);
		Array<Option> options;
		String title;
		if (panel.type == Menu::Commands)
		{
			title = U"行動";
			const bool combo = game.planner == 0 && game.units[0].canCombo() && game.units[1].canCombo();
			for (int i = 0; i < static_cast<int>(labels.size()); ++i)
				options.push_back({labels[i], i, static_cast<Move>(i) != Move::Combo || combo});
		}
		else if (panel.type == Menu::Items)
		{
			title = U"アイテム";
			auto available = game.stock;
			for (const auto& a : game.queue) if (a.move == Move::Item) --available[a.item];
			for (int i = 0; i < Count; ++i)
				options.push_back({U"{}  ×{}"_fmt(itemNames[i],available[i]), i, available[i] > 0});
		}
		else
		{
			const bool item = pending.move == Move::Item;
			const bool allies = item && pending.item != Weaken && pending.item != Expose && pending.item != Slow;
			title = allies ? U"味方を選択" : U"敵を選択";
			for (int i = 0; i < static_cast<int>(game.units.size()); ++i)
			{
				if ((i < Battle::party) != allies) continue;
				const auto& u = game.units[i];
				options.push_back({u.name, i, u.alive() != (item && pending.item == Revive)});
			}
		}

		const int pages = (static_cast<int>(options.size()) + rows - 1) / rows;
		Rect{x,426,216,258}.rounded(9).draw(ColorF{0.14,0.14,0.22});
		font(title).draw(17,x+12,432,active ? Palette::Gold : Palette::White);
		if (col > 0) font(U"▶").drawAt(14,x-8,553,Palette::Gold);
		auto button = [&](Rect box, const String& label, bool enabled, bool selected)
		{
			const bool hover = enabled && box.mouseOver();
			if (hover) Cursor::RequestStyle(CursorStyle::Hand);
			box.rounded(5).draw(selected ? ColorF{0.38,0.30,0.14} :
				hover ? ColorF{0.32,0.32,0.48} : ColorF{0.20,0.20,0.30});
			font(label).drawAt(17,box.center(),selected ? Palette::Gold :
				enabled ? Palette::White : Palette::Gray);
			return enabled && box.leftClicked();
		};
		if (pages > 1)
		{
			if (button({x+114,431,26,25},U"◀",active && panel.page > 0,false)) --panel.page;
			font(U"{}/{}"_fmt(panel.page+1,pages)).drawAt(15,x+161,443);
			if (button({x+182,431,26,25},U"▶",active && panel.page+1 < pages,false)) ++panel.page;
		}
		for (int row = 0; row < rows; ++row)
		{
			const int index = panel.page * rows + row;
			if (index >= static_cast<int>(options.size())) break;
			const auto& option = options[index];
			if (button({x+8,462+row*36,200,32},option.label,option.enabled,!active && panel.selected == option.value))
			{
				choose(col,option.value);
				return;
			}
		}
		if (active && col > 0 && button({x+8,646,200,30},U"戻る",true,false)) --depth;
	}
}
}
