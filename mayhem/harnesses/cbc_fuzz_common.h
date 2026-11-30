// Shared helpers for the Cbc fuzz harnesses (mayhem/harnesses/fuzz_*.cc).
//
// Every harness drives Cbc through its public entry points: the CLI driver CbcMain0/CbcMain1 (what
// the `cbc` executable runs) or the C API. Cbc reads models and side files by NAME and picks the
// reader by file extension, so the fuzz input is written to a file in a private scratch directory
// ($TMPDIR/cbc-fuzz-XXXXXX, which is also the cwd: some Cbc paths write debug/solution files to cwd).
// State kept across inputs: the scratch directory and, for the side-file targets, a fixed read-only
// model file written once at start-up; each input builds a fresh CbcModel/CbcParameters.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <unistd.h>
#include <vector>

#include "CbcModel.hpp"
#include "CbcParameters.hpp"
#include "CbcSolver.hpp"
#include "OsiClpSolverInterface.hpp"

namespace cbcfuzz {

inline std::string &scratch() {
  static std::string dir;
  return dir;
}

// Create the scratch dir, chdir into it, and silence Cbc's stdout log (libFuzzer reports on stderr).
inline void init() {
  if (!scratch().empty()) return;
  const char *t = getenv("TMPDIR");
  std::string tmpl = std::string(t && *t ? t : "/tmp") + "/cbc-fuzz-XXXXXX";
  std::vector<char> buf(tmpl.begin(), tmpl.end());
  buf.push_back('\0');
  if (!mkdtemp(buf.data())) abort();
  scratch() = buf.data();
  if (chdir(scratch().c_str()) != 0) abort();
  if (!freopen("/dev/null", "w", stdout)) abort();
}

inline std::string write_file(const std::string &name, const uint8_t *data, size_t size) {
  std::string path = scratch() + "/" + name;
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) abort();
  if (size && fwrite(data, 1, size, f) != size) abort();
  fclose(f);
  return path;
}

// Run the `cbc` CLI driver exactly as the executable does, with the given argv (argv[0] added).
inline void run_cbc(const std::vector<std::string> &args) {
  std::vector<std::string> a;
  a.push_back("cbc");
  a.insert(a.end(), args.begin(), args.end());
  std::vector<const char *> argv;
  for (auto &s : a) argv.push_back(s.c_str());
  argv.push_back(nullptr);
  try {
    OsiClpSolverInterface solver;
    CbcModel model(solver);
    CbcParameters parameters;
    CbcMain0(model, parameters);
    CbcMain1(static_cast<int>(a.size()), argv.data(), model, parameters);
  } catch (...) {
    // CoinError and friends: Cbc reports bad input this way.
  }
}

// Bounds on the search so each input finishes: node/solution/pass caps, no wall-clock limits.
inline std::vector<std::string> solve_tail() {
  return {"-maxNodes", "20", "-threads", "0", "-solve", "-quit"};
}

// A small fixed MIP with named columns, used by the side-file targets (MIP start, priorities).
static const char kModelMps[] =
    "NAME          FUZZMIP\n"
    "ROWS\n"
    " N  COST\n"
    " L  LIM1\n"
    " L  LIM2\n"
    " G  LIM3\n"
    " E  LIM4\n"
    "COLUMNS\n"
    "    MARKER                 'MARKER'                 'INTORG'\n"
    "    X1        COST         1.0   LIM1         1.0\n"
    "    X1        LIM3         1.0\n"
    "    X2        COST         2.0   LIM1         1.0\n"
    "    X2        LIM2        -1.0   LIM4         1.0\n"
    "    X3        COST        -1.0   LIM4         1.0\n"
    "    X3        LIM2         2.0\n"
    "    MARKER                 'MARKER'                 'INTEND'\n"
    "    Y1        COST        -3.0   LIM1         1.0\n"
    "    Y1        LIM4         1.0\n"
    "    Y2        COST         1.5   LIM2         1.0\n"
    "    Y2        LIM3         2.0\n"
    "RHS\n"
    "    RHS       LIM1         4.0   LIM2         1.0\n"
    "    RHS       LIM3         1.0   LIM4         4.0\n"
    "BOUNDS\n"
    " UP BND       X1           4.0\n"
    " UP BND       X2           5.0\n"
    " UP BND       X3           6.0\n"
    " UP BND       Y1           3.5\n"
    " UP BND       Y2           2.0\n"
    "ENDATA\n";

inline const std::string &fixed_model() {
  static std::string path;
  if (path.empty())
    path = write_file("model.mps", reinterpret_cast<const uint8_t *>(kModelMps), sizeof(kModelMps) - 1);
  return path;
}

} // namespace cbcfuzz
