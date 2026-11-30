// Fuzz the `cbc` command/parameter stream on a fixed model: the input is split on whitespace into
// tokens; a token starting with '-' is kept only if it names an allow-listed solver parameter (so
// the input can never import/export/save files, change directories, spawn threads or run scripts),
// and the token after a kept parameter is passed through as its value, unfiltered. Reaches
// CbcParameters/CbcParam keyword matching, value parsing and the parameter setters in CbcSolver.cpp,
// then a bounded solve of the fixed model with those settings.
#include "cbc_fuzz_common.h"

#include <cctype>
#include <set>

static const std::set<std::string> &allowed() {
  static const std::set<std::string> s = {
      "cuts", "gomoryCuts", "probingCuts", "cliqueCuts", "knapsackCuts", "mixedIntegerRoundingCuts",
      "twoMirCuts", "flowCoverCuts", "liftAndProjectCuts", "reduceAndSplitCuts", "residualCapacityCuts",
      "zeroHalfCuts", "lagomoryCuts", "latwomirCuts", "oddWheelCuts", "cutsOnObjective",
      "preprocess", "presolve", "heuristics", "feasibilityPump", "passFeasibilityPump", "rounding",
      "greedyHeuristic", "combineSolutions", "combine2Solutions", "Rins", "Rens", "VndVariableNeighborhoodSearch",
      "localTreeSearch", "DivingSome", "DivingCoefficient", "DivingFractional", "DivingGuided",
      "DivingLineSearch", "DivingPseudoCost", "DivingVectorLength", "proximitySearch", "naiveHeuristics",
      "pivotAndFix", "randomizedRounding", "dinsHeuristic", "dwHeuristic", "pivotAndComplement",
      "strongBranching", "trustPseudoCosts", "nodeStrategy", "costStrategy", "OrbitalBranching",
      "cutDepth", "cutLength", "passCuts", "passTreeCuts", "maxSolutions", "cutoff", "increment",
      "allowableGap", "ratioGap", "integerTolerance", "primalTolerance", "dualTolerance", "scaling",
      "crash", "perturbation", "idiotCrash", "sprintCrash", "direction", "objectiveScale", "rhsScale",
      "sosOptions", "sosPrioritize", "tighten", "extraVariables", "constraintfromCutoff",
      "expensiveStrong", "numberBeforeTrust", "hotStartMaxIts", "maxIterations", "pumpTune",
      "fpumpIts", "slogLevel", "logLevel", "randomCbcSeed",
      "randomSeed", "multipleRootPasses", "Orbit", "clqstr", "cgraph", "conflictGraph", "bkclique",
      "oddwext", "clqext", "coefStrengthening", "experiment", "strategy", "dualBound", "dualPivot",
      "primalPivot", "PrepNames", "biasLU", "factorization", "keepNames", "autoScale", "bscale"};
  return s;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  const std::string &model = cbcfuzz::fixed_model();
  std::vector<std::string> args = {model};
  std::string cur;
  std::vector<std::string> toks;
  for (size_t i = 0; i <= size; i++) {
    if (i == size || isspace(data[i]) || data[i] == 0) {
      if (!cur.empty()) toks.push_back(cur);
      cur.clear();
    } else {
      cur.push_back(static_cast<char>(data[i]));
    }
  }
  for (size_t i = 0; i < toks.size(); i++) {
    const std::string &t = toks[i];
    if (t.size() < 2 || t[0] != '-' || !allowed().count(t.substr(1))) continue;
    args.push_back(t);
    if (i + 1 < toks.size() && toks[i + 1][0] != '-') args.push_back(toks[++i]);
  }
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
