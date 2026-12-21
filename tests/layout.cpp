#include "samp/base.hpp"
#include "samp/lib.hpp"
#include "samp/player_pool.hpp"
#include "samp/remote_player.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

static_assert(sizeof(void *) == 4);
static_assert(samp::version_from_entry(0x31DF13) == samp::ver::r1);
static_assert(samp::version_from_entry(0xCC4D0) == samp::ver::r3);
static_assert(samp::version_from_entry(0) == samp::ver::unknown);

namespace {
enum samp::ver version = samp::ver::unknown;
unsigned char module[0x270000]{};
template<class T> void put(unsigned char *dst, size_t offset, T val) {
	std::memcpy(dst + offset, &val, sizeof(val));
}
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (false)
}

std::uintptr_t samp::lib() { return reinterpret_cast<std::uintptr_t>(module); }
enum samp::ver samp::ver() { return version; }

void check(bool r3) {
	version = r3 ? samp::ver::r3 : samp::ver::r1;
	unsigned char net[1024]{}, pools[48]{}, player_pool[0x3000]{}, remote[64]{}, data[512]{}, ped[768]{}, actor[64]{};
	CHECK(!samp::current_player_pool());
	put(module, r3 ? 0x26E8DC : 0x21A0F8, net);
	CHECK(!samp::current_player_pool());
	unsigned char first[0x3A]{}, next[0x3A]{};
	const auto settings = r3 ? 0x3D5 : 0x3C5;
	put(net, settings, first);
	samp::sync_nametags(true);
	samp::sync_nametags(false);
	CHECK(first[0x38] == 0);
	first[0x38] = 1;
	samp::sync_nametags(true);
	CHECK(first[0x38] == 0);
	samp::sync_nametags(false);
	CHECK(first[0x38] == 1);
	samp::sync_nametags(true);
	put(net, settings, next);
	samp::sync_nametags(false);
	CHECK(next[0x38] == 0);
	put(net, r3 ? 0x3DE : 0x3CD, pools);
	CHECK(!samp::current_player_pool());
	put(pools, r3 ? 8 : 0x18, player_pool);
	CHECK(samp::current_player_pool() == player_pool);
	samp::player_pool pool(samp::current_player_pool());
	put(player_pool, r3 ? 0x2F1C : 4, std::uint16_t(23));
	CHECK(pool.local_player_id() == 23 && !pool.exists(4));
	put(player_pool, (r3 ? 0xFB4 : 0xFDE) + 4 * 4, 1);
	put(player_pool, (r3 ? 4 : 0x2E) + 4 * 4, remote);
	put(remote, 0, data);
	put(data, 0, ped);
	CHECK(!pool.exists(4));
	put(ped, 0x2A4, actor);
	put(actor, 0x22, std::uint16_t(114));
	put(data, r3 ? 8 : 0xAB, std::uint16_t(4));
	put(data, r3 ? 0x1B0 : 0x1BC, 52.f);
	put(data, r3 ? 0x1AC : 0x1B8, 24.f);
	std::memcpy(remote + 12, "Player", 6);
	put(remote, 28, 6);
	put(remote, 32, 15);
	CHECK(pool.exists(4));
	auto p = pool.remote_player(4);
	CHECK(p.name() == "Player" && p.id() == 4 && p.skin() == 114 && p.health() == 52.f && p.armour() == 24.f);
	put(remote, 12, "Player_Long_Name");
	put(remote, 28, 16);
	put(remote, 32, 31);
	CHECK(p.name() == "Player_Long_Name");
	put(remote, 28, 0x7FFFFFFF);
	CHECK(p.name().empty());
	put(pools, r3 ? 8 : 0x18, 0);
	CHECK(!samp::current_player_pool());
}

int main() {
	CHECK(!samp::current_player_pool());
	check(false);
	check(true);
	std::puts("Synthetic R1 and R3 layouts, name storage and pool replacement PASS");
}
