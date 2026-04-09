#pragma once

#include <format>
#include <string>
#include <cstdint>

class VarGen {
private:
    static uint64_t tidx;
    static uint64_t lidx;
public:
    static std::string make_temp() {return std::format("t{}", tidx++); }
	static std::string make_label() { return std::format("_l{}", lidx++); }
};

inline uint64_t VarGen::tidx = 0;
inline uint64_t VarGen::lidx = 0;