// Fuzz the MIP-start reader: `cbc model.mps -mipStart input.sol -maxNodes 20 -threads 0 -solve -quit`
// with a fixed, named model. Reaches CbcMipStart::read (line parser, format detection, name lookup)
// and computeCompleteSolution (fixing + completion LP).
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  const std::string &model = cbcfuzz::fixed_model();
  std::string path = cbcfuzz::write_file("input.sol", data, size);
  std::vector<std::string> args = {model, "-mipStart", path};
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
