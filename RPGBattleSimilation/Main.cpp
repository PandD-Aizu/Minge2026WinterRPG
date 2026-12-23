#include "stdafx.h"
#include "Scene/BattleScene.hpp"

void Main()
{
	Window::Resize(960, 700);
	Scene::SetBackground(ColorF{0.08,0.07,0.14});
	battle::BattleScene scene;
	while (System::Update())
	{
		scene.update();
	}
}
