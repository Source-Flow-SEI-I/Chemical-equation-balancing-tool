// Chemical equation balancer core.
// Parses chemical formulas and solves for the smallest positive integer
// coefficients via Gaussian elimination over rationals.
#pragma once

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace balancer {

// A rational number used for exact Gaussian elimination.
struct Frac {
    std::int64_t num;
    std::int64_t den;

    Frac(std::int64_t n, std::int64_t d = 1) : num(n), den(d) {
        if (den < 0) { num = -num; den = -den; }
        if (num == 0) { den = 1; return; }
        std::int64_t g = gcd(abs64(num), abs64(den));
        num /= g; den /= g;
    }

    static std::int64_t gcd(std::int64_t a, std::int64_t b) {
        while (b) { std::int64_t t = a % b; a = b; b = t; }
        return a;
    }
    static std::int64_t abs64(std::int64_t v) { return v < 0 ? -v : v; }

    Frac operator+(const Frac& o) const {
        return Frac(num * o.den + o.num * den, den * o.den);
    }
    Frac operator-(const Frac& o) const {
        return Frac(num * o.den - o.num * den, den * o.den);
    }
    Frac operator*(const Frac& o) const {
        return Frac(num * o.num, den * o.den);
    }
    Frac operator/(const Frac& o) const {
        return Frac(num * o.den, den * o.num);
    }
    Frac operator-() const { return Frac(-num, den); }
    bool operator==(const Frac& o) const { return num * o.den == o.num * den; }
    bool operator!=(const Frac& o) const { return !(*this == o); }
};

// element symbol -> atom count for one species (after parsing a formula).
using Composition = std::map<std::string, std::int64_t>;

// Parses a chemical formula like "Ca(OH)2" into an element-count map.
// Supports nested parentheses/brackets and subscripts.
Composition parseFormula(const std::string& formula);

struct Species {
    std::string name;      // original formula, e.g. "Ca(OH)2"
    Composition comp;      // element -> count
};

struct BalanceResult {
    std::vector<Species> species;   // in original order, reactants first
    std::vector<std::int64_t> coeffs;
    std::string equation;            // e.g. "2H2 + O2 -> 2H2O"
};

// Parses "a + b -> c + d" (arrow variants: ->, =, =>, + between sides are
// allowed via a separator list) and returns minimal positive integer coefficients.
// Throws std::runtime_error with a human-readable message on failure.
BalanceResult balanceEquation(const std::vector<std::string>& reactants,
                              const std::vector<std::string>& products);

// Splits an equation string like "H2 + O2 -> H2O" on the first occurrence of
// one of the arrows, then splits each side on '+'.
void parseSides(const std::string& equation,
                std::vector<std::string>& reactants,
                std::vector<std::string>& products);

}  // namespace balancer
