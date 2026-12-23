#include "BattleScene.hpp"

namespace battle
{
void BattleScene::timing()
{
	elapsed += Scene::DeltaTime();
	const double position = (1 - Math::Cos(elapsed * 4)) / 2;
	constexpr int cx = 480, cy = 555;
	font(U"合体攻撃　中央を狙って止めよう").drawAt(22,cx,cy-53);
	Rect{cx-200,cy-9,400,18}.draw(ColorF{0.35});
	Rect{cx-20,cy-9,40,18}.draw(Palette::Gold);
	Circle{cx-200+400*position,cy,8}.draw();
	if (SimpleGUI::Button(U"止める",{cx-80,cy+36},160) || KeySpace.down())
		game.finishCombo(1-Abs(2*position-1));
}
}
