// Fuzz the `cbc` CLI on an MPS model with the off-by-default heuristics switched on: the first input
// byte is a bitmask choosing local tree search, VND, combine2, RENS, RINS and extra feasibility-pump
// passes; the rest is the MPS model. Reaches CbcTreeLocal, CbcHeuristicRENS/VND/Local, CbcTree
// cleanup and node-info copying (the code upstream fixed in 096ed3dd17).
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  cbcfuzz::init();
  const uint8_t mask = data[0];
  std::string path = cbcfuzz::write_file("input.mps", data + 1, size - 1);
  std::vector<std::string> args = {path};
  if (mask & 0x01) { args.push_back("-localTreeSearch"); args.push_back("on"); }
  if (mask & 0x02) { args.push_back("-VndVariableNeighborhoodSearch"); args.push_back("on"); }
  if (mask & 0x04) { args.push_back("-combine2Solutions"); args.push_back("on"); }
  if (mask & 0x08) { args.push_back("-Rens"); args.push_back("on"); }
  if (mask & 0x10) { args.push_back("-Rins"); args.push_back("on"); }
  if (mask & 0x20) { args.push_back("-passFeasibilityPump"); args.push_back(std::to_string(1 + (mask >> 6) * 10)); }
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
