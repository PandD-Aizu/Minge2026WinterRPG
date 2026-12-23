#include "../Battle/Battle.hpp"
#include <CppUnitTest.h>
#include "AutoBattle.hpp"

namespace battle::tests
{
using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

// ターゲットは先頭、確率判定は失敗で固定する。
Battle encounter()
{
	BattleSetup setup;
	setup.allies = {{
		{U"味方A", 76,76,16,16,18,7,12,4},
		{U"味方B", 84,84,16,16,16,9,8,4}
	}};
	setup.enemies = {
		{U"敵A", 44,44,0,0,14,4,15,3},
		{U"敵B", 60,60,0,0,16,6,7,4}
	};
	setup.stock[Revive] = 1;
	Battle game(setup);
	game.choose = [](int low, int) { return low; };
	game.roll = [](double) { return false; };
	return game;
}

TEST_CLASS(BattleRules)
{
public:
	TEST_METHOD(ParalyzedPartnerCancelsReservedCombo)
	{
		auto game = encounter();
		game.units[0].speed = 20;
		const int targetHP = game.units[3].hp;
		const int casterMP = game.units[0].mp;
		const int partnerMP = game.units[1].mp;
		game.commit({0, Move::Combo, 3});
		Assert::IsTrue(game.phase == Phase::Resolve);
		Assert::IsTrue(game.queue.size() == 3 && game.queue.front().move == Move::Combo);
		for (const auto& action : game.queue) Assert::IsTrue(action.actor != 1);
		game.units[1].status = Status::Paralysis;
		game.step();
		Assert::IsTrue(game.phase == Phase::Resolve && game.cursor == 1);
		Assert::AreEqual(targetHP, game.units[3].hp);
		Assert::AreEqual(casterMP, game.units[0].mp);
		Assert::AreEqual(partnerMP, game.units[1].mp);
	}

	TEST_METHOD(SpeedOrdersBothTeams)
	{
		auto game = encounter();
		game.units[3].speedMod = 6;
		game.commit({0, Move::Guard});
		game.commit({1, Move::Guard});
		Assert::IsTrue(game.queue.size() == 4);
		const int expected[] = {2, 3, 0, 1};
		for (int i = 0; i < 4; ++i) Assert::AreEqual(expected[i], game.queue[i].actor);
	}

	TEST_METHOD(ReviveConsumesStockOnlyForFallenAlly)
	{
		for (bool fallen : {false, true})
		{
			auto game = encounter();
			game.units[0].speed = 20;
			const int stock = game.stock[Revive];
			if (fallen) game.units[1].hp = 0;
			game.commit({0, Move::Item, 1, Revive});
			if (!fallen) game.commit({1, Move::Guard});
			game.step();
			Assert::AreEqual(stock - static_cast<int>(fallen), game.stock[Revive]);
			Assert::AreEqual(game.units[1].maxHP / (fallen ? 2 : 1), game.units[1].hp);
		}
	}

	TEST_METHOD(ComboDamageAtMinimumAndMaximumScore)
	{
		for (int score : {0, 1})
		{
			auto game = encounter();
			game.units[0].speed = 20;
			game.commit({0, Move::Combo, 3});
			game.step();
			Assert::IsTrue(game.phase == Phase::Timing);
			game.finishCombo(score);
			Assert::AreEqual(score ? 15 : 32, game.units[3].hp);
			Assert::AreEqual(12, game.units[0].mp);
			Assert::AreEqual(12, game.units[1].mp);
			Assert::IsTrue(game.phase == Phase::Resolve);
		}
	}

	TEST_METHOD(EscapeChanceIncreasesAfterFailure)
	{
		auto game = encounter();
		game.units[0].speed = 20;
		double chance = 0;
		game.roll = [&](double probability) { chance = probability; return probability > 0.5; };
		auto attempt = [&] {
			game.commit({0, Move::Escape});
			game.commit({1, Move::Guard});
			game.step();
		};
		attempt();
		Assert::AreEqual(0.45, chance, 0.0001);
		Assert::AreEqual(1, game.failures);
		while (game.phase == Phase::Resolve) game.step();
		attempt();
		Assert::AreEqual(0.65, chance, 0.0001);
		Assert::IsTrue(game.phase == Phase::End);
	}

	TEST_METHOD(BlindAttackCanHitOrMiss)
	{
		for (bool miss : {false, true})
		{
			auto game = encounter();
			game.units[0].status = Status::Blind;
			game.units[0].speed = 20;
			game.roll = [miss](double p) { Assert::AreEqual(0.5, p); return miss; };
			game.commit({0, Move::Attack, 2});
			game.commit({1, Move::Guard});
			game.step();
			Assert::AreEqual(miss ? 44 : 30, game.units[2].hp);
		}
	}

	TEST_METHOD(EnemyCanApplyOrSkipStatus)
	{
		for (bool apply : {false, true})
		{
			auto game = encounter();
			game.roll = [apply](double p) { Assert::AreEqual(0.3, p); return apply; };
			game.commit({0, Move::Guard});
			game.commit({1, Move::Guard});
			game.step();
			Assert::IsTrue(game.units[0].status == (apply ? Status::Poison : Status::Normal));
			Assert::AreEqual(apply ? 3 : 0, game.units[0].duration);
		}
	}

	TEST_METHOD(AutomaticBattleReachesVictory)
	{
		auto game = encounter();
		runBattle(game, Strategy::Attack, 0.0, 200);
		Assert::IsTrue(game.outcome == Battle::Outcome::Victory && game.round > 1);
	}
};
}
