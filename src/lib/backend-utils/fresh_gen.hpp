#pragma once

#include <cstdint>
#include <format>
#include <string>
#include <optional>
#include <functional>

namespace eta::temp {
class Temp {
private:
  static uint64_t counter;

public:
  enum Kind {
    NORMAL, ARG, RV, ERROR
  };
  
  uint64_t idx;
  Kind kind;
  std::optional<uint64_t> subscript = std::nullopt;

  static Temp make() { return {.idx = counter++, .kind = NORMAL}; }
  static Temp make_arg(uint64_t i) { return {i, ARG}; }
  static Temp make_rv(uint64_t i) { return {i, RV}; }
  static Temp make_error() { return {0, ERROR}; }

  bool is_special() { return kind == ARG || kind == RV; }

  Temp with_subscript(uint64_t s) const {
    Temp t = *this;
    t.subscript = s;
    return t;
  }

  Temp without_subscript() const {
    Temp t = *this;
    t.subscript.reset();
    return t;
  }

  bool operator==(const Temp& other) const {
    return kind == other.kind &&
           idx == other.idx &&
           subscript == other.subscript;
  }

  bool operator!=(const Temp& other) const {
    return !(*this == other);
  }

  /* Equality ignoring subscript */
  bool same_base(const Temp& other) const {
    return kind == other.kind && idx == other.idx;
  }

  std::string to_string() const {
    switch(kind){
      case NORMAL:
        if(subscript.has_value())
          return "t" + std::to_string(idx) + "_" + std::to_string(*subscript);
        return "t" + std::to_string(idx);

      case ARG:
        return "_ARG" + std::to_string(idx);

      case RV:
        return "_RV" + std::to_string(idx);
      
      case ERROR:
        return "_cf_divzero";
    }
    return "invalid";;
  }
};

inline void hash_combine(std::size_t& seed, std::size_t value) {
    seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}
struct TempHash {
    std::size_t operator()(const Temp& t) const noexcept {
        std::size_t seed = 0;
        hash_combine(seed, std::hash<int>{}(static_cast<int>(t.kind)));
        hash_combine(seed, std::hash<uint64_t>{}(t.idx));
        
        // Hash the optional subscript
        if (t.subscript) {
            hash_combine(seed, std::hash<uint64_t>{}(*t.subscript));
        } else {
            // Use a specific "tombstone" value for no-subscript to avoid 
            // collisions with a subscript of 0
            hash_combine(seed, 0xBAADF00D); 
        }
        return seed;
    }
};


class Label {
private:
  static uint64_t counter;
  Label(std::string str) { name = str; }

public:
  std::string name;

  /* For backward compatibility */
  Label() = default;

  /* Copy constructor */
  Label(const Label& other) { name = other.name; }

  /* Factories */
  static Label make() { return { "_l" + std::to_string(counter++)}; }
  static Label make(std::string name) { return {name}; }

  bool operator==(const Label& other) const {
      return name == other.name;
  }
};


inline uint64_t Temp::counter = 0;
inline uint64_t Label::counter = 0;

}

template <>
struct std::hash<eta::temp::Label> {
  std::size_t operator()(const eta::temp::Label& k) const {
    return std::hash<std::string>()(k.name);
  }
};

template <>
struct std::hash<eta::temp::Temp> {
    std::size_t operator()(const eta::temp::Temp& t) const noexcept {
        return eta::temp::TempHash{}(t);
    }
};
