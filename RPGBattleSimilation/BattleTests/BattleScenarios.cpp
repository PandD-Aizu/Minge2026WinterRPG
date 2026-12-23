#include "AutoBattle.hpp"
#include <CppUnitTest.h>
#include <filesystem>
#include <fstream>
#include <random>

// Siv3DのJSON実装がリンクするエントリポイント。テストはVSTestから起動する。
void Main() {}

namespace battle::tests
{
using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace
{
void require(bool valid, const String& message)
{
	if (!valid) throw std::runtime_error(message.toUTF8());
}

Unit readUnit(const JSON& data)
{
	Unit unit{};
	unit.name = data[U"name"].getString();
	auto integer = [&](StringView key) {
		require(data[key].isInteger(), U"整数が必要です: " + String(key));
		return data[key].get<int>();
	};
	unit.maxHP = integer(U"maxHP");
	unit.maxMP = integer(U"maxMP");
	unit.hp = data.hasElement(U"hp") ? integer(U"hp") : unit.maxHP;
	unit.mp = data.hasElement(U"mp") ? integer(U"mp") : unit.maxMP;
	unit.atk = integer(U"atk");
	unit.def = integer(U"def");
	unit.speed = integer(U"speed");
	unit.level = integer(U"level");
	require(unit.maxHP > 0 && InRange(unit.hp, 0, unit.maxHP) && unit.maxMP >= 0 &&
		InRange(unit.mp, 0, unit.maxMP), U"HP・MPの範囲が不正です");
	if (data.hasElement(U"status"))
	{
		const auto name = data[U"status"].getString();
		const auto it = std::find(statusNames.begin(), statusNames.end(), name);
		require(it != statusNames.end(), U"不明な状態異常: " + name);
		unit.status = static_cast<Status>(it - statusNames.begin());
		unit.duration = integer(U"duration");
		require(unit.duration > 0, U"状態異常には残りターン数が必要です");
	}
	return unit;
}

void checkScenario(const JSON& formations, const JSON& scenario)
{
	const auto data = formations[scenario[U"formation"].getString()];
	BattleSetup setup;
	const auto allies = data[U"allies"];
	const auto enemies = data[U"enemies"];
	require(allies.isArray() && allies.size() == setup.allies.size(), U"味方を2人指定してください");
	require(enemies.isArray() && enemies.size() > 0, U"敵を1体以上指定してください");
	for (size_t i = 0; i < allies.size(); ++i) setup.allies[i] = readUnit(allies[i]);
	for (const auto& enemy : enemies.arrayView()) setup.enemies << readUnit(enemy);
	if (data.hasElement(U"stock"))
	{
		const auto stock = data[U"stock"];
		require(stock.isObject(), U"stockはアイテム名と個数の組で指定してください");
		size_t known = 0;
		for (int i = 0; i < Count; ++i)
		{
			if (!stock.hasElement(itemNames[i])) continue;
			const auto value = stock[itemNames[i]];
			require(value.isInteger() && value.get<int>() >= 0, U"所持数が不正です");
			setup.stock[i] = value.get<int>();
			++known;
		}
		require(known == stock.size(), U"不明なアイテム名です");
	}
	const auto policy = scenario[U"strategy"].getString();
	Strategy strategy = Strategy::Attack;
	if (policy == U"combo") strategy = Strategy::Combo;
	else if (policy == U"escape") strategy = Strategy::Escape;
	else require(policy == U"attack", U"不明な行動方針: " + policy);
	const double score = scenario[U"comboScore"].get<double>();
	require(InRange(score, 0.0, 1.0), U"comboScoreは0から1です");
	std::mt19937 rng(scenario[U"seed"].get<unsigned>());
	Battle game(setup, [&](int low, int high) { return std::uniform_int_distribution<int>(low, high)(rng); });
	game.roll = [&](double p) { return std::bernoulli_distribution(p)(rng); };
	runBattle(game, strategy, score, scenario[U"maxRounds"].get<int>());
	const auto expected = scenario[U"expect"];
	const String result = game.outcome == Battle::Outcome::Victory ? U"victory" :
		game.outcome == Battle::Outcome::Defeat ? U"defeat" : U"escaped";
	require(expected[U"outcome"].getString() == result, U"実際の決着: " + result);
	require(expected[U"round"].get<int>() == game.round, U"実際の決着ターン: {}"_fmt(game.round));
	const auto hp = expected[U"hp"];
	require(hp.isArray() && hp.size() == game.units.size(), U"期待HPは味方順・敵順で全員分指定してください");
	for (size_t i = 0; i < hp.size(); ++i)
		require(hp[i].get<int>() == game.units[i].hp, U"{} の実際のHP: {}"_fmt(game.units[i].name, game.units[i].hp));
}
}

TEST_CLASS(BattleScenarios)
{
public:
	TEST_METHOD(RunExternalScenarios)
	{
		std::ifstream file(std::filesystem::path(BATTLE_SCENARIO_FILE), std::ios::binary);
		Assert::IsTrue(file.is_open(), L"BattleScenarios.json could not be opened");
		const std::string contents{std::istreambuf_iterator<char>(file), {}};
		const auto root = JSON::Parse(Unicode::FromUTF8(contents));
		const auto cases = root[U"cases"];
		Assert::IsTrue(cases.isArray() && cases.size() > 0, L"No battle scenarios");
		String errors;
		for (const auto& scenario : cases.arrayView())
		{
			try { checkScenario(root[U"formations"], scenario); }
			catch (const std::exception& e) { errors += scenario[U"name"].getString() + U": " + Unicode::FromUTF8(e.what()) + U"\n"; }
			catch (const s3d::Error& e) { errors += scenario[U"name"].getString() + U": " + e.what() + U"\n"; }
		}
		Assert::IsTrue(errors.isEmpty(), errors.toWstr().c_str());
	}
};
}
