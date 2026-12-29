# termcalc

Fast terminal calculator. C23, ~35KB binary.

## Build

```bash
# Install dependencies (Debian/Ubuntu)
sudo apt install libreadline-dev

# Build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Install to ~/.local/bin
cmake --install build
```

## Tests

```bash
ctest --test-dir build -j 8
```

Expression tests live in `tests.cmake`, one line per case:
`calc_test(group "expr" "expected")`. Configuring with CMake sets
`core.hooksPath` to `.githooks`, whose `pre-commit` hook builds and runs the
tests and aborts the commit if any fail.

## Usage

```bash
c 34e6*1e-9          # 0.034
c 2^10               # 1024
c 'sin(pi/2)'        # 1
c 'hex(255)'         # 0xFF
c '0xFF & 0b1111'    # 15
c '4*GiB'            # 4294967296
c 4 * GiB            # 4294967296
c 'c0/2.45e9'        # 0.122364... m, free-space wavelength at 2.45 GHz
c 'sqrt(mu0/eps0)'   # 376.730... ohm, free-space impedance
c 'rm1(100,5)'       # 112.5, estimated one-rep max
c                    # interactive mode
```

## Features

### Operators
| Type | Operators |
|------|-----------|
| Arithmetic | `+` `-` `*` `/` `//` `%` `^` `**` |
| Bitwise | `&` `\|` `~` `<<` `>>` |

Unary `-` and `~` bind looser than `^`, so `-2^2` is `-4` and `~2^2` is `-5`.
Bitwise operators work on 64-bit two's complement values: `-1 & 0xFF` is `255`,
`~0` is `-1` and `hex(-1)` is `0xFFFFFFFFFFFFFFFF`. Anything left over after a
complete expression, as in `2(3)` or `1 2`, is a syntax error, and so is a
missing closing parenthesis.

### Number Formats
| Format | Example |
|--------|---------|
| Decimal | `42`, `3.14`, `1e-9` |
| Hex | `0xFF`, `0x1A2B` |
| Binary | `0b1010` |
| Octal | `0o755` |

### Functions
| Category | Functions |
|----------|-----------|
| Math | `sin` `cos` `tan` `asin` `acos` `atan` `sinh` `cosh` `tanh` `asinh` `acosh` `atanh` `exp` `log` `log10` `log2` `ln` `sqrt` `cbrt` `abs` `floor` `ceil` `round` |
| Math (2-arg) | `pow(x,y)` `atan2(y,x)` `max(a,b)` `min(a,b)` |
| Division | `//` and `div(a,b)` floored quotient, `mod(a,b)` floored remainder (sign of divisor), `%` and `rem(a,b)` truncated remainder (sign of dividend) |
| Degrees | `sind` `cosd` `tand` `asind` `acosd` `atand` `atan2d(y,x)` `deg(rad)` `rad(deg)` |
| Bitwise | `popcount` `clz` `ctz` `bnot` `not8` `not16` `not32` |
| Bitwise (2-arg) | `bxor(a,b)` `band(a,b)` `bor(a,b)` `shl(x,n)` `shr(x,n)` |
| Format | `hex()` `bin()` `oct()` `dec()` |
| Bytes | `toKiB` `toMiB` `toGiB` `toTiB` `toKB` `toMB` `toGB` `toTB` |
| Strength | `rm1(weight,reps[,method])` |

### One-rep max

`rm1(weight,reps[,method])` estimates the heaviest weight you could lift for one
rep. Enter a positive weight and the maximum number of reps you could complete
with it in one set. The result uses the same unit as the weight you enter. For
a one-rep set, it returns the input weight.

The optional method is an integer ID or a quoted name. Names are case-insensitive.
If you omit it, `rm1` uses Brzycki, which performed well on low-rep bench press
sets in comparative studies. [Mayhew et al., 1995](https://pubmed.ncbi.nlm.nih.gov/7500624/)
· [Reynolds et al., 2006](https://www.unm.edu/~rrobergs/478RMStrengthPrediction.pdf)

```bash
c 'rm1(100,5)'           # 112.5, Brzycki
c 'rm1(100,5,1)'         # 116.666666667, Epley
c 'rm1(100,5,"Epley")'   # 116.666666667, Epley
```

| ID | Method name | Equation (`w` = weight, `r` = reps) | 100 × 5 | 100 × 10 |
|---:|-------------|----------|--------:|---------:|
| 1 | `"epley"` | `w * (1 + r/30)` | 116.67 | 133.33 |
| 2 | `"brzycki"` (default) | `w / ((37 - r)/36)` | 112.50 | 133.33 |
| 3 | `"lombardi"` | `w * r^0.1` | 117.46 | 125.89 |
| 4 | `"oconnor"` or `"O'Connor"` | `w * (1 + 0.025*r)` | 112.50 | 125.00 |
| 5 | `"lander"` | `w / (1.013 - 0.0267123*r)` | 113.71 | 134.07 |
| 6 | `"mayhew"` | `w / (0.522 + 0.419*exp(-0.055*r))` | 119.01 | 130.93 |
| 7 | `"wathen"` | `w / (0.488 + 0.538*exp(-0.075*r))` | 116.58 | 134.75 |

For a practical estimate, use a set of 10 reps or fewer. In a study of bench
press and leg press, five-rep sets gave more accurate predictions than sets of
10 or 20. Brzycki and Lander also have mathematical limits where their
denominators cease to be positive, at 37 and 38 reps respectively.
[Reynolds et al., 2006](https://www.unm.edu/~rrobergs/478RMStrengthPrediction.pdf)

The table shows how much the same input can vary across formulas. Exercise-specific
models can account for differences such as lifters generally doing more leg press
reps than bench press reps at the same percentage of their max.
[Formula reference](https://journal.iusca.org/index.php/Journal/article/download/327/417)
· [Nuzzo et al., 2024](https://link.springer.com/article/10.1007/s40279-023-01937-7)

### Constants

Physical constants use SI units and the [CODATA 2022 recommended
values](https://physics.nist.gov/cuu/Constants/). Exact values and constants derived
only from exact values are retained to `double` precision.

| Area | Constants |
|------|-----------|
| Math/state | `pi` (pi), `e` (Euler's number), `ans` (last result) |
| Vacuum / RF | `c0` (m/s), `mu0` (H/m), `eps0` (F/m), `eta0` or `Z0` (Ω), `Y0` (S), `ke` (N·m²/C²) |
| Electronics / thermal | `qe` (C), `h` (J·s), `hbar` (J·s), `kB` or `kboltz` (J/K), `eV` (J), `me` (kg), `alpha` (dimensionless) |
| Electrical metrology | `phi0` (Wb), `G0` (S), `RK` (Ω), `KJ` (Hz/V) |
| Binary bytes | `KiB` `MiB` `GiB` `TiB` (1024-based) |
| Decimal bytes | `KB` `MB` `GB` `TB` (1000-based) |

Names are case-sensitive where needed: `e` is Euler's number, `qe` is the
elementary charge, `kB` is the Boltzmann constant, and `kb` is a decimal
kilobyte.

### Interactive Mode
- **Up/Down** - history navigation (prefix search if text entered)
- **Ctrl+R** - reverse history search
- **Ctrl+A/E** - start/end of line
- History saved to `~/.c_history`

## Examples

```bash
c '1 << 10'              # 1024
c 'hex(255)'             # 0xFF
c 'bin(0xFF)'            # 0b11111111
c 'bxor(0xF0, 0xFF)'     # 15
c 'not8(0xF0)'           # 15
c '4*GiB'                # 4294967296
c 'toMiB(4*GiB)'         # 4096
c 'popcount(0xFF)'       # 8
c 'c0/5.8e9'             # 0.0516883548276 (free-space wavelength, m)
c 'kB*290'               # 4.0038821e-21 (thermal noise density, W/Hz)
c 'h*10e9/eV'            # 4.13566769692e-05 (10 GHz photon energy, eV)
c '1/(2*pi*50*1e-12)'    # 3183098861.84 (50-ohm RC corner, Hz)
```
