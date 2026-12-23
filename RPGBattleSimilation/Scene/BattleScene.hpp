#pragma once
#include "../Battle/Battle.hpp"

namespace battle
{
class BattleScene
{
public:
	void update();

private:
	const Font font{FontMethod::MSDF, 32, Typeface::Bold};
	const Texture bat{U"🦇"_emoji}, slime{U"💧"_emoji};
	Battle game;
	enum class Menu { Commands, Items, Targets };
	static constexpr int columns = 4;
	static constexpr int columnX(int i) { return 24 + i * 232; }
	struct Panel { Menu type = Menu::Commands; int selected = -1; int page = 0; };
	std::array<Panel, columns> menus{};
	int depth = 1;
	Action pending{0, Move::Attack};
	double elapsed = 0;

	void drawField() const;
	void commands();
	void choose(int column, int value);
	void timing();
};
}

