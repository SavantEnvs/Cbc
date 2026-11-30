// Fuzz the priority-file reader: `cbc model.mps -readPriorities input.txt -maxNodes 20 ... -solve -quit`
// with a fixed, named model. Reaches the CSV-style priority/direction/pseudocost/solution parser in
// CbcSolver.cpp and the branching setup that uses those values.
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  const std::string &model = cbcfuzz::fixed_model();
  std::string path = cbcfuzz::write_file("input.txt", data, size);
  std::vector<std::string> args = {model, "-readPriorities", path};
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
