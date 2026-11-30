// Fuzz the `cbc` CLI on an MPS model: `cbc input.mps -maxNodes 20 -threads 0 -solve -quit`.
// Reaches CoinMpsIO (MPS reader), CbcSolver import + preprocessing (CglPreProcess), cut generators,
// CbcModel::branchAndBound, the default heuristics and CbcOutputHandler::print.
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  std::string path = cbcfuzz::write_file("input.mps", data, size);
  std::vector<std::string> args = {path};
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
