#include "config.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <nlohmann/json.hpp>
#include "misc.hpp"

color::color(std::uint8_t a, std::uint8_t r, std::uint8_t g, std::uint8_t b) :
	a(a), r(r), g(g), b(b) {}

color::color(std::uint32_t argb) :
	abgr(misc::argb_to_abgr(argb)) {}

config::config() = default;

config::~config() = default;

config &config::instance() {
	static config inst;
	return inst;
}

bool config::load(std::filesystem::path module) {
	path_ = module.replace_extension(L".json");
	data_ = data{};
	original_ = nlohmann::json::object();
	writable_ = false;
	std::ifstream file(path_);
	if (!file) {
		std::error_code err;
		if (std::filesystem::exists(path_, err) || err) return false;
		writable_ = true;
		return save();
	}
	try {
		original_ = nlohmann::json::parse(file);
		if (!original_.is_object()) return false;
		// Older files lack the wallhack switches and font size.
		nlohmann::json merged = data_;
		merged.update(original_);
		auto parsed = merged.get<data>();
		parsed.font_size = std::isfinite(parsed.font_size) ? std::clamp(parsed.font_size, 1.f, 100.f) : 16.f;
		data_ = std::move(parsed);
		writable_ = true;
		return true;
	} catch (const nlohmann::json::exception &) {
		return false;
	}
}

bool config::save() const {
	if (!writable_) return false;
	auto json = original_;
	json.update(nlohmann::json(data_));
	const auto content = json.dump(4);
	std::ofstream file(path_);
	return static_cast<bool>(file << content << std::endl);
}

struct config::data *config::operator->() {
	return &data_;
}

const struct config::data *config::operator->() const {
	return &data_;
}
