// termcalc - fast terminal calculator
// C23 with modern usage patterns
// Usage: c <expr> or just 'c' for interactive mode

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <ctype.h>
#include <stdint.h>
#include <inttypes.h>
#include <readline/readline.h>
#include <readline/history.h>

// C23: bool, true, false are keywords
// C23: nullptr instead of NULL
// C23: constexpr for compile-time constants

// ============================================================================
// Constants
// ============================================================================

constexpr double PI = 3.14159265358979323846;
constexpr double E  = 2.71828182845904523536;

// Physical constants (SI units, CODATA 2022)
// Values marked exact define SI units; the others are recommended central values.
constexpr double C0       = 299792458.0;          // speed of light in vacuum, m/s (exact)
constexpr double MU0      = 1.25663706127e-6;     // vacuum permeability, H/m
constexpr double EPS0     = 8.8541878188e-12;     // vacuum permittivity, F/m
constexpr double Z0       = MU0 * C0;             // characteristic impedance of vacuum, ohm
constexpr double Y0       = 1.0 / Z0;             // characteristic admittance of vacuum, S
constexpr double KE       = 1.0 / (4.0 * PI * EPS0); // Coulomb constant, N m^2/C^2

constexpr double QE       = 1.602176634e-19;      // elementary charge, C (exact)
constexpr double H_PLANCK = 6.62607015e-34;       // Planck constant, J s (exact)
constexpr double HBAR     = H_PLANCK / (2.0 * PI); // reduced Planck constant, J s (exact)
constexpr double KBOLTZ   = 1.380649e-23;         // Boltzmann constant, J/K (exact)
constexpr double ME       = 9.1093837139e-31;     // electron mass, kg
constexpr double ALPHA    = 7.2973525643e-3;      // fine-structure constant
constexpr double EV       = QE;                   // electron volt, J (exact)

// Electrical metrology constants (exact in the SI)
constexpr double PHI0 = H_PLANCK / (2.0 * QE);    // magnetic flux quantum, Wb
constexpr double G0   = 2.0 * QE * QE / H_PLANCK; // conductance quantum, S
constexpr double RK   = H_PLANCK / (QE * QE);     // von Klitzing constant, ohm
constexpr double KJ   = 2.0 * QE / H_PLANCK;      // Josephson constant, Hz/V

// Byte units (binary)
constexpr double KiB = 1024.0;
constexpr double MiB = 1024.0 * 1024.0;
constexpr double GiB = 1024.0 * 1024.0 * 1024.0;
constexpr double TiB = 1024.0 * 1024.0 * 1024.0 * 1024.0;

// Byte units (decimal)
constexpr double KB = 1000.0;
constexpr double MB = 1000000.0;
constexpr double GB = 1000000000.0;
constexpr double TB = 1000000000000.0;

// ============================================================================
// Configuration
// ============================================================================

constexpr int MAX_VARS = 64;
constexpr int MAX_NAME = 32;
constexpr int MAX_INPUT = 1024;

// Output format for current expression
typedef enum { FMT_DEC, FMT_HEX, FMT_BIN, FMT_OCT } OutputFormat;
static OutputFormat g_output_fmt = FMT_DEC;

// ============================================================================
// Variable storage
// ============================================================================

typedef struct {
    char name[MAX_NAME];
    double value;
} Variable;

static Variable vars[MAX_VARS];
static int var_count = 0;

static double get_var(const char *name) {
    for (int i = 0; i < var_count; ++i) {
        if (strcmp(vars[i].name, name) == 0) {
            return vars[i].value;
        }
    }
    // Built-in constants
    if (strcmp(name, "pi") == 0 || strcmp(name, "PI") == 0) return PI;
    if (strcmp(name, "e") == 0 || strcmp(name, "E") == 0) return E;
    if (strcmp(name, "ans") == 0) return var_count > 0 ? vars[0].value : 0.0;

    // Vacuum and electromagnetic constants
    if (strcmp(name, "c0") == 0) return C0;
    if (strcmp(name, "mu0") == 0) return MU0;
    if (strcmp(name, "eps0") == 0) return EPS0;
    if (strcmp(name, "eta0") == 0 || strcmp(name, "Z0") == 0 ||
        strcmp(name, "z0") == 0) return Z0;
    if (strcmp(name, "Y0") == 0 || strcmp(name, "y0") == 0) return Y0;
    if (strcmp(name, "ke") == 0) return KE;

    // Quantum and thermal constants used in electronics
    if (strcmp(name, "qe") == 0) return QE;
    if (strcmp(name, "h") == 0) return H_PLANCK;
    if (strcmp(name, "hbar") == 0) return HBAR;
    if (strcmp(name, "kB") == 0 || strcmp(name, "kboltz") == 0) return KBOLTZ;
    if (strcmp(name, "me") == 0) return ME;
    if (strcmp(name, "alpha") == 0) return ALPHA;
    if (strcmp(name, "eV") == 0 || strcmp(name, "ev") == 0) return EV;

    // Electrical metrology constants
    if (strcmp(name, "phi0") == 0) return PHI0;
    if (strcmp(name, "G0") == 0 || strcmp(name, "g0") == 0) return G0;
    if (strcmp(name, "RK") == 0 || strcmp(name, "rk") == 0) return RK;
    if (strcmp(name, "KJ") == 0 || strcmp(name, "kj") == 0) return KJ;

    // Byte units
    if (strcmp(name, "KiB") == 0 || strcmp(name, "kib") == 0) return KiB;
    if (strcmp(name, "MiB") == 0 || strcmp(name, "mib") == 0) return MiB;
    if (strcmp(name, "GiB") == 0 || strcmp(name, "gib") == 0) return GiB;
    if (strcmp(name, "TiB") == 0 || strcmp(name, "tib") == 0) return TiB;
    if (strcmp(name, "KB") == 0 || strcmp(name, "kb") == 0) return KB;
    if (strcmp(name, "MB") == 0 || strcmp(name, "mb") == 0) return MB;
    if (strcmp(name, "GB") == 0 || strcmp(name, "gb") == 0) return GB;
    if (strcmp(name, "TB") == 0 || strcmp(name, "tb") == 0) return TB;

    fprintf(stderr, "undefined: %s\n", name);
    return NAN;
}

static void set_var(const char *name, double value) {
    for (int i = 0; i < var_count; ++i) {
        if (strcmp(vars[i].name, name) == 0) {
            vars[i].value = value;
            return;
        }
    }
    if (var_count < MAX_VARS) {
        strncpy(vars[var_count].name, name, MAX_NAME - 1);
        vars[var_count].value = value;
        ++var_count;
    }
}

// ============================================================================
// Tokenizer
// ============================================================================

typedef enum {
    TOK_NUM, TOK_ID, TOK_STRING, TOK_OP, TOK_LPAREN, TOK_RPAREN, TOK_END, TOK_ERR
} TokenType;

typedef struct {
    TokenType type;
    double num;
    char text[MAX_NAME];
    char op;
    char op2;  // for two-char operators like << >>
} Token;

typedef struct {
    const char *src;
    const char *pos;
    Token cur;
} Parser;

static void skip_ws(Parser *p) {
    while (isspace((unsigned char)*p->pos)) ++p->pos;
}

// Parse number with hex (0x), binary (0b), octal (0o) support
static bool parse_number(Parser *p) {
    const char *start = p->pos;

    // Check for 0x, 0b, 0o prefixes
    if (p->pos[0] == '0' && p->pos[1] != '\0') {
        char prefix = p->pos[1];
        if (prefix == 'x' || prefix == 'X') {
            // Hexadecimal
            p->pos += 2;
            char *end;
            uint64_t val = strtoull(p->pos, &end, 16);
            if (end == p->pos) { p->pos = start; return false; }
            p->pos = end;
            p->cur.num = (double)val;
            p->cur.type = TOK_NUM;
            return true;
        }
        if (prefix == 'b' || prefix == 'B') {
            // Binary
            p->pos += 2;
            uint64_t val = 0;
            const char *digits = p->pos;
            while (*p->pos == '0' || *p->pos == '1') {
                val = (val << 1) | (*p->pos++ - '0');
            }
            if (p->pos == digits) { p->pos = start; return false; }
            p->cur.num = (double)val;
            p->cur.type = TOK_NUM;
            return true;
        }
        if (prefix == 'o' || prefix == 'O') {
            // Octal
            p->pos += 2;
            char *end;
            uint64_t val = strtoull(p->pos, &end, 8);
            if (end == p->pos) { p->pos = start; return false; }
            p->pos = end;
            p->cur.num = (double)val;
            p->cur.type = TOK_NUM;
            return true;
        }
    }

    // Regular decimal/scientific number
    if (isdigit((unsigned char)*p->pos) ||
        (*p->pos == '.' && isdigit((unsigned char)p->pos[1]))) {
        char *end;
        p->cur.num = strtod(p->pos, &end);
        p->pos = end;
        p->cur.type = TOK_NUM;
        return true;
    }

    return false;
}

static void next_token(Parser *p) {
    skip_ws(p);

    if (*p->pos == '\0') {
        p->cur = (Token){.type = TOK_END};
        return;
    }

    // Try parsing a number first
    if (parse_number(p)) return;

    if (*p->pos == '"' || *p->pos == '\'') {
        char quote = *p->pos++;
        const char *start = p->pos;
        while (*p->pos && *p->pos != quote) ++p->pos;
        size_t length = (size_t)(p->pos - start);
        p->cur.type = TOK_ERR;
        if (*p->pos != quote) return;
        ++p->pos;
        if (length >= sizeof(p->cur.text)) return;
        memcpy(p->cur.text, start, length);
        p->cur.text[length] = '\0';
        p->cur.type = TOK_STRING;
        return;
    }

    // Identifier (variable or function)
    if (isalpha((unsigned char)*p->pos) || *p->pos == '_') {
        int i = 0;
        while ((isalnum((unsigned char)*p->pos) || *p->pos == '_') && i < MAX_NAME - 1) {
            p->cur.text[i++] = *p->pos++;
        }
        p->cur.text[i] = '\0';
        p->cur.type = TOK_ID;
        return;
    }

    // Operators
    char c = *p->pos++;
    switch (c) {
        case '(': p->cur = (Token){.type = TOK_LPAREN}; return;
        case ')': p->cur = (Token){.type = TOK_RPAREN}; return;
        case '+': case '-': case '%': case '=':
        case '&': case '|': case '~': case ',':
            p->cur = (Token){.type = TOK_OP, .op = c};
            return;
        case '/':
            if (*p->pos == '/') {
                ++p->pos;
                p->cur = (Token){.type = TOK_OP, .op = 'F'};  // F for floor division
            } else {
                p->cur = (Token){.type = TOK_OP, .op = '/'};
            }
            return;
        case '<':
            if (*p->pos == '<') {
                ++p->pos;
                p->cur = (Token){.type = TOK_OP, .op = 'L'};  // L for left shift
            } else {
                p->cur = (Token){.type = TOK_ERR};
            }
            return;
        case '>':
            if (*p->pos == '>') {
                ++p->pos;
                p->cur = (Token){.type = TOK_OP, .op = 'R'};  // R for right shift
            } else {
                p->cur = (Token){.type = TOK_ERR};
            }
            return;
        case '*':
            if (*p->pos == '*') {
                ++p->pos;
                p->cur = (Token){.type = TOK_OP, .op = '^'};
            } else {
                p->cur = (Token){.type = TOK_OP, .op = '*'};
            }
            return;
        case '^':
            p->cur = (Token){.type = TOK_OP, .op = '^'};
            return;
        default:
            p->cur = (Token){.type = TOK_ERR};
    }
}

// ============================================================================
// Recursive descent parser
// ============================================================================

static double parse_expr(Parser *p);

// Bitwise operations work on 64-bit two's complement integers held in doubles.
// Casting an out-of-range double to uint64_t is undefined, so convert here:
// negative values wrap (-1 is all ones) and anything too large saturates.
static uint64_t to_u64(double v) {
    if (isnan(v)) return 0;
    if (v >= 0x1p64) return UINT64_MAX;
    if (v <= -0x1p63) return (uint64_t)INT64_MIN;
    if (v < 0) return (uint64_t)(int64_t)v;
    return (uint64_t)v;
}

// A double holds only 53 bits, so a result like ~0xF0 cannot be stored as an
// unsigned value without losing its low bits. When the unsigned value is not
// exact, return the signed reading instead (~0xF0 is -241), which to_u64 maps
// back to the same bit pattern.
static double from_u64(uint64_t v) {
    double d = (double)v;
    if (d < 0x1p64 && (uint64_t)d == v) return d;
    return (double)(int64_t)v;
}

// Shifting by a negative count or by 64 or more is undefined in C; give 0.
static uint64_t shift_u64(uint64_t v, double count, bool left) {
    if (!(count >= 0 && count < 64)) return 0;
    return left ? v << (int)count : v >> (int)count;
}

// Degree trig helpers. Arguments are reduced mod 360 so that the quadrant
// boundaries come out exact: sind(180) is 0, not 1.2e-16.
static double deg_to_rad(double deg) { return deg * (PI / 180.0); }
static double rad_to_deg(double rad) { return rad * (180.0 / PI); }

static double sin_deg(double deg) {
    if (!isfinite(deg)) return NAN;
    double q = fmod(deg, 360.0);
    if (q < 0) q += 360.0;
    if (q == 0.0 || q == 180.0) return 0.0;
    if (q == 90.0) return 1.0;
    if (q == 270.0) return -1.0;
    return sin(deg_to_rad(q));
}

static double cos_deg(double deg) {
    return sin_deg(deg + 90.0);
}

static double tan_deg(double deg) {
    double s = sin_deg(deg);
    double c = cos_deg(deg);
    if (c == 0.0) return s > 0 ? INFINITY : -INFINITY;
    return s / c;
}

typedef enum {
    RM1_INVALID, RM1_EPLEY, RM1_BRZYCKI, RM1_LOMBARDI, RM1_OCONNOR,
    RM1_LANDER, RM1_MAYHEW, RM1_WATHEN, RM1_METHOD_COUNT
} Rm1Method;

static const char *const rm1_method_names[RM1_METHOD_COUNT] = {
    [RM1_EPLEY] = "epley",
    [RM1_BRZYCKI] = "brzycki",
    [RM1_LOMBARDI] = "lombardi",
    [RM1_OCONNOR] = "oconnor",
    [RM1_LANDER] = "lander",
    [RM1_MAYHEW] = "mayhew",
    [RM1_WATHEN] = "wathen",
};

static double estimate_1rm(Rm1Method method, double weight, double reps) {
    if (!isfinite(weight) || weight <= 0.0) {
        fprintf(stderr, "rm1 requires a finite, positive weight\n");
        return NAN;
    }
    if (!isfinite(reps) || reps < 1.0 || reps != floor(reps)) {
        fprintf(stderr, "rm1 requires a positive whole number of reps\n");
        return NAN;
    }

    // Each equation gives the lifted weight as a fraction of the estimated max.
    double fraction;
    switch (method) {
        case RM1_EPLEY:    fraction = 1.0 / (1.0 + reps / 30.0); break;
        case RM1_BRZYCKI:  fraction = (37.0 - reps) / 36.0; break;
        case RM1_LOMBARDI: fraction = 1.0 / pow(reps, 0.1); break;
        case RM1_OCONNOR:  fraction = 1.0 / (1.0 + 0.025 * reps); break;
        case RM1_LANDER:   fraction = 1.013 - 0.0267123 * reps; break;
        case RM1_MAYHEW:   fraction = 0.522 + 0.419 * exp(-0.055 * reps); break;
        case RM1_WATHEN:   fraction = 0.488 + 0.538 * exp(-0.075 * reps); break;
        default: return NAN;
    }

    // A maximal single already gives the 1RM.
    if (reps == 1.0) return weight;
    if (fraction <= 0.0) {
        fprintf(stderr, "rm1 method %s is undefined for %.12g reps\n",
                rm1_method_names[method], reps);
        return NAN;
    }

    double estimate = weight / fraction;
    if (!isfinite(estimate)) {
        fprintf(stderr, "rm1 result is out of range\n");
        return NAN;
    }
    return estimate;
}

// Two-argument functions
static double call_func2(const char *name, double arg1, double arg2) {
    if (strcmp(name, "bxor") == 0) return from_u64(to_u64(arg1) ^ to_u64(arg2));
    if (strcmp(name, "band") == 0) return from_u64(to_u64(arg1) & to_u64(arg2));
    if (strcmp(name, "bor") == 0) return from_u64(to_u64(arg1) | to_u64(arg2));
    if (strcmp(name, "shl") == 0) return from_u64(shift_u64(to_u64(arg1), arg2, true));
    if (strcmp(name, "shr") == 0) return from_u64(shift_u64(to_u64(arg1), arg2, false));
    if (strcmp(name, "pow") == 0) return pow(arg1, arg2);
    // mod is the floored modulo, so it pairs with // and takes the sign of the
    // divisor; rem is C's truncated remainder and pairs with %.
    if (strcmp(name, "mod") == 0) return arg1 - arg2 * floor(arg1 / arg2);
    if (strcmp(name, "rem") == 0) return fmod(arg1, arg2);
    if (strcmp(name, "div") == 0) return floor(arg1 / arg2);
    if (strcmp(name, "atan2") == 0) return atan2(arg1, arg2);
    if (strcmp(name, "atan2d") == 0) return rad_to_deg(atan2(arg1, arg2));
    if (strcmp(name, "max") == 0) return fmax(arg1, arg2);
    if (strcmp(name, "min") == 0) return fmin(arg1, arg2);
    return NAN;
}

// Built-in functions
static double call_func(const char *name, double arg) {
    // Math functions
    if (strcmp(name, "sin") == 0) return sin(arg);
    if (strcmp(name, "cos") == 0) return cos(arg);
    if (strcmp(name, "tan") == 0) return tan(arg);
    if (strcmp(name, "asin") == 0) return asin(arg);
    if (strcmp(name, "acos") == 0) return acos(arg);
    if (strcmp(name, "atan") == 0) return atan(arg);
    if (strcmp(name, "sinh") == 0) return sinh(arg);
    if (strcmp(name, "cosh") == 0) return cosh(arg);
    if (strcmp(name, "tanh") == 0) return tanh(arg);
    if (strcmp(name, "asinh") == 0) return asinh(arg);
    if (strcmp(name, "acosh") == 0) return acosh(arg);
    if (strcmp(name, "atanh") == 0) return atanh(arg);

    // Degree variants of the trig functions
    if (strcmp(name, "sind") == 0) return sin_deg(arg);
    if (strcmp(name, "cosd") == 0) return cos_deg(arg);
    if (strcmp(name, "tand") == 0) return tan_deg(arg);
    if (strcmp(name, "asind") == 0) return rad_to_deg(asin(arg));
    if (strcmp(name, "acosd") == 0) return rad_to_deg(acos(arg));
    if (strcmp(name, "atand") == 0) return rad_to_deg(atan(arg));
    if (strcmp(name, "deg") == 0) return rad_to_deg(arg);
    if (strcmp(name, "rad") == 0) return deg_to_rad(arg);
    if (strcmp(name, "exp") == 0) return exp(arg);
    if (strcmp(name, "log") == 0) return log(arg);
    if (strcmp(name, "log10") == 0) return log10(arg);
    if (strcmp(name, "log2") == 0) return log2(arg);
    if (strcmp(name, "sqrt") == 0) return sqrt(arg);
    if (strcmp(name, "cbrt") == 0) return cbrt(arg);
    if (strcmp(name, "abs") == 0) return fabs(arg);
    if (strcmp(name, "floor") == 0) return floor(arg);
    if (strcmp(name, "ceil") == 0) return ceil(arg);
    if (strcmp(name, "round") == 0) return round(arg);
    if (strcmp(name, "ln") == 0) return log(arg);

    // Bitwise functions
    if (strcmp(name, "bnot") == 0) return from_u64(~to_u64(arg));
    if (strcmp(name, "not8") == 0) return (double)((uint8_t)~to_u64(arg));
    if (strcmp(name, "not16") == 0) return (double)((uint16_t)~to_u64(arg));
    if (strcmp(name, "not32") == 0) return (double)((uint32_t)~to_u64(arg));

    // Programmer functions - format converters (set output format)
    if (strcmp(name, "hex") == 0) { g_output_fmt = FMT_HEX; return arg; }
    if (strcmp(name, "bin") == 0) { g_output_fmt = FMT_BIN; return arg; }
    if (strcmp(name, "oct") == 0) { g_output_fmt = FMT_OCT; return arg; }
    if (strcmp(name, "dec") == 0) { g_output_fmt = FMT_DEC; return arg; }

    // Byte conversions - convert TO these units
    if (strcmp(name, "toKiB") == 0 || strcmp(name, "tokib") == 0) return arg / KiB;
    if (strcmp(name, "toMiB") == 0 || strcmp(name, "tomib") == 0) return arg / MiB;
    if (strcmp(name, "toGiB") == 0 || strcmp(name, "togib") == 0) return arg / GiB;
    if (strcmp(name, "toTiB") == 0 || strcmp(name, "totib") == 0) return arg / TiB;
    if (strcmp(name, "toKB") == 0 || strcmp(name, "tokb") == 0) return arg / KB;
    if (strcmp(name, "toMB") == 0 || strcmp(name, "tomb") == 0) return arg / MB;
    if (strcmp(name, "toGB") == 0 || strcmp(name, "togb") == 0) return arg / GB;
    if (strcmp(name, "toTB") == 0 || strcmp(name, "totb") == 0) return arg / TB;

    // Bit manipulation
    uint64_t bits = to_u64(arg);
    if (strcmp(name, "popcount") == 0) return (double)__builtin_popcountll(bits);
    if (strcmp(name, "clz") == 0) return bits == 0 ? 64 : (double)__builtin_clzll(bits);
    if (strcmp(name, "ctz") == 0) return bits == 0 ? 64 : (double)__builtin_ctzll(bits);

    fprintf(stderr, "unknown function: %s\n", name);
    return NAN;
}

static Rm1Method parse_rm1_method(Parser *p) {
    if (p->cur.type == TOK_STRING) {
        const char *name = p->cur.text;
        if (strcasecmp(name, "o'connor") == 0) name = "oconnor";
        Rm1Method method = RM1_INVALID;
        for (int i = RM1_EPLEY; i < RM1_METHOD_COUNT; ++i) {
            if (strcasecmp(name, rm1_method_names[i]) == 0) {
                method = (Rm1Method)i;
                break;
            }
        }
        next_token(p);
        return method;
    }

    double number = parse_expr(p);
    if (number >= RM1_EPLEY && number < RM1_METHOD_COUNT && number == floor(number)) {
        return (Rm1Method)number;
    }
    return RM1_INVALID;
}

static double parse_rm1(Parser *p) {
    double weight = parse_expr(p);
    if (p->cur.type != TOK_OP || p->cur.op != ',') {
        fprintf(stderr, "expected rm1(weight,reps[,method])\n");
        return NAN;
    }
    next_token(p);
    double reps = parse_expr(p);

    Rm1Method method = RM1_BRZYCKI;
    if (p->cur.type == TOK_OP && p->cur.op == ',') {
        next_token(p);
        method = parse_rm1_method(p);
    }
    if (p->cur.type != TOK_RPAREN) {
        fprintf(stderr, "expected rm1(weight,reps[,method])\n");
        return NAN;
    }
    next_token(p);

    if (method == RM1_INVALID) {
        fprintf(stderr, "rm1 method must be an integer from %d to %d or a quoted formula name\n",
                RM1_EPLEY, RM1_METHOD_COUNT - 1);
        return NAN;
    }
    return estimate_1rm(method, weight, reps);
}

static double parse_power(Parser *p);

// Consume the closing parenthesis of a group or call. A NaN value means an
// error inside the parentheses was already reported.
static bool expect_rparen(Parser *p, double val) {
    if (p->cur.type == TOK_RPAREN) {
        next_token(p);
        return true;
    }
    if (!isnan(val)) fprintf(stderr, "syntax error: missing )\n");
    return false;
}

// primary: number | identifier | function(expr) | (expr) | -power | ~power
static double parse_primary(Parser *p) {
    // Unary minus/plus
    if (p->cur.type == TOK_OP && (p->cur.op == '-' || p->cur.op == '+')) {
        char op = p->cur.op;
        next_token(p);
        double val = parse_power(p);  // binds looser than ^: -x^2 == -(x^2)
        return op == '-' ? -val : val;
    }

    // Bitwise NOT
    if (p->cur.type == TOK_OP && p->cur.op == '~') {
        next_token(p);
        double val = parse_power(p);  // like unary minus: ~x^2 == ~(x^2)
        return from_u64(~to_u64(val));
    }

    // Parentheses
    if (p->cur.type == TOK_LPAREN) {
        next_token(p);
        double val = parse_expr(p);
        if (!expect_rparen(p, val)) return NAN;
        return val;
    }

    // Number
    if (p->cur.type == TOK_NUM) {
        double val = p->cur.num;
        next_token(p);
        return val;
    }

    // Identifier or function call
    if (p->cur.type == TOK_ID) {
        char name[MAX_NAME];
        strcpy(name, p->cur.text);
        next_token(p);

        // Function call
        if (p->cur.type == TOK_LPAREN) {
            next_token(p);
            if (strcmp(name, "rm1") == 0) return parse_rm1(p);

            double arg1 = parse_expr(p);
            if (p->cur.type == TOK_OP && p->cur.op == ',') {
                next_token(p);
                double arg2 = parse_expr(p);
                if (!expect_rparen(p, arg2)) return NAN;
                return call_func2(name, arg1, arg2);
            }
            if (!expect_rparen(p, arg1)) return NAN;
            return call_func(name, arg1);
        }

        // Variable
        return get_var(name);
    }

    fprintf(stderr, "syntax error\n");
    return NAN;
}

// power: primary (^ power)?  (right associative)
static double parse_power(Parser *p) {
    double left = parse_primary(p);
    if (p->cur.type == TOK_OP && p->cur.op == '^') {
        next_token(p);
        double right = parse_power(p);  // right associative
        return pow(left, right);
    }
    return left;
}

// term: power ((*|/|//|%) power)*
static double parse_term(Parser *p) {
    double left = parse_power(p);
    while (p->cur.type == TOK_OP &&
           (p->cur.op == '*' || p->cur.op == '/' || p->cur.op == 'F' || p->cur.op == '%')) {
        char op = p->cur.op;
        next_token(p);
        double right = parse_power(p);
        switch (op) {
            case '*': left *= right; break;
            case '/': left /= right; break;
            case 'F': left = floor(left / right); break;
            case '%': left = fmod(left, right); break;
        }
    }
    return left;
}

// additive: term ((+|-) term)*
static double parse_additive(Parser *p) {
    double left = parse_term(p);
    while (p->cur.type == TOK_OP && (p->cur.op == '+' || p->cur.op == '-')) {
        char op = p->cur.op;
        next_token(p);
        double right = parse_term(p);
        left = (op == '+') ? left + right : left - right;
    }
    return left;
}

// shift: additive ((<<|>>) additive)*
static double parse_shift(Parser *p) {
    double left = parse_additive(p);
    while (p->cur.type == TOK_OP && (p->cur.op == 'L' || p->cur.op == 'R')) {
        char op = p->cur.op;
        next_token(p);
        double right = parse_additive(p);
        left = from_u64(shift_u64(to_u64(left), right, op == 'L'));
    }
    return left;
}

// bitand: shift (& shift)*
static double parse_bitand(Parser *p) {
    double left = parse_shift(p);
    while (p->cur.type == TOK_OP && p->cur.op == '&') {
        next_token(p);
        double right = parse_shift(p);
        left = from_u64(to_u64(left) & to_u64(right));
    }
    return left;
}

// bitor: bitand (| bitand)*
static double parse_bitor(Parser *p) {
    double left = parse_bitand(p);
    while (p->cur.type == TOK_OP && p->cur.op == '|') {
        next_token(p);
        double right = parse_bitand(p);
        left = from_u64(to_u64(left) | to_u64(right));
    }
    return left;
}

// expr: bitor
static double parse_expr(Parser *p) {
    return parse_bitor(p);
}

// ============================================================================
// Top-level: handle assignment or expression
// ============================================================================

// The whole input must be consumed: "2(3)" or "1 2" is an error, not 2 or 1.
static double parse_complete(Parser *p) {
    double val = parse_expr(p);
    if (p->cur.type != TOK_END) {
        // A NaN here means an earlier error was already reported.
        if (!isnan(val)) fprintf(stderr, "syntax error\n");
        return NAN;
    }
    return val;
}

static double evaluate(const char *input) {
    g_output_fmt = FMT_DEC;  // Reset format for each expression

    Parser p = {.src = input, .pos = input};
    next_token(&p);

    // Check for assignment: name = expr
    if (p.cur.type == TOK_ID) {
        char name[MAX_NAME];
        strcpy(name, p.cur.text);

        const char *saved = p.pos;
        Token saved_tok = p.cur;
        next_token(&p);

        if (p.cur.type == TOK_OP && p.cur.op == '=') {
            next_token(&p);
            double val = parse_complete(&p);
            if (!isnan(val)) set_var(name, val);
            return val;
        }

        // Not assignment, backtrack
        p.pos = saved;
        p.cur = saved_tok;
    }

    return parse_complete(&p);
}

// ============================================================================
// Output formatting
// ============================================================================

static void print_binary(uint64_t val) {
    if (val == 0) { puts("0b0"); return; }

    char buf[65];
    int i = 64;
    buf[i--] = '\0';

    while (val && i >= 0) {
        buf[i--] = '0' + (val & 1);
        val >>= 1;
    }
    printf("0b%s\n", &buf[i + 1]);
}

static void print_result(double val) {
    if (isnan(val)) return;
    if (val == 0) val = 0.0;  // print negative zero as 0

    switch (g_output_fmt) {
        case FMT_HEX:
            printf("0x%" PRIX64 "\n", to_u64(val));
            break;
        case FMT_BIN:
            print_binary(to_u64(val));
            break;
        case FMT_OCT:
            printf("0o%" PRIo64 "\n", to_u64(val));
            break;
        case FMT_DEC:
        default:
            // Check if it's effectively an integer
            if (fabs(val) < 1e15 && val == floor(val)) {
                printf("%.0f\n", val);
            } else {
                printf("%.12g\n", val);
            }
            break;
    }
}

// ============================================================================
// Interactive mode
// ============================================================================

static const char *get_history_path(void) {
    static char path[512];
    const char *home = getenv("HOME");
    if (home) {
        snprintf(path, sizeof(path), "%s/.c_history", home);
        return path;
    }
    return nullptr;
}

static void repl(void) {
    // Load history
    const char *hist_path = get_history_path();
    if (hist_path) read_history(hist_path);

    // Enable prefix search with up/down arrows
    rl_bind_keyseq("\\e[A", rl_history_search_backward);  // Up
    rl_bind_keyseq("\\e[B", rl_history_search_forward);   // Down

    char *line;
    while ((line = readline("> ")) != nullptr) {
        // Skip empty lines
        if (line[0] == '\0') {
            free(line);
            continue;
        }

        // Exit commands
        if (strcmp(line, "q") == 0 || strcmp(line, "quit") == 0 ||
            strcmp(line, "exit") == 0) {
            free(line);
            break;
        }

        // Help
        if (strcmp(line, "help") == 0 || strcmp(line, "?") == 0) {
            puts("termcalc - fast terminal calculator");
            puts("");
            puts("OPERATORS");
            puts("  arithmetic:  + - * / // % ^ **");
            puts("  bitwise:     & | ~ << >>");
            puts("");
            puts("NUMBERS");
            puts("  decimal:     42, 3.14, 1e-9");
            puts("  hex:         0xFF, 0x1A2B");
            puts("  binary:      0b1010, 0b11110000");
            puts("  octal:       0o755, 0o644");
            puts("");
            puts("FUNCTIONS");
            puts("  math:        sin cos tan asin acos atan sinh cosh tanh");
            puts("               asinh acosh atanh");
            puts("               exp log log10 log2 ln sqrt cbrt abs floor ceil round");
            puts("               pow(x,y) atan2(y,x) max(a,b) min(a,b)");
            puts("               div(a,b) mod(a,b) floored, like //");
            puts("               rem(a,b) truncated, like %");
            puts("  degrees:     sind cosd tand asind acosd atand atan2d(y,x)");
            puts("               deg(rad) rad(deg)");
            puts("  bitwise:     popcount clz ctz bnot not8 not16 not32");
            puts("               bxor(a,b) band(a,b) bor(a,b) shl(x,n) shr(x,n)");
            puts("  format:      hex() bin() oct() dec()");
            puts("  bytes:       toKiB toMiB toGiB toTiB toKB toMB toGB toTB");
            puts("  1RM:         rm1(weight,reps[,method]) defaults to Brzycki");
            puts("               1 \"epley\", 2 \"brzycki\", 3 \"lombardi\", 4 \"oconnor\"");
            puts("               5 \"lander\", 6 \"mayhew\", 7 \"wathen\"");
            puts("");
            puts("CONSTANTS");
            puts("  pi e ans");
            puts("  KiB MiB GiB TiB  (1024-based)");
            puts("  KB MB GB TB     (1000-based)");
            puts("  vacuum:      c0 mu0 eps0 eta0/Z0 Y0 ke");
            puts("  electronics: qe h hbar kB eV me alpha");
            puts("  metrology:   phi0 G0 RK KJ");
            puts("");
            puts("EXAMPLES");
            puts("  0xFF & 0b1111        -> 15");
            puts("  1 << 10              -> 1024");
            puts("  hex(255)             -> 0xFF");
            puts("  bxor(0xF0, 0xFF)     -> 15");
            puts("  not8(0xF0)           -> 15");
            puts("  4*GiB                -> 4294967296");
            puts("  toMiB(4*GiB)         -> 4096");
            puts("  rm1(100,5)           -> 112.5");
            puts("  rm1(100,5,\"epley\")   -> 116.666666667");
            puts("");
            puts("exit: q, quit, exit, or Ctrl+D");
            free(line);
            continue;
        }

        // Add to history
        add_history(line);

        double result = evaluate(line);
        print_result(result);
        set_var("ans", result);
        free(line);
    }

    // Save history
    if (hist_path) write_history(hist_path);
}

// ============================================================================
// Main
// ============================================================================

int main(int argc, char *argv[]) {
    if (argc == 1) {
        repl();
        return 0;
    }

    // Concatenate all arguments into one expression
    char expr[MAX_INPUT] = {};
    for (int i = 1; i < argc; ++i) {
        if (i > 1) strcat(expr, " ");
        strcat(expr, argv[i]);
    }

    double result = evaluate(expr);
    print_result(result);

    return isnan(result) ? 1 : 0;
}
