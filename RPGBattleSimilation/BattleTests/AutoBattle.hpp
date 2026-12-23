#pragma once
#include "../Battle/Battle.hpp"

namespace battle::tests
{
enum class Strategy { Attack, Combo, Escape };

inline void runBattle(Battle& game, Strategy strategy, double comboScore, int maxRounds)
{
	while (game.phase != Phase::End)
	{
		if (game.round > maxRounds) throw std::runtime_error("Turn limit exceeded");
		switch (game.phase)
		{
		case Phase::Plan:
		{
			Move move = Move::Attack;
			if (strategy == Strategy::Escape) move = Move::Escape;
			if (strategy == Strategy::Combo && game.planner == 0 &&
				game.units[0].canCombo() && game.units[1].canCombo()) move = Move::Combo;
			game.commit({game.planner, move, game.living(false).front()});
			break;
		}
		case Phase::Timing: game.finishCombo(comboScore); break;
		case Phase::Resolve: game.step(); break;
		default: throw std::logic_error("Unexpected battle phase");
		}
	}
}
}
